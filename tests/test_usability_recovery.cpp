#include <QApplication>
#include <QTest>
#include <QFileInfo>
#include <QMimeData>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QScrollBar>
#include <iostream>
#include <cassert>

#include "ui/MainWindow.h"
#include "canvas/ChemCanvas.h"
#include "chemistry/ChemistryEngine.h"
#include "commands/UndoCommands.h"
#include "ui/ThemeManager.h"

using namespace MolForge;

#define TEST_ASSERT(cond, msg) \
    do { \
        if (!(cond)) { \
            std::cerr << "FAIL: " << msg << " at line " << __LINE__ << std::endl; \
            return 1; \
        } \
    } while (0)

int main(int argc, char *argv[]) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);

    std::cout << "====================================================\n";
    std::cout << " MolForge Editor Usability & Workspace Recovery Tests\n";
    std::cout << "====================================================\n\n";

    auto *win = new MainWindow();
    win->resize(1400, 900);
    win->show();
    app.processEvents();

    ChemCanvas *canvas = win->currentCanvas();
    TEST_ASSERT(canvas != nullptr, "Current ChemCanvas must be non-null");

    // -------------------------------------------------------------
    // PRIORITY A: Off-Page Structure Recovery & Boundary Hit-Testing
    // -------------------------------------------------------------
    std::cout << "[Test 1] Off-Page Structure Hit-Testing & Selection... ";
    canvas->newDocument();
    canvas->setTool(CanvasTool::SelectMarquee);
    
    // Create a benzene ring placed deliberately off-page in negative margin territory
    Molecule offpageMol = ChemistryEngine::instance().fromSMILES("c1ccccc1");
    offpageMol.translate(QPointF(-200.0, -150.0) - offpageMol.boundingRect().center());
    canvas->document()->addMolecule(offpageMol);
    canvas->rebuildScene();
    app.processEvents();

    // Verify hit-test hits the off-page atom and bond
    const Molecule &addedMol = canvas->document()->molecules().first();
    QPointF atomPos = addedMol.atoms().first().position();
    uint64_t hitAtomId = canvas->hitTestAtom(atomPos, 15.0);
    TEST_ASSERT(hitAtomId != 0, "Off-page atom must be hit-testable");

    const Bond &firstBond = addedMol.bonds().first();
    const Atom *ba1 = canvas->document()->findAtom(firstBond.atom1Id());
    const Atom *ba2 = canvas->document()->findAtom(firstBond.atom2Id());
    QPointF bondMid = (ba1->position() + ba2->position()) / 2.0;
    uint64_t hitBondId = canvas->hitTestBond(bondMid, 15.0);
    TEST_ASSERT(hitBondId != 0, "Off-page bond must be hit-testable");

    // Select the off-page molecule
    canvas->selectMoleculeAt(hitAtomId);
    QRectF selBounds = canvas->selectionBoundingRect();
    TEST_ASSERT(!selBounds.isEmpty(), "Off-page selection bounding box must be valid");
    TEST_ASSERT(selBounds.center().x() < 0.0 && selBounds.center().y() < 0.0, "Selection bounds must accurately enclose off-page structure");

    // Center viewport on off-page structure
    canvas->centerOn(-200.0, -150.0);
    app.processEvents();

    // Test Interior Click Recovery: Clicking inside selection bounding box (not on pivot) must not deselect!
    QPointF interiorScenePos = selBounds.center() + QPointF(25.0, 20.0);
    QPoint interiorPt = canvas->mapFromScene(interiorScenePos);
    QTest::mousePress(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, interiorPt);
    app.processEvents();
    TEST_ASSERT(!canvas->selectedAtomIds().isEmpty(), "Interior click on off-page selection must preserve selection for dragging");

    // Simulate drag back onto the document page (to (400, 300))
    QPoint targetPt = canvas->mapFromScene(QPointF(400.0, 300.0));
    QTest::mouseMove(canvas->viewport(), targetPt);
    app.processEvents();
    QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, targetPt);
    app.processEvents();

    QRectF draggedBounds = canvas->selectionBoundingRect();
    TEST_ASSERT(draggedBounds.center().x() > 100.0 && draggedBounds.center().y() > 100.0, "Structure must have been dragged back onto the document page");

    // Test Undo returns to off-page and Redo returns to on-page
    canvas->undoStack()->undo();
    TEST_ASSERT(canvas->selectionBoundingRect().center().x() < 0.0, "Undo must restore off-page location");
    canvas->undoStack()->redo();
    TEST_ASSERT(canvas->selectionBoundingRect().center().x() > 100.0, "Redo must restore on-page location");
    std::cout << "PASSED\n";

    // -------------------------------------------------------------
    // PRIORITY B: Zoom & Viewport Controls
    // -------------------------------------------------------------
    std::cout << "[Test 2] Zoom Controls, Increments, Clamping & Fit Modes... ";
    canvas->setZoomLevel(1.0);
    TEST_ASSERT(std::abs(canvas->zoomLevel() - 1.0) < 1e-3, "Base zoom level must be 1.0");

    // Zoom In
    canvas->zoomIn();
    TEST_ASSERT(canvas->zoomLevel() > 1.20 && canvas->zoomLevel() < 1.30, "ZoomIn must scale by 1.25x");

    // Zoom Out
    canvas->zoomOut();
    TEST_ASSERT(std::abs(canvas->zoomLevel() - 1.0) < 1e-2, "ZoomOut must restore 1.0x");

    // Fit Page vs Fit Drawing
    canvas->zoomFitPage();
    double pageFitZoom = canvas->zoomLevel();
    TEST_ASSERT(pageFitZoom > 0.1 && pageFitZoom < 10.0, "Fit page zoom must be within valid bounds");

    canvas->zoomFitDrawing();
    double drawingFitZoom = canvas->zoomLevel();
    TEST_ASSERT(drawingFitZoom > 0.1 && drawingFitZoom < 10.0, "Fit drawing zoom must be within valid bounds");

    // Clamping limits
    canvas->setZoomLevel(0.01);
    TEST_ASSERT(canvas->zoomLevel() >= 0.1, "Zoom level must clamp lower bound to 0.10");
    canvas->setZoomLevel(50.0);
    TEST_ASSERT(canvas->zoomLevel() <= 16.0, "Zoom level must clamp upper bound to 16.0");

    // Wheel zoom
    canvas->setZoomLevel(1.0);
    QWheelEvent wheelEv(QPointF(200, 200), QPointF(200, 200), QPoint(0, 0), QPoint(0, 120), Qt::NoButton, Qt::ControlModifier, Qt::NoScrollPhase, false);
    QApplication::sendEvent(canvas->viewport(), &wheelEv);
    TEST_ASSERT(canvas->zoomLevel() > 1.05, "Ctrl+Wheel forward must zoom in smoothly");

    canvas->setZoomLevel(1.0);
    std::cout << "PASSED\n";

    // -------------------------------------------------------------
    // PRIORITY C: Database Drag-and-Drop Placement
    // -------------------------------------------------------------
    std::cout << "[Test 3] Structure Drag-and-Drop Drop Coordinate Precision & Centroid Placement... ";
    canvas->newDocument();

    // Prepare MIME data with caffeine SMILES
    QString testSmiles = "CN1C=NC2=C1C(=O)N(C(=O)N2C)C"; // Caffeine
    QMimeData mimeData;
    QJsonObject jsonObj;
    jsonObj["name"] = "Caffeine";
    jsonObj["smiles"] = testSmiles;
    mimeData.setData("application/x-molforge-structure", QJsonDocument(jsonObj).toJson(QJsonDocument::Compact));

    // Drop at viewport position (300, 250)
    QPoint dropViewPos(300, 250);
    QPointF expectedScenePos = canvas->mapToScene(dropViewPos);

    bool dropped = canvas->handleDrop(dropViewPos, &mimeData);
    app.processEvents();

    TEST_ASSERT(dropped, "handleDrop must return true for valid structure drop");
    TEST_ASSERT(!canvas->document()->molecules().isEmpty(), "DropEvent must insert molecule into document");
    const Molecule &droppedMol = canvas->document()->molecules().first();
    QPointF actualCenter = droppedMol.boundingRect().center();
    double dist = std::hypot(actualCenter.x() - expectedScenePos.x(), actualCenter.y() - expectedScenePos.y());
    TEST_ASSERT(dist < 2.0, "Dropped molecule centroid must align with mouse drop position");

    // Newly dropped structure must be selected
    TEST_ASSERT(!canvas->selectedAtomIds().isEmpty(), "Newly dropped structure must be automatically selected");

    // Drop must be fully undoable
    canvas->undoStack()->undo();
    TEST_ASSERT(canvas->document()->molecules().isEmpty(), "Undo must remove dropped structure");
    canvas->undoStack()->redo();
    TEST_ASSERT(!canvas->document()->molecules().isEmpty(), "Redo must restore dropped structure");
    std::cout << "PASSED\n";

    // -------------------------------------------------------------
    // PRIORITY D: Theme & Visual Appearance
    // -------------------------------------------------------------
    std::cout << "[Test 4] Theme Consistency & Colors... ";
    ThemeManager::instance().applyTheme(ThemeMode::Light);
    TEST_ASSERT(ThemeManager::instance().currentTheme() == ThemeMode::Light, "Theme must be Light");
    TEST_ASSERT(ThemeManager::instance().color(ColorToken::SurfaceBase) == QColor(0xff, 0xff, 0xff), "Light surface base must be crisp white");
    TEST_ASSERT(ThemeManager::instance().color(ColorToken::CanvasPage) == QColor(Qt::white),
                "Drawing page must remain white in light mode");
    TEST_ASSERT(ThemeManager::instance().color(ColorToken::CanvasWorkspace) == QColor(0xe4, 0xe7, 0xeb),
                "Light workspace must use a soft neutral gray");

    ThemeManager::instance().applyTheme(ThemeMode::Dark);
    TEST_ASSERT(ThemeManager::instance().currentTheme() == ThemeMode::Dark, "Theme must be Dark");
    TEST_ASSERT(ThemeManager::instance().color(ColorToken::SurfaceBase) == QColor(0x18, 0x18, 0x1b), "Dark surface base must be slate");
    TEST_ASSERT(ThemeManager::instance().color(ColorToken::CanvasPage) == QColor(Qt::white),
                "Drawing page must remain white in dark UI mode");
    TEST_ASSERT(ThemeManager::instance().color(ColorToken::CanvasWorkspace) == QColor(0x11, 0x13, 0x18),
                "Dark workspace must use a neutral dark surface");

    ThemeManager::instance().applyTheme(ThemeMode::Light);
    std::cout << "PASSED\n";

    // -------------------------------------------------------------
    // SCREENSHOTS CAPTURE
    // -------------------------------------------------------------
    std::cout << "[Test 5] Capturing Usability Recovery Proof Screenshots... ";
    QDir().mkpath("test_output");
    
    // 1. Off-page recovery screenshot
    canvas->newDocument();
    Molecule offpageDemo = ChemistryEngine::instance().fromSMILES("c1ccccc1");
    offpageDemo.translate(QPointF(50.0, 50.0) - offpageDemo.boundingRect().center());
    canvas->document()->addMolecule(offpageDemo);
    canvas->selectMoleculeAt(offpageDemo.atoms().first().id());
    canvas->rebuildScene();
    app.processEvents();
    win->grab().save("test_output/usability_offpage_recovery.png");

    // 2. Zoom controls & Fit Page screenshot
    canvas->zoomFitPage();
    app.processEvents();
    win->grab().save("test_output/usability_zoom_controls.png");

    // 3. Database drop screenshot
    QPoint dropViewPos2(450, 350);
    QPointF expectedScenePos2 = canvas->mapToScene(dropViewPos2);
    QMimeData mimeData2;
    mimeData2.setText("CC(=O)Oc1ccccc1C(=O)O"); // Aspirin
    canvas->handleDrop(dropViewPos2, &mimeData2);
    app.processEvents();
    win->grab().save("test_output/usability_database_drop.png");

    // 4. Light & Dark Themes
    win->onToggleTheme(false);
    app.processEvents();
    win->grab().save("test_output/usability_desktop_theme_light.png");

    win->onToggleTheme(true);
    app.processEvents();
    win->grab().save("test_output/usability_desktop_theme_dark.png");

    win->onToggleTheme(false);
    app.processEvents();
    win->grab().save("test_output/usability_full_window_workspace.png");

    TEST_ASSERT(QFileInfo::exists("test_output/usability_offpage_recovery.png"), "usability_offpage_recovery.png must exist");
    TEST_ASSERT(QFileInfo::exists("test_output/usability_zoom_controls.png"), "usability_zoom_controls.png must exist");
    TEST_ASSERT(QFileInfo::exists("test_output/usability_database_drop.png"), "usability_database_drop.png must exist");
    TEST_ASSERT(QFileInfo::exists("test_output/usability_desktop_theme_light.png"), "usability_desktop_theme_light.png must exist");
    TEST_ASSERT(QFileInfo::exists("test_output/usability_desktop_theme_dark.png"), "usability_desktop_theme_dark.png must exist");
    TEST_ASSERT(QFileInfo::exists("test_output/usability_full_window_workspace.png"), "usability_full_window_workspace.png must exist");
    std::cout << "PASSED (6 screenshots saved)\n";

    std::cout << "\n====================================================\n";
    std::cout << " ALL EDITOR USABILITY & WORKSPACE RECOVERY TESTS PASSED!\n";
    std::cout << "====================================================\n";
    return 0;
}
