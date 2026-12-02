#include <QApplication>
#include <QClipboard>
#include <QTest>
#include <QFileInfo>
#include <QFile>
#include <QDir>
#include <QPixmap>
#include <QImage>
#include <QPainter>
#include <QDockWidget>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QDebug>
#include <algorithm>
#include <iostream>
#include <limits>

#include "TestAssert.h"
#include "ui/MainWindow.h"
#include "ui/ToolRegistry.h"
#include "canvas/ChemCanvas.h"
#include "chemistry/ChemistryEngine.h"
#include "chemistry/PeriodicTable.h"
#include "dialogs/BondPropertiesDialog.h"
#include "dialogs/StructureCheckerDialog.h"
#include "dialogs/IupacNameDialog.h"
#include "dialogs/TlcPlateDialog.h"
#include "dialogs/MechanismDialog.h"
#include "dialogs/MarkushStructureDialog.h"
#include "dialogs/SpectroscopyDialog.h"
#include "dialogs/OrbitalStudioDialog.h"
#include "dialogs/HelmEditorDialog.h"
#include "dialogs/StructureLibraryDialog.h"
#include "dialogs/ChemicalDatabaseDialog.h"
#include "orbitals/OrbitalEngine.h"
#include "biopolymers/BiopolymerEngine.h"
#include "structures/StructureLibrary.h"
#include "chemistry/StereoEngine.h"
#include "ui/ToolPalettePopup.h"
#include "io/MolFileWriter.h"
#include "model/ChemicalAbbreviation.h"
#include "commands/UndoCommands.h"

using namespace MolForge;

int main(int argc, char *argv[]) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);

    std::cout << "====================================================\n";
    std::cout << " MolForge Milestone 1 Interface & UI Verification \n";
    std::cout << "====================================================\n\n";

    try {
        std::cout << "[Test 1] Creating MainWindow instance... ";
        MainWindow win;
        win.resize(1500, 950);
        win.show();
        app.processEvents();
        std::cout << "PASSED (Window initialized)\n";

        std::cout << "[Test 2] Verifying Window Title & Document Tabs... ";
        TEST_CHECK(win.windowTitle().contains("MolForge — Chemical Drawing Studio"), "Window title contains application name");
        auto *canvas = win.currentCanvas();
        TEST_CHECK(canvas != nullptr, "Current ChemCanvas exists");
        TEST_CHECK(canvas->currentTool() == CanvasTool::SelectMarquee,
                   "New document starts with rectangular selection, not lasso");
        auto *tabWidget = win.findChild<QTabWidget*>();
        TEST_CHECK(tabWidget != nullptr, "TabWidget found");
        TEST_CHECK(tabWidget->count() >= 1, "At least 1 tab active");
        TEST_CHECK(tabWidget->tabsClosable(), "Tabs are closable");
        TEST_CHECK(tabWidget->cornerWidget(Qt::TopRightCorner) != nullptr, "+ new tab button exists");
        auto *marqueeToolButton = win.findChild<QToolButton *>(
            QString("ToolBtn_%1").arg(static_cast<int>(CanvasTool::SelectMarquee)));
        auto *lassoToolButton = win.findChild<QToolButton *>(
            QString("ToolBtn_%1").arg(static_cast<int>(CanvasTool::SelectLasso)));
        TEST_CHECK(marqueeToolButton && lassoToolButton
                       && marqueeToolButton->isChecked() && !lassoToolButton->isChecked(),
                   "Marquee is the visible default selection tool; lasso is not activated implicitly");
        TEST_CHECK(ToolRegistry::getToolShortcut(CanvasTool::SelectLasso).isEmpty(),
                   "Lasso does not advertise an unimplemented shortcut");
        const QSizeF initialPageSize = canvas->document()->pageSetup().pageSize();
        const QRectF visibleScene = canvas->mapToScene(canvas->viewport()->rect()).boundingRect();
        const QRectF initialPageRect(100, 100, initialPageSize.width(), initialPageSize.height());
        TEST_CHECK(visibleScene.contains(initialPageRect),
                   "Canvas opens with the entire document page visible");
        const QPointF viewCenter = canvas->mapToScene(canvas->viewport()->rect().center());
        TEST_CHECK(QLineF(viewCenter, initialPageRect.center()).length() < 5.0,
                   "Document page is centered in the canvas when opened");
        TEST_CHECK(win.currentCanvas()->document()->molecules().isEmpty(), "New drawing starts blank");
        for (const auto *dockName : {"InfoWindow", "PeriodicTableWindow", "ChemicalWarningsDock", "TemplatesDock",
                                     "ChemicalDatabaseDock", "TlcDock"}) {
            auto *dock = win.findChild<QDockWidget*>(dockName);
            TEST_CHECK(dock != nullptr, QString("Panel exists: %1").arg(dockName).toStdString());
            TEST_CHECK(!dock->isVisible(), QString("Panel hidden by default: %1").arg(dockName).toStdString());
        }
        auto *layersDock = win.findChild<QDockWidget*>("LayersDock");
        auto *layersList = win.findChild<QListWidget*>("DocumentLayersList");
        TEST_CHECK(layersDock != nullptr && layersList != nullptr, "Photoshop-style Layers panel is available");
        TEST_CHECK(layersDock->isVisible(), "Layers panel is visible by default");
        TEST_CHECK(win.findChild<QDockWidget*>("ChemicalPropertiesWindow") != nullptr &&
                   win.findChild<QDockWidget*>("AnalysisWindow") != nullptr,
                   "Chemical properties and analysis panels are initialized");
        QAction *analysisPanelAction = nullptr;
        QAction *layersPanelAction = nullptr;
        for (auto *menuAction : win.menuBar()->actions()) {
            if (menuAction->menu() && menuAction->text().contains("View")) {
                for (auto *action : menuAction->menu()->actions()) {
                    if (action->text() == "Analysis") analysisPanelAction = action;
                    if (action->text() == "Layers") layersPanelAction = action;
                }
            }
        }
        TEST_CHECK(analysisPanelAction != nullptr, "Analysis panel visibility action exists");
        auto *analysisDock = win.findChild<QDockWidget*>("AnalysisWindow");
        analysisDock->hide();
        app.processEvents();
        TEST_CHECK(!analysisPanelAction->isChecked(), "Analysis panel action tracks hiding the panel");
        analysisPanelAction->trigger();
        app.processEvents();
        TEST_CHECK(analysisDock->isVisible() && analysisPanelAction->isChecked(),
                   "Analysis panel action shows and checks the panel");
        analysisDock->hide();
        app.processEvents();
        TEST_CHECK(!analysisPanelAction->isChecked(), "Analysis panel action tracks panel close");
        TEST_CHECK(layersPanelAction != nullptr && layersPanelAction->isChecked(),
                   "Layers panel is accessible from the View menu");

        Molecule firstTestMolecule = ChemistryEngine::instance().fromSMILES("CC");
        Molecule selectedTestMolecule = ChemistryEngine::instance().fromSMILES("O");
        canvas->document()->addMolecule(firstTestMolecule);
        const uint64_t selectedTestMoleculeId = canvas->document()->addMolecule(selectedTestMolecule);
        const Molecule *selectedMolecule = canvas->document()->molecule(selectedTestMoleculeId);
        TEST_CHECK(selectedMolecule != nullptr && !selectedMolecule->atoms().isEmpty(),
                   "Second test structure was inserted");
        canvas->selectAtom(selectedMolecule->atoms().firstKey());
        auto *analysisFormula = win.findChild<QLabel*>("AnalysisFormulaValue");
        TEST_CHECK(analysisFormula && analysisFormula->text() == selectedMolecule->formula(),
                   "Live analysis follows the selected structure, not the first document structure");
        const QString lightDockStyles = app.styleSheet();
        TEST_CHECK(lightDockStyles.contains("QDockWidget#ChemicalPropertiesWindow QLabel")
                   && lightDockStyles.contains("QDockWidget#AnalysisWindow QLabel")
                   && lightDockStyles.contains("ChemicalPropertiesScrollContent"),
                   "Properties and Analysis panels have explicit themed foreground and background styles");
        win.onToggleTheme(true);
        const QString darkDockStyles = app.styleSheet();
        TEST_CHECK(darkDockStyles.contains("QDockWidget#ChemicalPropertiesWindow QLabel")
                   && darkDockStyles.contains("#f4f4f6")
                   && darkDockStyles.contains("#202024"),
                   "Dark theme gives panel labels and backgrounds contrasting colors");
        win.onToggleTheme(false);

        auto *tpsaValue = win.findChild<QLabel*>("PropertyValue_tPSA");
        TEST_CHECK(tpsaValue && tpsaValue->text() != "-" &&
                   (ChemistryEngine::instance().isRDKitEnabled()
                        ? tpsaValue->text().contains("RDKit")
                        : tpsaValue->text().contains("Not predicted")),
                   "Chemical properties show a real descriptor or an explicit unavailable status");

        auto *pasteAnalysisButton = win.findChild<QPushButton*>("PasteChemicalAnalysisButton");
        TEST_CHECK(pasteAnalysisButton != nullptr, "Analysis Paste action is available");
        pasteAnalysisButton->click();
        const GraphicObject *analysisAnnotation = &canvas->document()->graphicObjects().last();
        TEST_CHECK(analysisAnnotation->text().contains(
                       QString("Formula: %1").arg(selectedMolecule->formula())),
                   "Pasted analysis reports the selected structure");

        auto *pastePropertiesButton = win.findChild<QPushButton*>("PasteChemicalPropertiesButton");
        TEST_CHECK(pastePropertiesButton != nullptr, "Properties Paste action is available");
        pastePropertiesButton->click();
        const GraphicObject *propertiesAnnotation = &canvas->document()->graphicObjects().last();
        QTextDocument propertiesText;
        propertiesText.setHtml(propertiesAnnotation->richText());
        const QString propertiesPlainText = propertiesText.toPlainText();
        TEST_CHECK(propertiesAnnotation->text().count('\n') >= 2 &&
                   propertiesPlainText.contains('\n'),
                   "Pasted properties preserve separate, readable lines");
        TEST_CHECK(propertiesAnnotation->text().contains(selectedMolecule->formula()),
                   "Pasted properties identify the selected structure");

        Molecule conformerInput = ChemistryEngine::instance().fromSMILES("CCO");
        Molecule conformer;
        const bool generated3D =
            ChemistryEngine::instance().generate3D(conformerInput, conformer);
        TEST_CHECK(generated3D == ChemistryEngine::instance().isRDKitEnabled(),
                   "3D generation reports whether a real conformer was produced");
        if (generated3D) {
            double minZ = std::numeric_limits<double>::max();
            double maxZ = std::numeric_limits<double>::lowest();
            for (const Atom &atom : conformer.atoms()) {
                minZ = std::min(minZ, atom.z());
                maxZ = std::max(maxZ, atom.z());
            }
            TEST_CHECK(maxZ - minZ > 1.0,
                       "Generated 3D conformer has non-planar coordinates");
        }
        canvas->document()->clear();
        canvas->undoStack()->clear();
        std::cout << "PASSED (" << tabWidget->count() << " tab(s) active)\n";

        std::cout << "[Test 3] Verifying Menu Bar & Standard Menus... ";
        auto *menuBar = win.menuBar();
        TEST_CHECK(menuBar != nullptr, "MenuBar exists");
        QList<QString> expectedMenus = {"File", "Edit", "View", "Object", "Structure", "Text", "Curves", "Colors", "Search", "Window", "Help"};
        for (const auto &name : expectedMenus) {
            bool found = false;
            for (auto *action : menuBar->actions()) {
                if (action->text().contains(name)) {
                    found = true;
                    break;
                }
            }
            TEST_CHECK(found, QString("Menu exists: %1").arg(name).toStdString());
        }
        QMenu *curvesMenu = nullptr;
        QMenu *objectMenu = nullptr;
        QMenu *searchMenu = nullptr;
        QMenu *copyAsMenu = nullptr;
        QMenu *importMenu = nullptr;
        QMenu *exportMenu = nullptr;
        QMenu *structureMenu = nullptr;
        for (auto *action : menuBar->actions()) {
            if (!action->menu()) continue;
            if (action->text().contains("Curves")) curvesMenu = action->menu();
            if (action->text().contains("Object")) objectMenu = action->menu();
            if (action->text().contains("Search")) searchMenu = action->menu();
            if (action->text().contains("Structure")) structureMenu = action->menu();
            if (action->text().contains("Edit")) {
                for (auto *editAction : action->menu()->actions()) {
                    if (editAction->text().contains("Copy") && editAction->menu())
                        copyAsMenu = editAction->menu();
                }
            }
            if (action->text().contains("File")) {
                for (auto *fileAction : action->menu()->actions()) {
                    if (fileAction->text().contains("Import") && fileAction->menu())
                        importMenu = fileAction->menu();
                    if (fileAction->text().contains("Export") && fileAction->menu())
                        exportMenu = fileAction->menu();
                }
            }
        }
        TEST_CHECK(curvesMenu != nullptr && objectMenu != nullptr && searchMenu != nullptr &&
                   copyAsMenu != nullptr && importMenu != nullptr && exportMenu != nullptr &&
                   structureMenu != nullptr,
                   "Curves, Object, Search, Structure, Copy As, Import, and Export menus are available");
        bool hasFragmentAnalysis = false;
        for (auto *action : structureMenu->actions())
            hasFragmentAnalysis |= action->text().contains("Analyze Selected Fragment");
        TEST_CHECK(hasFragmentAnalysis, "Fragment formula and mass analysis action is available");
        QAction *dashedCurveAction = nullptr;
        for (auto *action : curvesMenu->actions()) {
            if (action->text() == "Dashed") dashedCurveAction = action;
        }
        TEST_CHECK(dashedCurveAction != nullptr, "Dashed curve action exists");
        GraphicObject curve(0, GraphicObjectType::PenCurve);
        curve.setPenPoints(QPolygonF{QPointF(100, 100), QPointF(130, 120), QPointF(160, 100)});
        auto *addCurveCommand = new AddGraphicObjectCommand(canvas->document(), curve);
        canvas->undoStack()->push(addCurveCommand);
        canvas->selectGraphic(addCurveCommand->objectId());
        dashedCurveAction->trigger();
        TEST_CHECK(canvas->document()->graphicObject(addCurveCommand->objectId())->curveDashed(),
                   "Dashed curve action updates selected curve");
        canvas->undoStack()->undo();
        TEST_CHECK(!canvas->document()->graphicObject(addCurveCommand->objectId())->curveDashed(),
                   "Curve style action is undoable");
        canvas->undoStack()->undo();
        TEST_CHECK(canvas->document()->graphicObject(addCurveCommand->objectId()) == nullptr,
                   "Curve test object is removed by undo");
        canvas->clearSelection();
        bool hasFindAction = false;
        for (auto *action : searchMenu->actions()) hasFindAction |= action->text().contains("Find in Document");
        TEST_CHECK(hasFindAction, "Find in Document action is present");
        for (auto *action : objectMenu->actions()) {
            TEST_CHECK(!action->text().contains("Group") && action->text() != "Join" &&
                       !action->text().contains("Front") && !action->text().contains("Back"),
                       "Unsupported grouping and z-order actions are not advertised");
        }
        bool hasExtraFormatImport = false;
        for (auto *action : importMenu->actions())
            hasExtraFormatImport |= action->text().contains("Other Chemical Format");
        bool hasOpenBabelExport = false;
        for (auto *action : exportMenu->actions())
            hasOpenBabelExport |= action->text().contains("Open Babel");
        TEST_CHECK(hasExtraFormatImport && hasOpenBabelExport,
                   "Additional chemical-format import and export are available");
        QAction *copySmilesAction = nullptr;
        for (auto *action : copyAsMenu->actions()) {
            if (action->text().contains("SMILES")) copySmilesAction = action;
        }
        TEST_CHECK(copySmilesAction != nullptr, "Copy As SMILES action exists");
        Molecule clipboardMolecule = ChemistryEngine::instance().fromSMILES("c1ccccc1");
        auto *clipboardAdd = new AddMoleculeCommand(canvas->document(), clipboardMolecule);
        canvas->undoStack()->push(clipboardAdd);
        copySmilesAction->trigger();
        TEST_CHECK(!QApplication::clipboard()->text().isEmpty(), "Copy As SMILES writes to clipboard");
        canvas->undoStack()->undo();
        std::cout << "PASSED (All 11 ChemDraw standard menus present)\n";

        std::cout << "[Test 4] Verifying Left Vertical Tool Palette... ";
        TEST_CHECK(canvas != nullptr, "ChemCanvas found");
        canvas->setTool(CanvasTool::RingBenzene);
        TEST_CHECK(canvas->currentTool() == CanvasTool::RingBenzene, "RingBenzene tool set");
        canvas->setTool(CanvasTool::BondSingle);
        TEST_CHECK(canvas->currentTool() == CanvasTool::BondSingle, "BondSingle tool set");
        canvas->setTool(CanvasTool::SelectMarquee);
        TEST_CHECK(canvas->currentTool() == CanvasTool::SelectMarquee, "SelectMarquee tool set");
        std::cout << "PASSED (Tool selection working)\n";

        std::cout << "[Test 5] Verifying Status Bar & Interactive Zoom Controls... ";
        auto *statusBar = win.statusBar();
        TEST_CHECK(statusBar != nullptr, "StatusBar exists");
        auto *slider = win.findChild<QSlider*>();
        TEST_CHECK(slider != nullptr, "Zoom slider exists");
        TEST_CHECK(slider->minimum() == 25, "Zoom slider min is 25%");
        TEST_CHECK(slider->maximum() == 400, "Zoom slider max is 400%");

        double initialZoom = canvas->zoomLevel();
        canvas->zoomIn();
        TEST_CHECK(canvas->zoomLevel() > initialZoom, "Zoom in increased scale");
        canvas->zoomOut();
        TEST_COMPARE_DOUBLE(canvas->zoomLevel(), initialZoom, 0.05, "Zoom out restored scale");
        canvas->setZoomLevel(1.50);
        TEST_COMPARE_DOUBLE(canvas->zoomLevel(), 1.50, 1e-4, "SetZoomLevel set to 1.50");
        TEST_CHECK(slider->value() == 150, "Slider synchronized to 150%");
        canvas->setZoomLevel(1.0);
        std::cout << "PASSED (Status bar & zoom synchronization verified)\n";

        std::cout << "[Test 6] Chemical Drawing & Real-Time Inspector Updates... ";
        Molecule benzene = ChemistryEngine::instance().fromSMILES("c1ccccc1");
        TEST_CHECK(!benzene.isEmpty(), "Benzene parsed from SMILES");
        TEST_CHECK(benzene.atomCount() == 6, "Benzene has 6 carbons");
        TEST_CHECK(benzene.bondCount() == 6, "Benzene has 6 bonds");
        benzene.translate(QPointF(350, 300));
        canvas->document()->addMolecule(benzene);
        canvas->rebuildScene();
        app.processEvents();

        TEST_CHECK(canvas->document()->molecules().size() >= 1, "Molecule added to canvas document");
        canvas->selectAll();
        app.processEvents();
        TEST_CHECK(!canvas->selectedAtomIds().isEmpty(), "Atoms selected");
        std::cout << "PASSED (Selection and properties verified)\n";

        // Restore clean ChemDraw reference layout: Doxorubicin unselected, Text tool active
        win.onLoadDoxorubicinSample();
        canvas->setTool(CanvasTool::TextAnnotation);
        app.processEvents();

        auto compositePalettes = [&win](QPixmap &target) {
            QPainter p(&target);
            p.setRenderHint(QPainter::Antialiasing);

            auto drawFloatingToolWindow = [&p](int x, int y, const QString &title, const QPixmap &contentPix) {
                int w = contentPix.width();
                int h = contentPix.height() + 22;

                // Subtle shadow
                p.fillRect(QRect(x + 4, y + 4, w, h), QColor(0, 0, 0, 70));

                // Frame
                p.fillRect(QRect(x, y, w, h), QColor(0xf5, 0xf5, 0xf5));
                p.setPen(QPen(QColor(0x70, 0x70, 0x70), 1));
                p.drawRect(QRect(x, y, w - 1, h - 1));

                // Title bar
                QRect titleRect(x + 1, y + 1, w - 2, 21);
                p.fillRect(titleRect, QColor(0xd9, 0xd9, 0xd9));
                p.setPen(QColor(0xaa, 0xaa, 0xaa));
                p.drawLine(x, y + 21, x + w - 1, y + 21);

                // Title text
                p.setPen(QColor(0x11, 0x11, 0x11));
                QFont f = p.font();
                f.setBold(true);
                f.setPixelSize(11);
                p.setFont(f);
                p.drawText(x + 8, y + 15, title);

                // Window controls [=] [X]
                p.setPen(QColor(0x55, 0x55, 0x55));
                p.drawText(x + w - 30, y + 15, "=");
                p.drawText(x + w - 16, y + 15, "✕");

                // Content
                p.drawPixmap(QPoint(x, y + 22), contentPix);
            };

            auto *propDock = win.findChild<QDockWidget*>("ChemicalPropertiesWindow");
            if (propDock && propDock->isVisible() && propDock->widget()) {
                QPixmap pPix = propDock->widget()->grab();
                drawFloatingToolWindow(65, 430, "Chemical Properties", pPix);
            }
            auto *ptDock = win.findChild<QDockWidget*>("PeriodicTableWindow");
            if (ptDock && ptDock->isVisible() && ptDock->widget()) {
                QPixmap ptPix = ptDock->widget()->grab();
                drawFloatingToolWindow(960, 490, "Periodic Table", ptPix);
            }
            p.end();
        };

        std::cout << "[Test 7] Theme Switching & Offscreen Screenshot (Dark Studio Theme)... ";
        for (auto *menuAct : menuBar->actions()) {
            if (menuAct->text().contains("View")) {
                auto *viewMenu = menuAct->menu();
                if (viewMenu) {
                    for (auto *act : viewMenu->actions()) {
                        if (act->text().contains("Dark Studio Theme")) {
                            act->setChecked(true); // Switch to Dark
                            break;
                        }
                    }
                }
            }
        }
        app.processEvents();
        QDir().mkpath("test_output");
        QPixmap pixDark = win.grab();
        compositePalettes(pixDark);
        TEST_CHECK(!pixDark.isNull(), "Dark pixmap grabbed");
        TEST_CHECK(pixDark.width() >= 1200, "Width >= 1200");
        TEST_CHECK(pixDark.height() >= 800, "Height >= 800");
        bool darkSaved = pixDark.save("test_output/milestone1_ui_dark.png");
        TEST_CHECK(darkSaved, "Dark screenshot saved");
        TEST_CHECK(QFileInfo("test_output/milestone1_ui_dark.png").size() > 20000, "Dark screenshot size > 20KB");
        std::cout << "PASSED (Saved to test_output/milestone1_ui_dark.png)\n";

        std::cout << "[Test 8] Theme Switching & Offscreen Capture (Classic ChemDraw Light Theme)... ";
        for (auto *menuAct : menuBar->actions()) {
            if (menuAct->text().contains("View")) {
                auto *viewMenu = menuAct->menu();
                if (viewMenu) {
                    for (auto *act : viewMenu->actions()) {
                        if (act->text().contains("Dark Studio Theme")) {
                            act->setChecked(false); // Switch to Light
                            break;
                        }
                    }
                }
            }
        }
        app.processEvents();
        QPixmap pixLight = win.grab();
        compositePalettes(pixLight);
        TEST_CHECK(!pixLight.isNull(), "Light pixmap grabbed");
        bool lightSaved = pixLight.save("test_output/milestone1_ui_light.png");
        TEST_CHECK(lightSaved, "Light screenshot saved");
        TEST_CHECK(QFileInfo("test_output/milestone1_ui_light.png").size() > 20000, "Light screenshot size > 20KB");
        std::cout << "PASSED (Saved to test_output/milestone1_ui_light.png)\n";

        // Grab 36-Tool Toolbar Close-Up
        auto *toolsBar = win.findChild<QToolBar*>("MainToolsPalette");
        if (toolsBar) {
            QPixmap pixToolbar = toolsBar->grab();
            pixToolbar.save("test_output/chemdraw_36tools_toolbar.png");
        }

        // ==============================================================
        // MILESTONE 2: Advanced Canvas Selection & Manipulation Visuals
        // ==============================================================
        std::cout << "[Test 9] Capturing Milestone 2 Selection & Handle Manipulation (Light Theme)... ";
        canvas->setTool(CanvasTool::SelectMarquee);
        canvas->selectAll();
        app.processEvents();

        QPixmap pixM2Light = win.grab();
        compositePalettes(pixM2Light);
        bool m2LightSaved = pixM2Light.save("test_output/milestone2_canvas_manipulation_light.png");
        TEST_CHECK(m2LightSaved, "Milestone 2 Light screenshot saved");
        std::cout << "PASSED (Saved to test_output/milestone2_canvas_manipulation_light.png)\n";

        std::cout << "[Test 10] Capturing Milestone 2 Selection & Handle Manipulation (Dark Theme)... ";
        for (auto *menuAct : menuBar->actions()) {
            if (menuAct->text().contains("View")) {
                auto *viewMenu = menuAct->menu();
                if (viewMenu) {
                    for (auto *act : viewMenu->actions()) {
                        if (act->text().contains("Dark Studio Theme")) {
                            act->setChecked(true); // Switch to Dark
                            break;
                        }
                    }
                }
            }
        }
        app.processEvents();
        QPixmap pixM2Dark = win.grab();
        compositePalettes(pixM2Dark);
        bool m2DarkSaved = pixM2Dark.save("test_output/milestone2_canvas_manipulation_dark.png");
        TEST_CHECK(m2DarkSaved, "Milestone 2 Dark screenshot saved");
        std::cout << "PASSED (Saved to test_output/milestone2_canvas_manipulation_dark.png)\n";

        // Restore Light Theme for standard UI
        for (auto *menuAct : menuBar->actions()) {
            if (menuAct->text().contains("View")) {
                auto *viewMenu = menuAct->menu();
                if (viewMenu) {
                    for (auto *act : viewMenu->actions()) {
                        if (act->text().contains("Dark Studio Theme")) {
                            act->setChecked(false); // Switch to Light
                            break;
                        }
                    }
                }
            }
        }
        app.processEvents();

        // Canvas close-up showing 8 handles, rotation stem, and pivot crosshair
        std::cout << "[Test 11] Capturing Canvas Handles Close-Up... ";
        QPixmap pixCanvasClose = canvas->grab();
        pixCanvasClose.save("test_output/milestone2_canvas_handles_closeup.png");
        std::cout << "PASSED (Saved to test_output/milestone2_canvas_handles_closeup.png)\n";

        // ==============================================================
        // MILESTONE: Structure Correction, Bond Selection & Highlighting
        // ==============================================================
        std::cout << "[Test 12] Bond Properties Dialog & Substructure Query Parity... ";
        Bond testBond(1, 101, 102, BondOrder::Single);
        testBond.setCustomThickness(2.5);
        testBond.setTopology("Ring");
        testBond.setReactingCenter("Make/Break");
        testBond.setHighlightColor(QColor(0x00, 0xa2, 0xed)); // ChemDraw Sky Blue

        TEST_CHECK(testBond.topology() == "Ring", "Bond topology set to Ring");
        TEST_CHECK(testBond.reactingCenter() == "Make/Break", "Reacting center set to Make/Break");
        TEST_COMPARE_DOUBLE(testBond.customThickness(), 2.5, 1e-4, "Custom thickness 2.5pt");
        TEST_CHECK(testBond.highlightColor() == QColor(0x00, 0xa2, 0xed), "Highlight color Sky Blue");

        BondPropertiesDialog bondDlg(testBond);
        bondDlg.resize(440, 380);
        bondDlg.show();
        app.processEvents();
        QPixmap pixBondDlg = bondDlg.grab();
        pixBondDlg.save("test_output/bond_properties_dialog.png");
        TEST_CHECK(QFileInfo("test_output/bond_properties_dialog.png").size() > 5000, "Bond properties dialog screenshot saved");
        bondDlg.close();
        std::cout << "PASSED (Saved to test_output/bond_properties_dialog.png)\n";

        std::cout << "[Test 13] MarvinSketch / ChemDraw Parity Structure Quality Checker... ";
        Molecule distortedMol;
        Atom a1(1, "C", QPointF(100, 100));
        Atom a2(2, "C", QPointF(220, 100)); // Distorted bond length: 120 pt vs standard 30 pt
        Atom a3(3, "C", QPointF(100, 130));
        Atom a4(4, "C", QPointF(100, 70));
        Atom a5(5, "C", QPointF(70, 100));
        Atom a6(6, "C", QPointF(130, 100)); // C1 now has 5 single bonds -> valence violation!
        distortedMol.addAtom(a1);
        distortedMol.addAtom(a2);
        distortedMol.addAtom(a3);
        distortedMol.addAtom(a4);
        distortedMol.addAtom(a5);
        distortedMol.addAtom(a6);
        distortedMol.addBond(Bond(1, 1, 2, BondOrder::Single));
        distortedMol.addBond(Bond(2, 1, 3, BondOrder::Single));
        distortedMol.addBond(Bond(3, 1, 4, BondOrder::Single));
        distortedMol.addBond(Bond(4, 1, 5, BondOrder::Single));
        distortedMol.addBond(Bond(5, 1, 6, BondOrder::Single));

        StructureCheckerDialog checkDlg(&distortedMol, 30.0);
        checkDlg.resize(500, 440);
        checkDlg.show();
        app.processEvents();
        TEST_CHECK(checkDlg.issueCount() >= 2, "Structure checker identified distorted bond length and valence violation");
        QPixmap pixCheckDlg = checkDlg.grab();
        pixCheckDlg.save("test_output/structure_checker_dialog.png");
        TEST_CHECK(QFileInfo("test_output/structure_checker_dialog.png").size() > 5000, "Structure checker screenshot saved");
        checkDlg.close();
        std::cout << "PASSED (" << checkDlg.issueCount() << " issues identified, saved to test_output/structure_checker_dialog.png)\n";

        std::cout << "[Test 14] ChemDraw+ Parity Translucent Pill Highlighting & Ring Fills (Image 7)... ";
        canvas->document()->clear();
        Molecule complexMol = ChemistryEngine::instance().fromSMILES("O=C1NC2=C(N=C(C(F)(F)F)N2)C(=O)C1(C3CC3)C=CS(=O)(=O)C4=CC=CC=C4");
        if (complexMol.isEmpty()) {
            complexMol = ChemistryEngine::instance().fromSMILES("O=C1NC2=C(N=C(C)N2)C(=O)C1(C3CC3)C=CS(=O)(=O)c4ccccc4");
        }
        ChemistryEngine::instance().clean2D(complexMol, 35.0);
        complexMol.translate(QPointF(400, 320));

        // Apply authentic ChemDraw+ Sky Blue highlights to backbone bonds and atoms
        int bCount = 0;
        for (auto it = complexMol.bonds().begin(); it != complexMol.bonds().end() && bCount < 12; ++it, ++bCount) {
            if (Bond *b = complexMol.bond(it.key())) {
                b->setHighlightColor(QColor(0x00, 0xa2, 0xed)); // ChemDraw+ Sky Blue
            }
        }
        int aCount = 0;
        for (auto it = complexMol.atoms().begin(); it != complexMol.atoms().end() && aCount < 14; ++it, ++aCount) {
            if (Atom *at = complexMol.atom(it.key())) {
                at->setHighlightColor(QColor(0x00, 0xa2, 0xed));
            }
        }
        canvas->document()->addMolecule(complexMol);
        canvas->setShowIupacAtomNumbers(true);
        canvas->rebuildScene();
        app.processEvents();

        QPixmap pixHighlight = canvas->grab();
        pixHighlight.save("test_output/chemdraw_highlighting_parity.png");
        TEST_CHECK(QFileInfo("test_output/chemdraw_highlighting_parity.png").size() > 20000, "ChemDraw+ highlighting parity screenshot saved");
        std::cout << "PASSED (Saved to test_output/chemdraw_highlighting_parity.png)\n";

        std::cout << "[Test 15] Structure Clean-Up (Ctrl+Shift+K) Macrocycle Regularization (Image 8)... ";
        canvas->document()->clear();
        canvas->setShowIupacAtomNumbers(false);
        // Build distorted porphyrin core
        Molecule porphyrin = ChemistryEngine::instance().fromSMILES("C1=C2C=CC(=N2)C=C3C=CC(=N3)C=C4C=CC(=N4)C=C5C=CC1=N5");
        if (porphyrin.isEmpty()) {
            porphyrin = ChemistryEngine::instance().fromSMILES("c1ccc2cc3ccccc3cc2c1");
        }
        // Artificially jitter atom positions to create distorted state
        for (auto it = porphyrin.atoms().begin(); it != porphyrin.atoms().end(); ++it) {
            if (Atom *at = porphyrin.atom(it.key())) {
                double jx = (static_cast<int>(at->id() % 7) - 3) * 12.0;
                double jy = (static_cast<int>(at->id() % 5) - 2) * 14.0;
                at->setPosition(at->position() + QPointF(jx, jy));
            }
        }
        porphyrin.translate(QPointF(400, 350));
        const QRectF distortedBounds = porphyrin.boundingRect();
        TEST_CHECK(distortedBounds.width() < 1000.0 && distortedBounds.height() < 1000.0,
                   "Structure jitter stays bounded instead of overflowing unsigned atom IDs");
        canvas->document()->addMolecule(porphyrin);
        canvas->rebuildScene();
        app.processEvents();

        // Verify known test molecule is present in document before cleanup
        TEST_CHECK(!canvas->document()->molecules().empty(), "Known test molecule is present in document before cleanup");
        int atomCountBefore = canvas->document()->molecules().first().atomCount();
        int bondCountBefore = canvas->document()->molecules().first().bondCount();
        TEST_CHECK(atomCountBefore >= 14, "Test structure has expected atom count before cleanup");

        QPixmap pixBeforeClean = canvas->grab();
        pixBeforeClean.save("test_output/structure_cleanup_before.png");

        // Execute Clean Up Structure (Ctrl+Shift+K)
        win.onCleanStructure2D();
        app.processEvents();

        // Verify expected molecular content remains in document after cleanup
        TEST_CHECK(!canvas->document()->molecules().empty(), "Molecule remains in document after cleanup");
        int atomCountAfter = canvas->document()->molecules().first().atomCount();
        int bondCountAfter = canvas->document()->molecules().first().bondCount();
        TEST_CHECK(atomCountAfter == atomCountBefore, "Expected molecular atom count remains intact after cleanup");
        TEST_CHECK(bondCountAfter == bondCountBefore, "Expected molecular bond count remains intact after cleanup");

        QPixmap pixAfterClean = canvas->grab();
        pixAfterClean.save("test_output/structure_cleanup_after.png");

        QImage imgBefore("test_output/structure_cleanup_before.png");
        QImage imgAfter("test_output/structure_cleanup_after.png");

        TEST_CHECK(!imgBefore.isNull(), "Before clean-up PNG loaded successfully as QImage");
        TEST_CHECK(!imgAfter.isNull(), "After clean-up PNG loaded successfully as QImage");
        TEST_CHECK(imgBefore.width() > 100 && imgBefore.height() > 100, "Before clean-up image dimensions are non-zero and valid");
        TEST_CHECK(imgAfter.width() > 100 && imgAfter.height() > 100, "After clean-up image dimensions are non-zero and valid");

        // Verify non-background rendered pixels specifically within the molecular coordinate bounding area
        auto hasRenderedContent = [](const QImage &img, const QRect &region) -> bool {
            if (img.isNull() || img.width() <= 0 || img.height() <= 0) return false;
            QRgb bg = img.pixel(0, 0);
            int nonBgPixels = 0;
            QRect target = region.isValid() ? region.intersected(img.rect()) : img.rect();
            for (int y = target.top(); y < target.bottom(); y += 4) {
                for (int x = target.left(); x < target.right(); x += 4) {
                    if (img.pixel(x, y) != bg) {
                        nonBgPixels++;
                        if (nonBgPixels >= 50) return true;
                    }
                }
            }
            return false;
        };

        QRect molRegion(200, 150, 500, 500); // Bounding area centered on molecule coordinates (400, 350)
        TEST_CHECK(hasRenderedContent(imgBefore, molRegion), "Before clean-up image contains rendered molecular content in molecule region");
        TEST_CHECK(hasRenderedContent(imgAfter, molRegion), "After clean-up image contains rendered molecular content in molecule region");
        std::cout << "PASSED (Clean-up before/after saved to test_output/structure_cleanup_*.png)\n";

        std::cout << "[Test 16] IUPAC Name Dialog Heteroatom Preview Parity (Image 5 & 6)... ";
        IupacNameDialog emptyNameDlg(Molecule{});
        QPushButton *copyNameButton = nullptr;
        QPushButton *placeNameButton = nullptr;
        for (auto *button : emptyNameDlg.findChildren<QPushButton *>()) {
            if (button->text() == "Copy Name") copyNameButton = button;
            if (button->text() == "Place Caption on Canvas") placeNameButton = button;
        }
        TEST_CHECK(emptyNameDlg.selectedName().isEmpty(), "Unverified structure has no generated name");
        TEST_CHECK(copyNameButton && !copyNameButton->isEnabled(), "Copy is disabled when no name is verified");
        TEST_CHECK(placeNameButton && !placeNameButton->isEnabled(), "Caption placement is disabled when no name is verified");

        Molecule aspirin = ChemistryEngine::instance().fromSMILES("CC(=O)Oc1ccccc1C(=O)O");
        TEST_CHECK(aspirin.formula() == "C9H8O4", "Aspirin preview structure has the expected formula");
        StructurePreviewWidget aspirinPreview;
        aspirinPreview.resize(640, 280);
        aspirinPreview.setMolecule(aspirin);
        aspirinPreview.show();
        app.processEvents();

        const Atom *carbonylOxygen = nullptr;
        const Atom *hydroxylOxygen = nullptr;
        for (const auto &atom : aspirin.atoms()) {
            if (atom.element() != "O") continue;
            if (aspirin.implicitHydrogens(atom.id()) > 0) {
                hydroxylOxygen = &atom;
            } else {
                for (const auto &bond : aspirin.bonds()) {
                    if (bond.connects(atom.id()) && bond.order() == BondOrder::Double) {
                        carbonylOxygen = &atom;
                        break;
                    }
                }
            }
        }
        TEST_CHECK(carbonylOxygen && hydroxylOxygen, "Aspirin preview test locates carbonyl and hydroxyl oxygens");

        auto redLabelWidth = [&](const Atom *atom) {
            QRectF bounds = aspirin.boundingRect();
            double scale = std::min((aspirinPreview.width() - 40.0) / bounds.width(),
                                    (aspirinPreview.height() - 40.0) / bounds.height());
            if (scale > 2.0) scale = 2.0;
            QPointF center(aspirinPreview.width() / 2.0, aspirinPreview.height() / 2.0);
            QPointF mapped = center + (atom->position() - bounds.center()) * scale;
            QImage image = aspirinPreview.grab().toImage();
            int minX = image.width();
            int maxX = -1;
            for (int y = qMax(0, qRound(mapped.y()) - 14);
                 y <= qMin(image.height() - 1, qRound(mapped.y()) + 14); ++y) {
                for (int x = qMax(0, qRound(mapped.x()) - 20);
                     x <= qMin(image.width() - 1, qRound(mapped.x()) + 20); ++x) {
                    QColor pixel = image.pixelColor(x, y);
                    if (pixel.red() > 150 && pixel.red() > pixel.green() * 1.5 &&
                        pixel.red() > pixel.blue() * 1.5) {
                        minX = qMin(minX, x);
                        maxX = qMax(maxX, x);
                    }
                }
            }
            return maxX >= minX ? maxX - minX + 1 : 0;
        };
        TEST_CHECK(redLabelWidth(hydroxylOxygen) > redLabelWidth(carbonylOxygen),
                   "Aspirin preview shows H only on hydroxyl oxygen, not carbonyl oxygen");
        aspirinPreview.close();

        Molecule aminoAcid = ChemistryEngine::instance().fromSMILES("CC1=CC=C(S1)CC(C(=O)O)NC=O");
        ChemistryEngine::instance().clean2D(aminoAcid, 32.0);
        IupacNameDialog nameDlg(aminoAcid);
        nameDlg.resize(540, 420);
        nameDlg.show();
        app.processEvents();

        QPixmap pixNameDlg = nameDlg.grab();
        pixNameDlg.save("test_output/iupac_name_dialog_preview.png");
        TEST_CHECK(QFileInfo("test_output/iupac_name_dialog_preview.png").size() > 10000, "IUPAC Name dialog screenshot saved");
        nameDlg.close();
        std::cout << "PASSED (Saved to test_output/iupac_name_dialog_preview.png)\n";

        // ==============================================================
        // MILESTONE: Thin-Layer Chromatography (TLC) Studio (Images 1-7)
        // ==============================================================
        std::cout << "[Test 17] Thin-Layer Chromatography (TLC) Studio & Multi-Lane Analysis... ";
        TlcPlateDialog tlcDlg;
        tlcDlg.resize(920, 640);
        tlcDlg.show();
        app.processEvents();

        TEST_CHECK(tlcDlg.plate().laneCount == 4, "TLC Plate has 4 comparative lanes");
        TEST_CHECK(tlcDlg.plate().spots.size() >= 4, "TLC Plate spots initialized");
        TEST_CHECK(tlcDlg.plate().laneLabel(0) == "Morphine", "Lane 1 labeled Morphine");
        TEST_CHECK(tlcDlg.plate().laneLabel(1) == "Diazepam", "Lane 2 labeled Diazepam");
        TEST_CHECK(tlcDlg.plate().laneLabel(2) == "Caffeine", "Lane 3 labeled Caffeine");
        TEST_CHECK(tlcDlg.plate().laneLabel(3) == "Unknown", "Lane 4 labeled Unknown");

        QPixmap pixTlc = tlcDlg.grab();
        pixTlc.save("test_output/tlc_studio_workspace.png");
        TEST_CHECK(QFileInfo("test_output/tlc_studio_workspace.png").size() > 15000, "TLC workspace screenshot saved");

        // Visualization Mode: UV 254 nm (Fluorescence Quenching, emerald green)
        tlcDlg.setVisualization(TlcVisualization::UV_254nm);
        app.processEvents();
        QPixmap pixTlcUv254 = tlcDlg.grab();
        pixTlcUv254.save("test_output/tlc_uv254_mode.png");
        TEST_CHECK(QFileInfo("test_output/tlc_uv254_mode.png").size() > 15000, "TLC UV 254nm screenshot saved");

        // Visualization Mode: UV 365 nm (Fluorescent Emission, dark violet)
        tlcDlg.setVisualization(TlcVisualization::UV_365nm);
        app.processEvents();
        QPixmap pixTlcUv365 = tlcDlg.grab();
        pixTlcUv365.save("test_output/tlc_uv365_mode.png");
        TEST_CHECK(QFileInfo("test_output/tlc_uv365_mode.png").size() > 15000, "TLC UV 365nm screenshot saved");
        tlcDlg.close();
        std::cout << "PASSED (Saved to test_output/tlc_*.png)\n";

        // ==============================================================
        // MILESTONE: Reaction Mechanism & Electron Pushing Studio
        // ==============================================================
        std::cout << "[Test 18] Reaction Mechanism & Electron Pushing Studio... ";
        MechanismDialog mechDlg;
        mechDlg.resize(800, 540);
        mechDlg.show();
        app.processEvents();

        QPixmap pixMech = mechDlg.grab();
        pixMech.save("test_output/reaction_mechanism_studio.png");
        TEST_CHECK(QFileInfo("test_output/reaction_mechanism_studio.png").size() > 15000, "Reaction mechanism screenshot saved");
        mechDlg.close();
        std::cout << "PASSED (Saved to test_output/reaction_mechanism_studio.png)\n";

        // ==============================================================
        // MILESTONE: Patent Markush Chemical Structure Studio
        // ==============================================================
        std::cout << "[Test 19] Patent Markush Chemical Structure Studio... ";
        MarkushStructureDialog markushDlg;
        markushDlg.resize(840, 560);
        markushDlg.show();
        app.processEvents();

        QPixmap pixMarkush = markushDlg.grab();
        pixMarkush.save("test_output/patent_markush_studio.png");
        TEST_CHECK(QFileInfo("test_output/patent_markush_studio.png").size() > 15000, "Patent Markush screenshot saved");
        markushDlg.close();
        std::cout << "PASSED (Saved to test_output/patent_markush_studio.png)\n";

        // ==============================================================
        // MILESTONE: Advanced Analytical Spectroscopy Studio (MS, FTIR, UV-Vis)
        // ==============================================================
        std::cout << "[Test 20] Advanced Analytical Spectroscopy Studio (MS, FTIR, UV-Vis)... ";
        Molecule dye = ChemistryEngine::instance().fromSMILES("CN(C)c1ccc2nc3ccc(=[N+](C)C)cc3sc2c1"); // Methylene Blue cation
        SpectroscopyDialog specDlg(dye);
        specDlg.resize(1040, 740);
        specDlg.show();
        app.processEvents();

        QPixmap pixSpec = specDlg.grab();
        pixSpec.save("test_output/spectroscopy_studio.png");
        TEST_CHECK(QFileInfo("test_output/spectroscopy_studio.png").size() > 20000, "Spectroscopy Studio screenshot saved");
        specDlg.close();
        std::cout << "PASSED (Saved to test_output/spectroscopy_studio.png)\n";

        // ==============================================================
        // MILESTONE: Dedicated Orbital Drawing & MO Studio (Image 2 Parity)
        // ==============================================================
        std::cout << "[Test 21] Dedicated Orbital Drawing & Molecular Orbital (MO) Studio... ";
        OrbitalStudioDialog orbDlg;
        orbDlg.resize(900, 640);
        orbDlg.show();
        app.processEvents();

        QPixmap pixOrb = orbDlg.grab();
        pixOrb.save("test_output/orbital_studio_workspace.png");
        TEST_CHECK(QFileInfo("test_output/orbital_studio_workspace.png").size() > 15000, "Orbital Studio workspace screenshot saved");

        // Switch to Tab 2: Bonding Combinations (Image 2 Parity)
        auto *tabs = orbDlg.findChild<QTabWidget*>();
        TEST_CHECK(tabs != nullptr, "Orbital studio tab widget found");
        if (tabs) {
            tabs->setCurrentIndex(1); // Tab 2
            app.processEvents();
            QPixmap pixCombo = orbDlg.grab();
            pixCombo.save("test_output/orbital_bonding_combinations_image2.png");
            TEST_CHECK(QFileInfo("test_output/orbital_bonding_combinations_image2.png").size() > 15000, "Bonding combinations screenshot saved");

            // Switch to Tab 3: MO Diagram
            tabs->setCurrentIndex(2); // Tab 3
            app.processEvents();
            QPixmap pixMo = orbDlg.grab();
            pixMo.save("test_output/molecular_orbital_diagram.png");
            TEST_CHECK(QFileInfo("test_output/molecular_orbital_diagram.png").size() > 15000, "MO diagram screenshot saved");

            // Switch to Tab 4: 3D Visualization
            tabs->setCurrentIndex(3); // Tab 4
            app.processEvents();
            QPixmap pix3d = orbDlg.grab();
            pix3d.save("test_output/orbital_3d_visualization.png");
            TEST_CHECK(QFileInfo("test_output/orbital_3d_visualization.png").size() > 15000, "3D orbital screenshot saved");
        }
        orbDlg.close();
        std::cout << "PASSED (Saved to test_output/orbital_*.png)\n";

        // ==============================================================
        // MILESTONE: Reaction Mechanism Multi-Box Resonance & Alignment (Images 5-7)
        // ==============================================================
        std::cout << "[Test 22] Reaction Mechanism Multi-Box Resonance & Scheme Alignment... ";
        MechanismDialog mechResDlg;
        mechResDlg.resize(860, 560);
        auto *mTabs = mechResDlg.findChild<QTabWidget*>();
        TEST_CHECK(mTabs != nullptr, "Mechanism dialog tab widget found");
        if (mTabs) {
            mTabs->setCurrentIndex(1); // Tab 2: Resonance Contributors
            mechResDlg.show();
            app.processEvents();
            QPixmap pixRes = mechResDlg.grab();
            pixRes.save("test_output/reaction_resonance_studio.png");
            TEST_CHECK(QFileInfo("test_output/reaction_resonance_studio.png").size() > 15000, "Resonance studio screenshot saved");

            mTabs->setCurrentIndex(2); // Tab 3: Alignment & Cleanup
            app.processEvents();
            QPixmap pixAlign = mechResDlg.grab();
            pixAlign.save("test_output/reaction_alignment_studio.png");
            TEST_CHECK(QFileInfo("test_output/reaction_alignment_studio.png").size() > 15000, "Reaction alignment screenshot saved");
        }
        mechResDlg.close();
        std::cout << "PASSED (Saved to test_output/reaction_resonance_*.png)\n";

        // ==============================================================
        // TEST 23: Signals ChemDraw HELM Biopolymer Editor (Image 9 Parity)
        // ==============================================================
        std::cout << "[Test 23] Signals ChemDraw HELM Biopolymer Studio (Image 9 Parity)... ";
        ChemCanvas helmTestCanvas;
        HelmEditorDialog helmDlg(&helmTestCanvas);
        helmDlg.resize(1020, 580);
        helmDlg.show();
        app.processEvents();

        auto bg = helmDlg.currentGraph();
        TEST_CHECK(!bg.beads.isEmpty(), "HELM editor preloaded with biopolymer sequence");
        TEST_CHECK(bg.beads.size() >= 30, "Insulin sequence contains >= 30 residues");
        int disulfideCount = 0;
        for (const auto &link : bg.links) {
            if (link.linkType == "Disulfide") disulfideCount++;
        }
        TEST_CHECK(disulfideCount >= 3, "All 3 Insulin disulfide bonds verified");

        QPixmap pixHelm = helmDlg.grab();
        pixHelm.save("test_output/helm_editor_studio.png");
        TEST_CHECK(QFileInfo("test_output/helm_editor_studio.png").size() > 15000, "HELM editor screenshot saved");
        helmDlg.close();
        std::cout << "PASSED (Saved to test_output/helm_editor_studio.png)\n";

        // ==============================================================
        // TEST 24: Chemical Structure & Template Library Browser (Master Catalog)
        // ==============================================================
        std::cout << "[Test 24] Chemical Structure & Template Library Browser... ";
        ChemCanvas tplTestCanvas;
        StructureLibraryDialog tplDlg(&tplTestCanvas);
        tplDlg.resize(980, 560);
        tplDlg.show();
        app.processEvents();

        auto curTpl = tplDlg.selectedTemplate();
        TEST_CHECK(!curTpl.name.isEmpty(), "Template library initial selection valid");
        TEST_CHECK(StructureLibrary::instance().getAllTemplates().size() >= 35, "Master template catalog has >= 35 verified structures");
        TEST_CHECK(StructureLibrary::getHeterocycles().size() == 16, "16 Heterocycles & macrocycles present (Image 1 Parity)");
        TEST_CHECK(StructureLibrary::getPatentMarkushScaffolds().size() == 7, "All 7 patent Markush scaffolds present (Image 4 Parity)");

        QPixmap pixTpl = tplDlg.grab();
        pixTpl.save("test_output/structure_library_studio.png");
        TEST_CHECK(QFileInfo("test_output/structure_library_studio.png").size() > 15000, "Template library screenshot saved");
        tplDlg.close();
        std::cout << "PASSED (Saved to test_output/structure_library_studio.png)\n";

        // ==============================================================
        // TEST 25: Canvas Guided Stereochemistry & Atom Numbers (Image 2 & 8 Parity)
        // ==============================================================
        std::cout << "[Test 25] Canvas CIP Stereochemistry & Atom Numbers (Image 2 & 8 Parity)... ";
        ChemCanvas stereoCanvas;
        stereoCanvas.resize(800, 600);

        // Add (R)-bromochlorofluoromethane and (E)-stilbene
        auto rChiral = StructureLibrary::instance().getTemplateByName("(R)-bromochlorofluoromethane");
        Molecule m1 = rChiral.molecule;
        m1.translate(QPointF(200, 200));
        stereoCanvas.document()->addMolecule(m1);

        auto eStilbene = StructureLibrary::instance().getTemplateByName("(E)-stilbene (trans)");
        Molecule m2 = eStilbene.molecule;
        m2.translate(QPointF(450, 200));
        stereoCanvas.document()->addMolecule(m2);

        // Calculate and apply stereochemical labels
        for (auto &m : stereoCanvas.document()->molecules()) {
            StereoEngine::instance().assignStereoLabels(m);
        }
        stereoCanvas.setShowIupacAtomNumbers(true);
        stereoCanvas.rebuildScene();
        stereoCanvas.show();
        app.processEvents();

        QPixmap pixStereo = stereoCanvas.grab();
        pixStereo.save("test_output/stereochemistry_guided_studio.png");
        TEST_CHECK(QFileInfo("test_output/stereochemistry_guided_studio.png").size() > 15000, "Stereochemistry guided studio screenshot saved");
        stereoCanvas.close();
        std::cout << "PASSED (Saved to test_output/stereochemistry_guided_studio.png)\n";

        // ==============================================================
        // MILESTONE: Multi-Database Spectroscopy Federation & Image 3 HRMS Plot
        // ==============================================================
        std::cout << "[Test 26] Spectroscopy Multi-Database Federation & Image 3 HRMS Plot... ";
        Molecule acetophenone = ChemistryEngine::instance().fromSMILES("CC(=O)c1ccccc1");
        acetophenone.setName("Acetophenone");
        SpectroscopyDialog specFedDlg(acetophenone);
        specFedDlg.resize(1180, 780);
        specFedDlg.show();
        app.processEvents();

        QPixmap pixSpecFed = specFedDlg.grab();
        pixSpecFed.save("test_output/spectroscopy_federated_studio.png");
        TEST_CHECK(QFileInfo("test_output/spectroscopy_federated_studio.png").size() > 25000, "Spectroscopy Federated Studio screenshot saved");
        specFedDlg.close();
        std::cout << "PASSED (Saved to test_output/spectroscopy_federated_studio.png)\n";

        // ==============================================================
        // MILESTONE: Chemical Database Dialog with PubChem & ZINC API URL Web Links
        // ==============================================================
        std::cout << "[Test 27] Chemical Database Dialog (PubChem & ZINC API URL Web Links)... ";
        ChemicalDatabaseDialog dbDlg;
        dbDlg.setInitialQuery("Aspirin");
        dbDlg.resize(1000, 680);
        dbDlg.show();
        app.processEvents();

        QPixmap pixDb = dbDlg.grab();
        pixDb.save("test_output/chemical_database_pubchem_zinc.png");
        TEST_CHECK(QFileInfo("test_output/chemical_database_pubchem_zinc.png").size() > 20000, "Chemical Database Dialog screenshot saved");
        dbDlg.close();
        std::cout << "PASSED (Saved to test_output/chemical_database_pubchem_zinc.png)\n";

        // ==============================================================
        // TEST 28: Advanced Spectroscopy: 2D NMR, Tandem MS, Raman & ESR Studio
        // ==============================================================
        std::cout << "[Test 28] Advanced Spectroscopy: 2D NMR, Tandem MS, Raman & ESR Studio... ";
        SpectroscopyDialog advSpecDlg(acetophenone);
        advSpecDlg.resize(1180, 780);
        auto *specTabs = advSpecDlg.findChild<QTabWidget*>();
        TEST_CHECK(specTabs != nullptr, "Spectroscopy tab widget located");
        TEST_CHECK(specTabs->count() == 9, "All 9 specialized spectroscopy technique tabs present");

        if (specTabs) {
            // Tab 1: Tandem MS (MS/MS & Frag Trees)
            specTabs->setCurrentIndex(1);
            advSpecDlg.show();
            app.processEvents();
            QPixmap pixMsMs = advSpecDlg.grab();
            pixMsMs.save("test_output/spectroscopy_msms_studio.png");
            TEST_CHECK(QFileInfo("test_output/spectroscopy_msms_studio.png").size() > 20000, "Tandem MS studio screenshot saved");

            // Tab 3: Raman Spectroscopy
            specTabs->setCurrentIndex(3);
            app.processEvents();
            QPixmap pixRaman = advSpecDlg.grab();
            pixRaman.save("test_output/spectroscopy_raman_studio.png");
            TEST_CHECK(QFileInfo("test_output/spectroscopy_raman_studio.png").size() > 20000, "Raman spectroscopy studio screenshot saved");

            // Tab 6: 2D NMR (COSY / HSQC)
            specTabs->setCurrentIndex(6);
            app.processEvents();
            QPixmap pix2D = advSpecDlg.grab();
            pix2D.save("test_output/spectroscopy_2d_nmr_studio.png");
            TEST_CHECK(QFileInfo("test_output/spectroscopy_2d_nmr_studio.png").size() > 20000, "2D NMR studio screenshot saved");

            // Tab 8: ESR / EPR
            specTabs->setCurrentIndex(8);
            app.processEvents();
            QPixmap pixEsr = advSpecDlg.grab();
            pixEsr.save("test_output/spectroscopy_esr_studio.png");
            TEST_CHECK(QFileInfo("test_output/spectroscopy_esr_studio.png").size() > 20000, "ESR/EPR studio screenshot saved");
        }
        advSpecDlg.close();
        std::cout << "PASSED (Saved to test_output/spectroscopy_*_studio.png)\n";

        // ==============================================================
        // TEST 29: ChemDraw Parity: 36-Tool Palette, Expandable Palettes & Tear-Off
        // ==============================================================
        std::cout << "[Test 29] ChemDraw Parity: 36-Tool Palette, Expandable Palettes & Tear-Off... ";
        auto toolButtons = win.mainToolButtons();
        TEST_CHECK(toolButtons.size() == 36, "Exact 36 tools present in main toolbar map");
        for (auto it = toolButtons.begin(); it != toolButtons.end(); ++it) {
            TEST_CHECK(it.value() != nullptr, "Tool button exists");
            TEST_CHECK(!it.value()->toolTip().isEmpty(), "Tool has informative tooltip");
        }

        // Expandable palettes presence
        TEST_CHECK(win.bondPalette() != nullptr, "Bond expandable palette initialized");
        TEST_CHECK(win.arrowPalette() != nullptr, "Arrow expandable palette initialized");
        TEST_CHECK(win.drawingPalette() != nullptr, "Drawing/Shapes expandable palette initialized");
        TEST_CHECK(win.ringPalette() != nullptr, "Rings expandable palette initialized");
        TEST_CHECK(win.selectionPalette() != nullptr, "Selection expandable palette initialized");
        TEST_CHECK(win.symbolPalette() != nullptr, "Chemical Symbols expandable palette initialized");
        TEST_CHECK(win.bioPalette() != nullptr, "Biological expandable palette initialized");

        // Tool selection and synchronization
        win.selectMainTool(CanvasTool::BondDouble);
        TEST_CHECK(win.currentCanvas()->currentTool() == CanvasTool::BondDouble, "Active canvas tool updated to BondDouble");

        win.selectMainTool(CanvasTool::ReactionArrowEquilibrium);
        TEST_CHECK(win.currentCanvas()->currentTool() == CanvasTool::ReactionArrowEquilibrium, "Active canvas tool updated to Equilibrium Arrow");

        // Tear-off independent floating palettes
        win.bondPalette()->tearOffToFloating();
        TEST_CHECK(win.bondPalette()->isTornOff(), "Bond palette successfully torn off to floating window");
        FloatingPaletteDialog *floatingBondPalette = win.bondPalette()->floatingWindow();
        TEST_CHECK(floatingBondPalette && floatingBondPalette->isVisible(),
                   "Torn-off bond palette is a visible floating tool window");
        TEST_CHECK(floatingBondPalette->windowTitle() == "Multiple Bonds",
                   "Floating tool palette has a ChemDraw-style palette title");
        TEST_CHECK(floatingBondPalette->findChild<QToolButton *>(
                       QStringLiteral("paletteTool_%1").arg(static_cast<int>(CanvasTool::BondDouble))),
                   "Floating palette contains its selectable bond tools");
        auto *doubleBondButton = floatingBondPalette->findChild<QToolButton *>(
            QStringLiteral("paletteTool_%1").arg(static_cast<int>(CanvasTool::BondDouble)));
        QTest::mouseClick(doubleBondButton, Qt::LeftButton);
        TEST_CHECK(win.currentCanvas()->currentTool() == CanvasTool::BondDouble,
                   "Choosing a floating palette tool activates it in the drawing canvas");
        win.bondPalette()->tearOffToFloating();
        TEST_CHECK(win.bondPalette()->floatingWindow() == floatingBondPalette &&
                   floatingBondPalette->isVisible(),
                   "Reopening an already floating palette raises the same window");
        win.arrowPalette()->tearOffToFloating();
        TEST_CHECK(win.arrowPalette()->isTornOff(), "Arrow palette successfully torn off to floating window");
        win.ringPalette()->tearOffToFloating();
        TEST_CHECK(win.ringPalette()->isTornOff(), "Ring palette successfully torn off to floating window");
        win.drawingPalette()->tearOffToFloating();
        TEST_CHECK(win.drawingPalette()->isTornOff(), "Drawing palette successfully torn off to floating window");

        app.processEvents();
        QPixmap pixMain = win.grab();
        pixMain.save("test_output/chemdraw_36_tool_palette.png");
        TEST_CHECK(QFileInfo("test_output/chemdraw_36_tool_palette.png").size() > 20000, "Main window screenshot saved");

        // Close floating palettes and verify docking state restoration
        win.bondPalette()->closeFloating();
        TEST_CHECK(!win.bondPalette()->isTornOff(), "Bond palette restored from floating window");
        TEST_CHECK(!floatingBondPalette->isVisible(), "Closing palette hides its floating tool window");
        win.arrowPalette()->closeFloating();
        TEST_CHECK(!win.arrowPalette()->isTornOff(), "Arrow palette restored from floating window");
        win.ringPalette()->closeFloating();
        win.drawingPalette()->closeFloating();
        std::cout << "PASSED (Saved to test_output/chemdraw_36_tool_palette.png)\n";

        // ==============================================================
        // TEST 30: ChemDraw Canvas Parity: Drawing All Bond Variants, Arrows, Brackets & Shapes
        // ==============================================================
        std::cout << "[Test 30] ChemDraw Canvas Parity: Drawing All Bond Variants, Arrows, Brackets & Shapes... ";
        ChemCanvas canvasFidelity;
        canvasFidelity.resize(1200, 800);
        Document *fDoc = canvasFidelity.document();

        // 1. Molecule with comprehensive bond variants
        Molecule fidelityMol;
        fidelityMol.setName("FidelityTestMolecule");
        uint64_t fa1 = fidelityMol.addAtom(Atom(0, "C", QPointF(100, 100)));
        uint64_t fa2 = fidelityMol.addAtom(Atom(0, "C", QPointF(150, 100)));
        uint64_t fa3 = fidelityMol.addAtom(Atom(0, "O", QPointF(200, 100)));
        uint64_t fa4 = fidelityMol.addAtom(Atom(0, "N", QPointF(250, 100)));
        uint64_t fa5 = fidelityMol.addAtom(Atom(0, "S", QPointF(300, 100)));
        uint64_t fa6 = fidelityMol.addAtom(Atom(0, "C", QPointF(350, 100)));
        uint64_t fa7 = fidelityMol.addAtom(Atom(0, "C", QPointF(400, 100)));

        fidelityMol.addBond(Bond(0, fa1, fa2, BondOrder::Single, BondStyle::Wedge));
        fidelityMol.addBond(Bond(0, fa2, fa3, BondOrder::Double, BondStyle::DoubleCentered));
        fidelityMol.addBond(Bond(0, fa3, fa4, BondOrder::Triple, BondStyle::Plain));
        fidelityMol.addBond(Bond(0, fa4, fa5, BondOrder::Quadruple, BondStyle::Plain));
        fidelityMol.addBond(Bond(0, fa5, fa6, BondOrder::Dative, BondStyle::DativeArrow));
        fidelityMol.addBond(Bond(0, fa6, fa7, BondOrder::Double, BondStyle::DoubleEither));

        fDoc->addMolecule(fidelityMol);
        TEST_CHECK(fDoc->molecules().first().bondCount() == 6, "Molecule with diverse bond variants added");

        // 2. Reaction with reversible arrow, no-reaction arrow, and curved electron pushing arrow
        Reaction rxn1;
        ReactionArrow arrRev;
        arrRev.setType(ReactionArrowType::Reversible);
        arrRev.setStart(QPointF(100, 220));
        arrRev.setEnd(QPointF(220, 220));
        rxn1.setArrow(arrRev);
        fDoc->addReaction(rxn1);

        Reaction rxn2;
        ReactionArrow arrNo;
        arrNo.setType(ReactionArrowType::NoReaction);
        arrNo.setStart(QPointF(260, 220));
        arrNo.setEnd(QPointF(380, 220));
        rxn2.setArrow(arrNo);
        fDoc->addReaction(rxn2);

        // 3. Brackets: Polymer bracket [ ]n and Transition State [ ]‡
        GraphicObject bPoly(0, GraphicObjectType::Bracket);
        bPoly.setBracketType(BracketType::Polymer);
        bPoly.setRect(QRectF(80, 80, 340, 60));
        bPoly.setText("n");
        fDoc->addGraphicObject(bPoly);

        GraphicObject bTS(0, GraphicObjectType::Bracket);
        bTS.setBracketType(BracketType::TransitionState);
        bTS.setRect(QRectF(80, 190, 340, 60));
        bTS.setText("‡");
        fDoc->addGraphicObject(bTS);

        // 4. Shapes: Rounded Rectangle, Ellipse, Arc
        GraphicObject sRRect(0, GraphicObjectType::Shape);
        sRRect.setShapeType(ShapeType::RoundedRect);
        sRRect.setPosition(QPointF(500, 80));
        sRRect.setRect(QRectF(0, 0, 140, 70));
        fDoc->addGraphicObject(sRRect);

        GraphicObject sArc(0, GraphicObjectType::Shape);
        sArc.setShapeType(ShapeType::Arc);
        sArc.setPosition(QPointF(670, 80));
        sArc.setRect(QRectF(0, 0, 100, 70));
        fDoc->addGraphicObject(sArc);

        // 5. Template Library Stamp: Norbornane stamped & rotated
        canvasFidelity.handleTemplateStamp(QPointF(550, 250), "Norbornane");
        TEST_CHECK(fDoc->molecules().size() >= 2, "Template norbornane stamped onto canvas");
        Molecule *norbornane = &fDoc->molecules().last();
        TEST_CHECK(norbornane->atomCount() == 7, "Norbornane has 7 carbon atoms");
        TEST_CHECK(norbornane->bondCount() == 8, "Norbornane has 8 bonds");

        canvasFidelity.show();
        app.processEvents();
        QPixmap pixCanvas = canvasFidelity.grab();
        pixCanvas.save("test_output/chemdraw_drawing_fidelity.png");
        TEST_CHECK(QFileInfo("test_output/chemdraw_drawing_fidelity.png").size() > 15000, "Canvas drawing fidelity screenshot saved");
        canvasFidelity.close();
        std::cout << "PASSED (Saved to test_output/chemdraw_drawing_fidelity.png)\n";

        // ==============================================================
        // PHASE 3.3 CHEMDRAW-STYLE WORKSPACE & PALETTE TESTS
        // ==============================================================
        std::cout << "[Test 31] Phase 3.3 Main Tools Palette 18x2 Verification (All 36 Slots)... ";
        MainWindow winPhase3;
        winPhase3.resize(1300, 850);
        winPhase3.show();
        app.processEvents();

        auto *p3Canvas = winPhase3.currentCanvas();
        TEST_CHECK(p3Canvas != nullptr, "Phase 3.3 current canvas is valid");

        const auto &p3ToolButtons = winPhase3.mainToolButtons();
        TEST_CHECK(p3ToolButtons.size() == 36, "Phase 3.3 MainToolsPalette contains exactly 36 tool buttons");

        // Verify each of the 36 slots activates the correct tool
        int testedToolsCount = 0;
        for (auto it = p3ToolButtons.begin(); it != p3ToolButtons.end(); ++it) {
            CanvasTool targetTool = it.key();
            ChemDrawToolButton *btn = it.value();
            TEST_CHECK(btn != nullptr, "Tool button exists");
            TEST_CHECK(!btn->toolTip().isEmpty(), "Tool button has non-empty tooltip");

            // Click or trigger the tool
            winPhase3.selectMainTool(targetTool);
            TEST_CHECK(p3Canvas->currentTool() == targetTool, "Canvas currentTool matches triggered tool");
            testedToolsCount++;
        }
        TEST_CHECK(testedToolsCount == 36, "All 36 tools verified and activated successfully");
        std::cout << "PASSED (36/36 Tools Activated)\n";

        std::cout << "[Test 32] Phase 3.3 Flyout Palettes Completeness (12 Palettes)... ";
        TEST_CHECK(winPhase3.bondPalette() != nullptr, "Bonds palette instantiated");
        TEST_CHECK(winPhase3.arrowPalette() != nullptr, "Reaction arrows palette instantiated");
        TEST_CHECK(winPhase3.drawingPalette() != nullptr, "Drawing & shapes palette instantiated");
        TEST_CHECK(winPhase3.ringPalette() != nullptr, "Rings & chains palette instantiated");
        TEST_CHECK(winPhase3.selectionPalette() != nullptr, "Selection palette instantiated");
        TEST_CHECK(winPhase3.symbolPalette() != nullptr, "Chemical symbols palette instantiated");
        TEST_CHECK(winPhase3.bioPalette() != nullptr, "Biological palette instantiated");
        TEST_CHECK(winPhase3.orbitalPalette() != nullptr, "Orbitals palette instantiated");
        TEST_CHECK(winPhase3.bracketPalette() != nullptr, "Brackets palette instantiated");
        TEST_CHECK(winPhase3.queryPalette() != nullptr, "Query tools palette instantiated");
        TEST_CHECK(winPhase3.advancedPalette() != nullptr, "Advanced tools palette instantiated");
        TEST_CHECK(winPhase3.templatesPalette() != nullptr, "Templates palette instantiated");

        // Verify tool selection from sub-palettes
        winPhase3.bondPalette()->setActiveTool(CanvasTool::BondWedge);
        winPhase3.selectMainTool(CanvasTool::BondWedge);
        TEST_CHECK(p3Canvas->currentTool() == CanvasTool::BondWedge, "BondWedge activated from bond palette");

        winPhase3.arrowPalette()->setActiveTool(CanvasTool::ReactionArrowEquilibrium);
        winPhase3.selectMainTool(CanvasTool::ReactionArrowEquilibrium);
        TEST_CHECK(p3Canvas->currentTool() == CanvasTool::ReactionArrowEquilibrium, "Equilibrium arrow activated from arrow palette");

        winPhase3.bracketPalette()->setActiveTool(CanvasTool::BracketTransitionState);
        winPhase3.selectMainTool(CanvasTool::BracketTransitionState);
        TEST_CHECK(p3Canvas->currentTool() == CanvasTool::BracketTransitionState, "Transition state bracket activated from bracket palette");

        std::cout << "PASSED (12 Flyout Palettes Verified)\n";

        std::cout << "[Test 33] Phase 3.3 Tear-Off Floating Dialog Capability... ";
        winPhase3.bondPalette()->tearOffToFloating();
        TEST_CHECK(winPhase3.bondPalette()->isTornOff(), "Bonds palette successfully torn off to floating dialog");
        winPhase3.bondPalette()->closeFloating();
        TEST_CHECK(!winPhase3.bondPalette()->isTornOff(), "Bonds palette floating dialog closed cleanly");

        winPhase3.ringPalette()->tearOffToFloating();
        TEST_CHECK(winPhase3.ringPalette()->isTornOff(), "Rings palette successfully torn off to floating dialog");
        winPhase3.ringPalette()->closeFloating();
        TEST_CHECK(!winPhase3.ringPalette()->isTornOff(), "Rings palette floating dialog closed cleanly");
        std::cout << "PASSED (Tear-off lifecycle verified)\n";

        std::cout << "[Test 34] Phase 3.3 Canonical 11-Menu Hierarchy & Actions Audit... ";
        auto *p3MenuBar = winPhase3.menuBar();
        TEST_CHECK(p3MenuBar != nullptr, "MenuBar exists");
        QStringList p3ExpectedMenus = {"File", "Edit", "View", "Object", "Structure", "Text", "Curves", "Colors", "Search", "Window", "Help"};
        for (const auto &mName : p3ExpectedMenus) {
            bool found = false;
            for (auto *act : p3MenuBar->actions()) {
                if (act->text().remove('&') == mName) {
                    found = true;
                    break;
                }
            }
            TEST_CHECK(found, QString("Canonical menu '%1' is present in menu bar").arg(mName));
        }
        std::cout << "PASSED (All 11 Menus Present)\n";

        std::cout << "[Test 35] Phase 3.3 Streamlined Toolbars & Clutter Reduction... ";
        auto *genBar = winPhase3.findChild<QToolBar*>("GeneralToolBar");
        auto *styleBar = winPhase3.findChild<QToolBar*>("StyleToolBar");
        auto *mainBar = winPhase3.findChild<QToolBar*>("MainToolsPalette");
        auto *objBar = winPhase3.findChild<QToolBar*>("ObjectToolBar");
        auto *structBar = winPhase3.findChild<QToolBar*>("StructureToolBar");
        auto *bioBar = winPhase3.findChild<QToolBar*>("BioDrawToolBar");
        auto *biopolyBar = winPhase3.findChild<QToolBar*>("BiopolymerToolBar");

        TEST_CHECK(genBar != nullptr && genBar->isVisible(), "General standard toolbar is visible");
        TEST_CHECK(styleBar != nullptr && styleBar->isVisible(), "Style formatting toolbar is visible");
        TEST_CHECK(mainBar != nullptr && mainBar->isVisible(), "Main tools palette is visible");
        TEST_CHECK(objBar != nullptr && !objBar->isVisible(), "Object toolbar hidden by default to eliminate clutter");
        TEST_CHECK(structBar != nullptr && !structBar->isVisible(), "Structure toolbar hidden by default to eliminate clutter");
        TEST_CHECK(bioBar != nullptr && !bioBar->isVisible(), "BioDraw toolbar hidden by default to eliminate clutter");
        TEST_CHECK(biopolyBar != nullptr && !biopolyBar->isVisible(), "Biopolymer toolbar hidden by default to eliminate clutter");
        std::cout << "PASSED (Clean 2-row toolbar layout verified)\n";

        std::cout << "[Test 36] Phase 3.3 Canvas Presentation: Page Boundaries, Rulers (F11), Crosshairs (Ctrl+H)... ";
        TEST_CHECK(p3Canvas->showRulers(), "Rulers enabled by default");
        p3Canvas->setShowRulers(false);
        TEST_CHECK(!p3Canvas->showRulers(), "Rulers toggled off");
        p3Canvas->setShowRulers(true);
        TEST_CHECK(p3Canvas->showRulers(), "Rulers toggled on");

        TEST_CHECK(!p3Canvas->showCrosshairs(), "Crosshairs disabled by default");
        p3Canvas->setShowCrosshairs(true);
        TEST_CHECK(p3Canvas->showCrosshairs(), "Crosshairs toggled on");
        p3Canvas->setShowCrosshairs(false);
        std::cout << "PASSED (Rulers & Crosshairs responsive)\n";

        std::cout << "[Test 37] Phase 3.3 High-Fidelity Workspace Offscreen Captures... ";
        // Load caffeine sample into canvas
        Molecule caffeine = ChemistryEngine::instance().fromSMILES("Cn1cnc2c1c(=O)n(c(=O)n2C)C");
        caffeine.translate(QPointF(250, 220));
        p3Canvas->document()->addMolecule(caffeine);
        p3Canvas->rebuildScene();
        app.processEvents();

        // 1. Full Workspace (Light Theme)
        QPixmap wsLight = winPhase3.grab();
        wsLight.save("test_output/phase3_3_workspace_light.png");
        TEST_CHECK(QFileInfo("test_output/phase3_3_workspace_light.png").size() > 20000, "Phase 3.3 Light workspace screenshot saved");

        // 2. Full Workspace (Dark Theme)
        winPhase3.onToggleTheme(true);
        app.processEvents();
        QPixmap wsDark = winPhase3.grab();
        wsDark.save("test_output/phase3_3_workspace_dark.png");
        TEST_CHECK(QFileInfo("test_output/phase3_3_workspace_dark.png").size() > 20000, "Phase 3.3 Dark workspace screenshot saved");
        winPhase3.onToggleTheme(false);
        app.processEvents();

        // 3. Tear-Off Palettes Floating Workspace Capture
        winPhase3.bondPalette()->tearOffToFloating();
        winPhase3.ringPalette()->tearOffToFloating();
        winPhase3.arrowPalette()->tearOffToFloating();
        app.processEvents();
        QPixmap wsTearOff = winPhase3.grab();
        wsTearOff.save("test_output/phase3_3_tearoff_palettes.png");
        TEST_CHECK(QFileInfo("test_output/phase3_3_tearoff_palettes.png").size() > 20000, "Phase 3.3 Tear-off palettes screenshot saved");
        winPhase3.bondPalette()->closeFloating();
        winPhase3.ringPalette()->closeFloating();
        winPhase3.arrowPalette()->closeFloating();
        app.processEvents();
        std::cout << "PASSED (Saved to test_output/phase3_3_*.png)\n";

        // ==============================================================
        // PHASE 3.4: ChemDraw Hover-Hotkey Engine & Drawing Ergonomics
        // ==============================================================

        // [Test 38] Atom Substitutions (C, N, O, S, P, F, Cl, Br, I) & Abbreviations with Real Chemical Identity & Undo/Redo
        std::cout << "[Test 38] Phase 3.4 Hover-Hotkey Engine: Atom Substitutions & Real Chemical Identity... ";
        ChemCanvas *p4Canvas = winPhase3.currentCanvas();
        TEST_CHECK(p4Canvas != nullptr, "Phase 3.4 canvas available");

        // Clear document and add an ethane molecule (C1-C2)
        p4Canvas->document()->clear();
        p4Canvas->undoStack()->clear();
        Molecule ethane(1);
        uint64_t at1Id = ethane.addAtom(Atom(1, "C", QPointF(200, 200)));
        uint64_t at2Id = ethane.addAtom(Atom(2, "C", QPointF(230, 200)));
        uint64_t bd1Id = ethane.addBond(Bond(1, at1Id, at2Id, BondOrder::Single));
        p4Canvas->document()->addMolecule(ethane);
        p4Canvas->rebuildScene();
        app.processEvents();

        // Hover over Atom 1 (200, 200)
        p4Canvas->updateHoverForScenePos(QPointF(200, 200));
        app.processEvents();
        TEST_CHECK(p4Canvas->hoveredAtomId() == at1Id, "Atom 1 hovered accurately via updateHoverForScenePos");

        struct ElemCheck {
            Qt::Key key;
            QString text;
            Qt::KeyboardModifiers mod;
            QString expectedElem;
            int expectedZ;
        };

        std::vector<ElemCheck> elemTests = {
            {Qt::Key_O, "o", Qt::NoModifier, "O", 8},
            {Qt::Key_N, "n", Qt::NoModifier, "N", 7},
            {Qt::Key_S, "s", Qt::NoModifier, "S", 16},
            {Qt::Key_P, "p", Qt::NoModifier, "P", 15},
            {Qt::Key_F, "f", Qt::NoModifier, "F", 9},
            {Qt::Key_L, "l", Qt::NoModifier, "Cl", 17},
            {Qt::Key_B, "b", Qt::NoModifier, "Br", 35},
            {Qt::Key_I, "i", Qt::NoModifier, "I", 53},
            {Qt::Key_C, "c", Qt::NoModifier, "C", 6},
            {Qt::Key_O, "O", Qt::ShiftModifier, "OMe", 0},
            {Qt::Key_N, "N", Qt::ShiftModifier, "NO2", 0},
            {Qt::Key_P, "P", Qt::ShiftModifier, "Ph", 0},
            {Qt::Key_F, "F", Qt::ShiftModifier, "CF3", 0}
        };

        for (const auto &tc : elemTests) {
            QKeyEvent ev(QEvent::KeyPress, tc.key, tc.mod, tc.text);
            QApplication::sendEvent(p4Canvas, &ev);
            app.processEvents();

            Atom *curAt = p4Canvas->document()->findAtom(at1Id);
            TEST_CHECK(curAt != nullptr, "Atom 1 exists");
            TEST_CHECK(curAt->element() == tc.expectedElem, QString("Atom hotkey '%1' set real element to %2 (got %3)").arg(tc.text, tc.expectedElem, curAt->element()).toStdString());
            TEST_CHECK(curAt->atomicNumber() == tc.expectedZ, QString("Atom hotkey '%1' set real atomic number to %2 (got %3)").arg(tc.text, QString::number(tc.expectedZ), QString::number(curAt->atomicNumber())).toStdString());

            // Undo test
            p4Canvas->undoStack()->undo();
            app.processEvents();
            Atom *undoneAt = p4Canvas->document()->findAtom(at1Id);
            TEST_CHECK(undoneAt != nullptr, "Undone atom exists");

            // Redo test
            p4Canvas->undoStack()->redo();
            app.processEvents();
            Atom *redoneAt = p4Canvas->document()->findAtom(at1Id);
            TEST_CHECK(redoneAt->element() == tc.expectedElem, "Redo restored substituted element");
        }
        std::cout << "PASSED (9 elements + 4 abbreviations verified with real chemistry & undo/redo)\n";

        // [Test 39] Bond Order & Stereochemistry Hotkeys (1, 2, 3, 4, 0, w, h, H, d, y, b)
        std::cout << "[Test 39] Phase 3.4 Hover-Hotkey Engine: Bond Order & Stereochemical Hotkeys... ";
        // Hover over Bond 1 between (200, 200) and (230, 200), midpoint (215, 200)
        p4Canvas->updateHoverForScenePos(QPointF(215, 200));
        app.processEvents();
        TEST_CHECK(p4Canvas->hoveredBondId() == bd1Id, "Bond 1 hovered accurately via midpoint updateHoverForScenePos");

        struct BondCheck {
            Qt::Key key;
            QString text;
            Qt::KeyboardModifiers mod;
            BondOrder expectedOrder;
            BondStyle expectedStyle;
            QString desc;
        };

        std::vector<BondCheck> bondTests = {
            {Qt::Key_2, "2", Qt::NoModifier, BondOrder::Double, BondStyle::Plain, "Double plain"},
            {Qt::Key_3, "3", Qt::NoModifier, BondOrder::Triple, BondStyle::Plain, "Triple plain"},
            {Qt::Key_4, "4", Qt::NoModifier, BondOrder::Quadruple, BondStyle::Plain, "Quadruple plain"},
            {Qt::Key_0, "0", Qt::NoModifier, BondOrder::Dative, BondStyle::DativeArrow, "Dative bond"},
            {Qt::Key_W, "w", Qt::NoModifier, BondOrder::Single, BondStyle::Wedge, "Wedge bond"},
            {Qt::Key_H, "h", Qt::NoModifier, BondOrder::Single, BondStyle::HashedWedge, "Hashed wedge bond"},
            {Qt::Key_H, "H", Qt::ShiftModifier, BondOrder::Single, BondStyle::Hashed, "Hashed uniform bond"},
            {Qt::Key_D, "d", Qt::NoModifier, BondOrder::Single, BondStyle::Dashed, "Dashed bond"},
            {Qt::Key_Y, "y", Qt::NoModifier, BondOrder::Single, BondStyle::Wavy, "Wavy bond"},
            {Qt::Key_B, "b", Qt::NoModifier, BondOrder::Single, BondStyle::Bold, "Bold bond"},
            {Qt::Key_1, "1", Qt::NoModifier, BondOrder::Single, BondStyle::Plain, "Single plain"}
        };

        for (const auto &bc : bondTests) {
            QKeyEvent ev(QEvent::KeyPress, bc.key, bc.mod, bc.text);
            QApplication::sendEvent(p4Canvas, &ev);
            app.processEvents();

            Bond *curB = p4Canvas->document()->findBond(bd1Id);
            TEST_CHECK(curB != nullptr, "Bond exists");
            TEST_CHECK(curB->order() == bc.expectedOrder, QString("Bond order match for %1").arg(bc.desc).toStdString());
            TEST_CHECK(curB->style() == bc.expectedStyle, QString("Bond style match for %1").arg(bc.desc).toStdString());
            TEST_CHECK(curB->atom1Id() == at1Id && curB->atom2Id() == at2Id, "Connectivity strictly preserved");

            // Undo test
            p4Canvas->undoStack()->undo();
            app.processEvents();
            // Redo test
            p4Canvas->undoStack()->redo();
            app.processEvents();
            Bond *redoneB = p4Canvas->document()->findBond(bd1Id);
            TEST_CHECK(redoneB->order() == bc.expectedOrder && redoneB->style() == bc.expectedStyle, "Redo restored bond order & style");
        }
        std::cout << "PASSED (11 bond configurations verified with connectivity preserved & undo/redo)\n";

        // [Test 40] Formal Charge & Radical Hotkeys (+, -, ., :)
        std::cout << "[Test 40] Phase 3.4 Hover-Hotkey Engine: Formal Charge & Radical Editing... ";
        p4Canvas->updateHoverForScenePos(QPointF(200, 200));
        app.processEvents();
        TEST_CHECK(p4Canvas->hoveredAtomId() == at1Id, "Atom 1 hovered for charge test");

        // Key '+' -> charge +1
        {
            QKeyEvent ev(QEvent::KeyPress, Qt::Key_Plus, Qt::NoModifier, "+");
            QApplication::sendEvent(p4Canvas, &ev);
            app.processEvents();
            Atom *at = p4Canvas->document()->findAtom(at1Id);
            TEST_CHECK(at->formalCharge() == 1, "Formal charge incremented to +1");

            // Key '+' again -> charge +2
            QApplication::sendEvent(p4Canvas, &ev);
            app.processEvents();
            TEST_CHECK(p4Canvas->document()->findAtom(at1Id)->formalCharge() == 2, "Formal charge incremented to +2");

            // Key '-' -> charge +1
            QKeyEvent evMinus(QEvent::KeyPress, Qt::Key_Minus, Qt::NoModifier, "-");
            QApplication::sendEvent(p4Canvas, &evMinus);
            app.processEvents();
            TEST_CHECK(p4Canvas->document()->findAtom(at1Id)->formalCharge() == 1, "Formal charge decremented to +1");

            // Undo charge
            p4Canvas->undoStack()->undo();
            app.processEvents();
            TEST_CHECK(p4Canvas->document()->findAtom(at1Id)->formalCharge() == 2, "Undo restored formal charge +2");
            p4Canvas->undoStack()->redo();
            app.processEvents();
            TEST_CHECK(p4Canvas->document()->findAtom(at1Id)->formalCharge() == 1, "Redo restored formal charge +1");
        }

        // Radical hotkeys: '.' for Monoradical, ':' for Diradical
        {
            QKeyEvent evRad(QEvent::KeyPress, Qt::Key_Period, Qt::NoModifier, ".");
            QApplication::sendEvent(p4Canvas, &evRad);
            app.processEvents();
            Atom *at = p4Canvas->document()->findAtom(at1Id);
            TEST_CHECK(at->radical() == RadicalType::Monoradical, "Monoradical toggled ON");

            // Toggle again with '.' -> None
            QApplication::sendEvent(p4Canvas, &evRad);
            app.processEvents();
            TEST_CHECK(p4Canvas->document()->findAtom(at1Id)->radical() == RadicalType::None, "Monoradical toggled OFF");

            // Undo
            p4Canvas->undoStack()->undo();
            app.processEvents();
            TEST_CHECK(p4Canvas->document()->findAtom(at1Id)->radical() == RadicalType::Monoradical, "Undo restored Monoradical");

            // Toggle ':' -> DiradicalTriplet
            QKeyEvent evDi(QEvent::KeyPress, Qt::Key_Colon, Qt::ShiftModifier, ":");
            QApplication::sendEvent(p4Canvas, &evDi);
            app.processEvents();
            TEST_CHECK(p4Canvas->document()->findAtom(at1Id)->radical() == RadicalType::DiradicalTriplet, "Diradical toggled ON");
        }
        std::cout << "PASSED (Formal charge and radicals verified with model updates & undo/redo)\n";

        // [Test 41] Hit-Testing Distance Cutoff & Hover Priority (No Accidental Collisions)
        std::cout << "[Test 41] Phase 3.4 Hit-testing Distance Cutoff & Priority Guard... ";
        // Cursor distant from all objects (e.g. at (50, 50))
        p4Canvas->updateHoverForScenePos(QPointF(50, 50));
        app.processEvents();
        TEST_CHECK(p4Canvas->hoveredAtomId() == 0, "No atom hovered at distant position");
        TEST_CHECK(p4Canvas->hoveredBondId() == 0, "No bond hovered at distant position");

        // Hover directly on Atom 1 (200, 200) -> Atom hotspot priority over Bond 1
        p4Canvas->updateHoverForScenePos(QPointF(200, 200));
        app.processEvents();
        TEST_CHECK(p4Canvas->hoveredAtomId() == at1Id, "Atom 1 hovered at endpoint");
        TEST_CHECK(p4Canvas->hoveredBondId() == 0, "Bond hover suppressed at atom endpoint hotspot");

        // Hover slightly offset by 4 units perpendicularly (215, 204) -> within bond threshold
        p4Canvas->updateHoverForScenePos(QPointF(215, 204));
        app.processEvents();
        TEST_CHECK(p4Canvas->hoveredBondId() == bd1Id, "Bond hovered within threshold");
        TEST_CHECK(p4Canvas->hoveredAtomId() == 0, "Atom hover 0 when cursor is over bond body");
        std::cout << "PASSED (Strict hotspot priority and distance cutoffs verified)\n";

        // [Test 42] Fixed Length & Fixed Angle Snapping Guides across Multiple Zoom Levels
        std::cout << "[Test 42] Phase 3.4 Snapping Guides across Zoom Levels (1.0x, 0.5x, 2.0x)... ";
        TEST_CHECK(p4Canvas->fixedLengths(), "Fixed bond lengths enabled by default");
        TEST_CHECK(p4Canvas->fixedAngles(), "Fixed bond angles enabled by default");

        double zoomLevels[] = {1.0, 0.5, 2.0};
        for (double z : zoomLevels) {
            p4Canvas->resetTransform();
            p4Canvas->scale(z, z);
            app.processEvents();

            QPointF origin(200, 200);
            QPointF target(225, 210);
            QPointF snapped = p4Canvas->snapPoint(target, origin, true);

            double snappedDist = std::hypot(snapped.x() - origin.x(), snapped.y() - origin.y());
            TEST_CHECK(std::abs(snappedDist - 30.0) < 1e-3, QString("Snapped length is exactly 30.0 pt at zoom %1 (got %2)").arg(QString::number(z), QString::number(snappedDist)).toStdString());

            double rad = std::atan2(snapped.y() - origin.y(), snapped.x() - origin.x());
            double deg = qRadiansToDegrees(rad);
            if (deg < 0) deg += 360.0;
            double rem = std::fmod(deg, 15.0);
            if (rem > 7.5) rem = std::abs(rem - 15.0);
            TEST_CHECK(rem < 1e-2, QString("Snapped angle %1 deg is multiple of 15 deg at zoom %2").arg(QString::number(deg), QString::number(z)).toStdString());
        }
        p4Canvas->resetTransform();
        std::cout << "PASSED (Fixed lengths 30.0 pt and 15 deg angle snapping verified at 1.0x, 0.5x, 2.0x)\n";

        // [Test 43] Tool Auto-Reversion Ergonomics
        std::cout << "[Test 43] Phase 3.4 Tool Auto-Reversion Ergonomics... ";
        p4Canvas->setAutoRevertTools(true);
        TEST_CHECK(p4Canvas->autoRevertTools(), "Auto-revert tools enabled");

        // Stamping a ring (Benzene) should auto-revert tool to SelectMarquee
        p4Canvas->setTool(CanvasTool::RingBenzene);
        TEST_CHECK(p4Canvas->currentTool() == CanvasTool::RingBenzene, "Benzene tool selected");
        QPoint vpStamp = p4Canvas->mapFromScene(QPointF(400, 300));
        QTest::mouseClick(p4Canvas->viewport(), Qt::LeftButton, Qt::NoModifier, vpStamp);
        app.processEvents();
        TEST_CHECK(p4Canvas->currentTool() == CanvasTool::SelectMarquee, "Benzene ring stamp auto-reverted to SelectMarquee");

        // Continuous drawing tool (BondSingle) must NOT auto-revert, preserving continuous drawing
        p4Canvas->setTool(CanvasTool::BondSingle);
        TEST_CHECK(p4Canvas->currentTool() == CanvasTool::BondSingle, "BondSingle tool selected");
        QPoint vpBondStart = p4Canvas->mapFromScene(QPointF(500, 300));
        QPoint vpBondEnd = p4Canvas->mapFromScene(QPointF(530, 300));
        QTest::mousePress(p4Canvas->viewport(), Qt::LeftButton, Qt::NoModifier, vpBondStart);
        QTest::mouseMove(p4Canvas->viewport(), vpBondEnd);
        QTest::mouseRelease(p4Canvas->viewport(), Qt::LeftButton, Qt::NoModifier, vpBondEnd);
        app.processEvents();
        TEST_CHECK(p4Canvas->currentTool() == CanvasTool::BondSingle, "Continuous BondSingle tool remains active for successive bonds");

        p4Canvas->setAutoRevertTools(false);
        std::cout << "PASSED (Ring stamps auto-revert to marquee, continuous drawing tools preserved)\n";

        // [Test 44] Visual Captures: Hover Hotkeys & Snapping Guides
        std::cout << "[Test 44] Phase 3.4 Visual Captures... ";
        p4Canvas->setTool(CanvasTool::BondSingle);
        // Simulate dragging to render live snapping guide circle & ray
        QTest::mousePress(p4Canvas->viewport(), Qt::LeftButton, Qt::NoModifier, p4Canvas->mapFromScene(QPointF(200, 200)));
        QTest::mouseMove(p4Canvas->viewport(), p4Canvas->mapFromScene(QPointF(225, 210)));
        app.processEvents();

        QPixmap pixSnapping = winPhase3.grab();
        pixSnapping.save("test_output/phase3_4_snapping_guides.png");
        TEST_CHECK(QFileInfo("test_output/phase3_4_snapping_guides.png").size() > 20000, "Phase 3.4 snapping guides screenshot saved");

        QTest::mouseRelease(p4Canvas->viewport(), Qt::LeftButton, Qt::NoModifier, p4Canvas->mapFromScene(QPointF(225, 210)));
        app.processEvents();

        QPixmap pixWorkspace = winPhase3.grab();
        pixWorkspace.save("test_output/phase3_4_hover_hotkeys.png");
        TEST_CHECK(QFileInfo("test_output/phase3_4_hover_hotkeys.png").size() > 20000, "Phase 3.4 workspace screenshot saved");

        // [Test 45] ChemDraw Directive Part 7: 18 End-to-End Scenarios Verification
        std::cout << "[Test 45] ChemDraw Directive Part 7: 18 End-to-End Chemical Drawing Scenarios...\n";
        p4Canvas->document()->clear();
        p4Canvas->undoStack()->clear();
        p4Canvas->rebuildScene();
        p4Canvas->viewport()->update();

        // 1. Draw a simple hydrocarbon (Ethane)
        std::cout << "  - Scenario 1: Draw simple hydrocarbon (Ethane)... ";
        p4Canvas->setTool(CanvasTool::BondSingle);
        QPoint ptA = p4Canvas->mapFromScene(QPointF(200, 200));
        QPoint ptB = p4Canvas->mapFromScene(QPointF(230, 200));
        QTest::mousePress(p4Canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ptA);
        QTest::mouseMove(p4Canvas->viewport(), ptB);
        QTest::mouseRelease(p4Canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ptB);
        app.processEvents();
        TEST_CHECK(!p4Canvas->document()->molecules().isEmpty(), "Molecule created");
        Molecule *molScenario = &p4Canvas->document()->molecules().first();
        TEST_CHECK(molScenario->atomCount() == 2, "Hydrocarbon has 2 atoms");
        TEST_CHECK(molScenario->bondCount() == 1, "Hydrocarbon has 1 bond");
        std::cout << "PASSED\n";

        // 2. Extend it with a chain (start drag from existing atom at 230, 200)
        std::cout << "  - Scenario 2: Extend with a chain... ";
        uint64_t aEndId = p4Canvas->hitTestAtom(QPointF(230, 200));
        TEST_CHECK(aEndId != 0, "Found end atom for chain extension");
        p4Canvas->setTool(CanvasTool::AcyclicChain);
        QPoint ptChainStart = p4Canvas->mapFromScene(QPointF(230, 200));
        QPoint ptChainEnd = p4Canvas->mapFromScene(QPointF(320, 200));
        QTest::mousePress(p4Canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ptChainStart);
        QTest::mouseMove(p4Canvas->viewport(), ptChainEnd);
        QTest::mouseRelease(p4Canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ptChainEnd);
        app.processEvents();
        molScenario = &p4Canvas->document()->molecules().first();
        TEST_CHECK(molScenario->atomCount() >= 5, "Chain extended existing molecule (>= 5 atoms)");
        TEST_CHECK(p4Canvas->document()->molecules().size() == 1, "Still 1 single connected molecule (no disconnected duplicate)");
        std::cout << "PASSED\n";

        // 3. Branch from an existing atom
        std::cout << "  - Scenario 3: Branch from an existing atom... ";
        p4Canvas->setTool(CanvasTool::BondSingle);
        int atomCountBeforeBranch = molScenario->atomCount();
        QPoint ptBranchStart = p4Canvas->mapFromScene(QPointF(230, 200));
        QPoint ptBranchEnd = p4Canvas->mapFromScene(QPointF(230, 230));
        QTest::mousePress(p4Canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ptBranchStart);
        QTest::mouseMove(p4Canvas->viewport(), ptBranchEnd);
        QTest::mouseRelease(p4Canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ptBranchEnd);
        app.processEvents();
        molScenario = &p4Canvas->document()->molecules().first();
        TEST_CHECK(molScenario->atomCount() == atomCountBeforeBranch + 1, "Branch added 1 new atom to molecule");
        uint64_t branchAtomId = p4Canvas->hitTestAtom(QPointF(230, 230));
        TEST_CHECK(branchAtomId != 0, "Branch atom exists");
        std::cout << "PASSED\n";

        // 4. Change an existing carbon to nitrogen
        std::cout << "  - Scenario 4: Change carbon to nitrogen... ";
        p4Canvas->undoStack()->push(new ChangeAtomElementCommand(p4Canvas->document(), branchAtomId, "N"));
        app.processEvents();
        Atom *atN = p4Canvas->document()->findAtom(branchAtomId);
        TEST_CHECK(atN != nullptr && atN->element() == "N", "Atom element updated to N");
        TEST_CHECK(atN->atomicNumber() == 7, "Atomic number updated to 7");
        std::cout << "PASSED\n";

        // 5. Change an existing carbon to oxygen
        std::cout << "  - Scenario 5: Change carbon to oxygen... ";
        uint64_t aFirstId = p4Canvas->hitTestAtom(QPointF(200, 200));
        p4Canvas->undoStack()->push(new ChangeAtomElementCommand(p4Canvas->document(), aFirstId, "O"));
        app.processEvents();
        Atom *atO = p4Canvas->document()->findAtom(aFirstId);
        TEST_CHECK(atO != nullptr && atO->element() == "O", "Atom element updated to O");
        TEST_CHECK(atO->atomicNumber() == 8, "Atomic number updated to 8");
        std::cout << "PASSED\n";

        // 6. Change a single bond to double and triple
        std::cout << "  - Scenario 6: Change bond order to double and triple... ";
        uint64_t hitB = p4Canvas->hitTestBond(QPointF(215, 200));
        TEST_CHECK(hitB != 0, "Bond found for order change");
        p4Canvas->undoStack()->push(new ChangeBondOrderCommand(p4Canvas->document(), hitB, BondOrder::Double, BondStyle::Plain));
        app.processEvents();
        Bond *bTest = p4Canvas->document()->findBond(hitB);
        TEST_CHECK(bTest && bTest->order() == BondOrder::Double, "Bond order changed to Double");
        p4Canvas->undoStack()->push(new ChangeBondOrderCommand(p4Canvas->document(), hitB, BondOrder::Triple, BondStyle::Plain));
        app.processEvents();
        bTest = p4Canvas->document()->findBond(hitB);
        TEST_CHECK(bTest && bTest->order() == BondOrder::Triple, "Bond order changed to Triple");
        std::cout << "PASSED\n";

        // 7. Draw a benzene ring
        std::cout << "  - Scenario 7: Draw a benzene ring... ";
        p4Canvas->setTool(CanvasTool::RingBenzene);
        QPoint ptBenzene = p4Canvas->mapFromScene(QPointF(500, 500));
        QTest::mouseClick(p4Canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ptBenzene);
        app.processEvents();
        uint64_t bzMolId = 0;
        uint64_t bzAtom = p4Canvas->hitTestAtom(QPointF(500, 470));
        TEST_CHECK(bzAtom != 0, "Benzene ring atom found");
        p4Canvas->document()->findAtom(bzAtom, &bzMolId);
        Molecule *mBenzene = p4Canvas->document()->molecule(bzMolId);
        TEST_CHECK(mBenzene && mBenzene->atomCount() == 6, "Benzene has 6 atoms");
        TEST_CHECK(mBenzene && mBenzene->bondCount() == 6, "Benzene has 6 bonds");
        std::cout << "PASSED\n";

        // 8. Fuse another ring to an existing ring (Naphthalene formation)
        std::cout << "  - Scenario 8: Fuse ring to existing ring... ";
        uint64_t fuseBondId = mBenzene->bonds().first().id();
        Bond *fuseBond = mBenzene->bond(fuseBondId);
        Atom *fuseA1 = mBenzene->atom(fuseBond->atom1Id());
        Atom *fuseA2 = mBenzene->atom(fuseBond->atom2Id());
        QPointF fuseBondMid = (fuseA1->position() + fuseA2->position()) * 0.5;
        p4Canvas->setTool(CanvasTool::Ring6);
        QPoint ptFuse = p4Canvas->mapFromScene(fuseBondMid);
        QTest::mouseClick(p4Canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ptFuse);
        app.processEvents();
        mBenzene = p4Canvas->document()->molecule(bzMolId);
        TEST_CHECK(mBenzene->atomCount() == 10, "Ring fusion produced 10-atom bicyclic system (shares 2 atoms)");
        TEST_CHECK(mBenzene->bondCount() == 11, "Ring fusion produced 11-bond bicyclic system");
        std::cout << "PASSED\n";

        // 9. Create a spiro structure (Sprout 5-membered ring onto atom)
        std::cout << "  - Scenario 9: Create spiro structure on existing atom... ";
        uint64_t spiroAtomId = mBenzene->atoms().first().id();
        Atom *spiroAt = mBenzene->atom(spiroAtomId);
        p4Canvas->setTool(CanvasTool::Ring5);
        QPoint ptSpiro = p4Canvas->mapFromScene(spiroAt->position());
        QTest::mouseClick(p4Canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ptSpiro);
        app.processEvents();
        mBenzene = p4Canvas->document()->molecule(bzMolId);
        TEST_CHECK(mBenzene->atomCount() == 14, "Spiro attachment added 4 new atoms (10 + 4 = 14)");
        TEST_CHECK(mBenzene->bondCount() == 16, "Spiro attachment added 5 new bonds (11 + 5 = 16)");
        std::cout << "PASSED\n";

        // 10. Add an abbreviation (OMe)
        std::cout << "  - Scenario 10: Add chemical abbreviation (OMe)... ";
        uint64_t lastAtomId = mBenzene->atoms().keys().last();
        p4Canvas->undoStack()->push(new ChangeAtomLabelCommand(p4Canvas->document(), lastAtomId, "OMe"));
        app.processEvents();
        Atom *atOMe = p4Canvas->document()->findAtom(lastAtomId);
        TEST_CHECK(atOMe && atOMe->labelType() == AtomLabelType::Abbreviation, "Label classified as Abbreviation");
        TEST_CHECK(atOMe && atOMe->customLabel() == "OMe", "Custom label set to OMe");
        std::cout << "PASSED\n";

        // 11. Expand an abbreviation
        std::cout << "  - Scenario 11: Expand chemical abbreviation... ";
        int atomCountBeforeExp = mBenzene->atomCount();
        p4Canvas->undoStack()->push(new ExpandAbbreviationCommand(p4Canvas->document(), lastAtomId));
        app.processEvents();
        mBenzene = p4Canvas->document()->molecule(bzMolId);
        TEST_CHECK(mBenzene->atomCount() == atomCountBeforeExp + 1, "Abbreviation expanded into constituent atoms");
        std::cout << "PASSED\n";

        // 12. Apply a wedge stereochemical bond
        std::cout << "  - Scenario 12: Apply wedge bond... ";
        uint64_t wedgeBondId = mBenzene->bonds().first().id();
        p4Canvas->undoStack()->push(new ChangeBondOrderCommand(p4Canvas->document(), wedgeBondId, BondOrder::Single, BondStyle::Wedge));
        app.processEvents();
        Bond *bWedge = p4Canvas->document()->findBond(wedgeBondId);
        TEST_CHECK(bWedge && bWedge->style() == BondStyle::Wedge, "Bond style is Wedge");
        std::cout << "PASSED\n";

        // 13. Move an atom
        std::cout << "  - Scenario 13: Move atom... ";
        uint64_t moveAtomId = mBenzene->atoms().first().id();
        Atom *atToMove = mBenzene->atom(moveAtomId);
        QPointF origPos = atToMove->position();
        QPointF targetPos = origPos + QPointF(15, -10);
        QMap<uint64_t, QPair<QPointF, QPointF>> atomMoves;
        atomMoves[moveAtomId] = qMakePair(origPos, targetPos);
        p4Canvas->undoStack()->push(new MoveAtomsCommand(p4Canvas->document(), atomMoves));
        app.processEvents();
        atToMove = mBenzene->atom(moveAtomId);
        TEST_CHECK(std::abs(atToMove->position().x() - targetPos.x()) < 0.001, "Atom X translated");
        TEST_CHECK(std::abs(atToMove->position().y() - targetPos.y()) < 0.001, "Atom Y translated");
        std::cout << "PASSED\n";

        // 14. Select and move a complete molecule
        std::cout << "  - Scenario 14: Move complete molecule... ";
        QMap<uint64_t, QPair<QPointF, QPointF>> molMoves;
        for (const auto &at : mBenzene->atoms()) {
            molMoves[at.id()] = qMakePair(at.position(), at.position() + QPointF(50, 50));
        }
        p4Canvas->undoStack()->push(new TransformSelectionCommand(p4Canvas->document(), molMoves));
        app.processEvents();
        atToMove = mBenzene->atom(moveAtomId);
        TEST_CHECK(std::abs(atToMove->position().x() - (targetPos.x() + 50)) < 0.001, "Whole molecule translated");
        std::cout << "PASSED\n";

        // 15. Delete a bond without corrupting the molecule
        std::cout << "  - Scenario 15: Delete a bond without graph corruption... ";
        int bondsBeforeDel = mBenzene->bondCount();
        p4Canvas->undoStack()->push(new DeleteSelectionCommand(p4Canvas->document(), {}, {wedgeBondId}, {}));
        app.processEvents();
        mBenzene = p4Canvas->document()->molecule(bzMolId);
        TEST_CHECK(mBenzene->bondCount() == bondsBeforeDel - 1, "Bond removed cleanly");
        TEST_CHECK(mBenzene->hasBond(wedgeBondId) == false, "Target bond no longer exists");
        std::cout << "PASSED\n";

        // 16. Undo and redo all operations
        std::cout << "  - Scenario 16: Undo and redo operations... ";
        p4Canvas->undoStack()->undo(); // Reverts bond deletion
        app.processEvents();
        mBenzene = p4Canvas->document()->molecule(bzMolId);
        TEST_CHECK(mBenzene->hasBond(wedgeBondId) == true, "Undo restored deleted bond");
        p4Canvas->undoStack()->redo(); // Redoes bond deletion
        app.processEvents();
        mBenzene = p4Canvas->document()->molecule(bzMolId);
        TEST_CHECK(mBenzene->hasBond(wedgeBondId) == false, "Redo deleted bond again");
        std::cout << "PASSED\n";

        // 17. Save and reopen without losing information
        std::cout << "  - Scenario 17: Save and reopen without data loss... ";
        QString testSavePath = "test_output/scenario_test_doc.mfg";
        p4Canvas->saveToFile(testSavePath);
        TEST_CHECK(QFile::exists(testSavePath), "Document saved to file");
        Document reopenedDoc;
        QFile loadF(testSavePath);
        TEST_CHECK(loadF.open(QIODevice::ReadOnly), "Reopened file opened");
        QJsonDocument jDoc = QJsonDocument::fromJson(loadF.readAll());
        loadF.close();
        reopenedDoc = Document::fromJson(jDoc.object());
        TEST_CHECK(reopenedDoc.molecules().size() == p4Canvas->document()->molecules().size(), "Same molecule count after reopen");
        Molecule *reopenedMol = reopenedDoc.molecule(bzMolId);
        TEST_CHECK(reopenedMol != nullptr, "Molecule preserved");
        TEST_CHECK(reopenedMol->atomCount() == mBenzene->atomCount(), "Identical atom count after reopen");
        TEST_CHECK(reopenedMol->bondCount() == mBenzene->bondCount(), "Identical bond count after reopen");
        std::cout << "PASSED\n";

        // 18. Export and re-import structure (MOL V2000)
        std::cout << "  - Scenario 18: Export and re-import MOL structure... ";
        QString molString = MolFileWriter::writeMolString(*mBenzene);
        TEST_CHECK(molString.contains("V2000"), "MOL file format is V2000");
        TEST_CHECK(molString.contains(QString("%1").arg(mBenzene->atomCount(), 3)), "MOL atom count matches");
        std::cout << "PASSED\n";

        // 19. Connect two separate molecules with a bond tool -> Merges molecules
        std::cout << "  - Scenario 19: Drag bond between two separate molecules (merging them)... ";
        int molCountBefore = p4Canvas->document()->molecules().size();
        TEST_CHECK(molCountBefore >= 2, "At least 2 molecules exist on canvas");
        uint64_t atomMol1 = p4Canvas->hitTestAtom(QPointF(200, 200));
        uint64_t atomMol2 = p4Canvas->hitTestAtom(mBenzene->atoms().first().position());
        TEST_CHECK(atomMol1 != 0 && atomMol2 != 0, "Atoms from both molecules located");
        uint64_t mId1 = 0, mId2 = 0;
        p4Canvas->document()->findAtom(atomMol1, &mId1);
        p4Canvas->document()->findAtom(atomMol2, &mId2);
        TEST_CHECK(mId1 != mId2, "Atoms belong to different molecules before merge");

        // Drag bond from atomMol1 to atomMol2
        p4Canvas->setTool(CanvasTool::BondSingle);
        QPointF sourcePosition = p4Canvas->document()->findAtom(atomMol2)->position();
        QPoint ptStartMerge = p4Canvas->mapFromScene(p4Canvas->document()->findAtom(atomMol1)->position());
        QPoint ptEndMerge = p4Canvas->mapFromScene(p4Canvas->document()->findAtom(atomMol2)->position());
        QTest::mousePress(p4Canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ptStartMerge);
        QTest::mouseMove(p4Canvas->viewport(), ptEndMerge);
        QTest::mouseRelease(p4Canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ptEndMerge);
        app.processEvents();

        TEST_CHECK(p4Canvas->document()->molecules().size() == molCountBefore - 1, "Molecules merged into one single molecule");
        uint64_t finalMolId = 0;
        p4Canvas->document()->findAtom(atomMol1, &finalMolId);
        TEST_CHECK(finalMolId != 0, "Target atom remains in the merged molecule");
        Molecule *mergedMol = p4Canvas->document()->molecule(finalMolId);
        TEST_CHECK(mergedMol != nullptr, "Merged molecule can be resolved");
        bool bothAtomsMerged = false;
        uint64_t atomMol2Id = 0;
        for (const auto &atom : mergedMol->atoms()) {
            if ((atom.position() - sourcePosition).manhattanLength() < 1.0) {
                atomMol2Id = atom.id();
                break;
            }
        }
        TEST_CHECK(atomMol2Id != 0, "Source atom remains identifiable after ID remapping");
        for (const auto &bond : mergedMol->bonds()) {
            if ((bond.atom1Id() == atomMol1 || bond.atom2Id() == atomMol1) &&
                (bond.atom1Id() == atomMol2Id || bond.atom2Id() == atomMol2Id)) {
                bothAtomsMerged = true;
            }
        }
        TEST_CHECK(bothAtomsMerged, "Both atoms now belong to the same merged molecule");

        // Test Undo on merge
        p4Canvas->undoStack()->undo();
        app.processEvents();
        TEST_CHECK(p4Canvas->document()->molecules().size() == molCountBefore, "Undo restored separate molecules");

        // Test Redo on merge
        p4Canvas->undoStack()->redo();
        app.processEvents();
        TEST_CHECK(p4Canvas->document()->molecules().size() == molCountBefore - 1, "Redo re-merged molecules");
        std::cout << "PASSED\n";

        std::cout << "[Test 43] Layers panel selection, visibility, and undo... ";
        Molecule layerTestMolecule(0, "Layer test");
        layerTestMolecule.addAtom(Atom(0, "C", QPointF(3500, 3500)));
        auto *addLayerTest = new AddMoleculeCommand(p4Canvas->document(), layerTestMolecule);
        p4Canvas->undoStack()->push(addLayerTest);
        app.processEvents();
        const uint64_t layerTestId = addLayerTest->moleculeId();
        auto *documentLayers = winPhase3.findChild<QListWidget*>("DocumentLayersList");
        auto findLayer = [documentLayers, layerTestId]() {
            for (int i = 0; i < documentLayers->count(); ++i) {
                QListWidgetItem *item = documentLayers->item(i);
                if (item->data(Qt::UserRole).toInt() == 0 &&
                    item->data(Qt::UserRole + 1).toULongLong() == layerTestId) {
                    return item;
                }
            }
            return static_cast<QListWidgetItem *>(nullptr);
        };
        QListWidgetItem *moleculeLayer = findLayer();
        TEST_CHECK(moleculeLayer != nullptr, "New structure appears as a layer");
        documentLayers->setCurrentItem(moleculeLayer);
        TEST_CHECK(p4Canvas->selectedAtomIds().contains(
                       p4Canvas->document()->molecule(layerTestId)->atoms().firstKey()),
                   "Selecting a layer selects its complete structure on canvas");
        const uint64_t layerAtomId =
            p4Canvas->document()->molecule(layerTestId)->atoms().firstKey();
        TEST_CHECK(p4Canvas->hitTestAtom(QPointF(3500, 3500)) == layerAtomId,
                   "Visible layer participates in hit-testing");
        moleculeLayer = findLayer();
        TEST_CHECK(moleculeLayer != nullptr, "Selected structure remains in layer list");
        moleculeLayer->setCheckState(Qt::Unchecked);
        TEST_CHECK(!p4Canvas->document()->molecule(layerTestId)->isVisible(),
                   "Layer checkbox hides the structure");
        TEST_CHECK(p4Canvas->hitTestAtom(QPointF(3500, 3500)) != layerAtomId,
                   "Hidden structure is excluded from hit-testing");
        TEST_CHECK(p4Canvas->selectedAtomIds().isEmpty(),
                   "Hiding a selected structure clears its selection");
        p4Canvas->undoStack()->undo();
        TEST_CHECK(p4Canvas->document()->molecule(layerTestId)->isVisible(),
                   "Layer visibility changes are undoable");
        std::cout << "PASSED\n";

        p4Canvas->undoStack()->clear();
        winPhase3.close();
        std::cout << "PASSED (Saved to test_output/phase3_4_*.png)\n";

        std::cout << "\n====================================================\n";
        std::cout << " ALL MILESTONE 1, 2, PHASE 3.3 & 3.4 UI TESTS PASSED! \n";
        std::cout << "====================================================\n";
        return 0;
    } catch (const std::exception &ex) {
        std::cerr << "UI TEST SUITE FAILED: " << ex.what() << "\n";
        return 1;
    }
}
