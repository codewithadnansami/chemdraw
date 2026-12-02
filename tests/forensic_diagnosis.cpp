#include <QApplication>
#include <QTest>
#include <QFileInfo>
#include <QFile>
#include <QDir>
#include <QPixmap>
#include <QImage>
#include <QPainter>
#include <QMimeData>
#include <QJsonObject>
#include <QJsonDocument>
#include <iostream>
#include <iomanip>

#include "ui/MainWindow.h"
#include "canvas/ChemCanvas.h"
#include "ui/ChemDrawIcons.h"
#include "ui/ToolRegistry.h"
#include "ui/ToolPalettePopup.h"
#include "chemistry/ChemistryEngine.h"
#include "commands/UndoCommands.h"
#include "model/Document.h"
#include "model/Molecule.h"
#include "model/Atom.h"
#include "model/Bond.h"

using namespace MolForge;

static int totalAtoms(const Document *doc) {
    int count = 0;
    for (const auto &m : doc->molecules()) count += m.atomCount();
    return count;
}

static int totalBonds(const Document *doc) {
    int count = 0;
    for (const auto &m : doc->molecules()) count += m.bonds().size();
    return count;
}

static void saveWindowScreenshot(QWidget *win, const QString &path) {
    QPixmap pix = win->grab();
    pix.save(path);
}

int main(int argc, char *argv[]) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);

    QString outDir = "/Users/adnan/.gemini/antigravity/brain/d59e08b0-a7ca-4eb3-bca7-ddad2507c09c/forensic_screenshots";
    QDir().mkpath(outDir);

    std::cout << "====================================================================\n";
    std::cout << " MOLFORGE: FORENSIC DIAGNOSIS OF INTERACTION PIPELINE               \n";
    std::cout << "====================================================================\n\n";

    auto *win = new MainWindow();
    win->resize(1600, 1000);
    win->show();
    app.processEvents();

    // 0. Startup state
    saveWindowScreenshot(win, outDir + "/00_startup_default.png");
    ChemCanvas *canvas = win->currentCanvas();
    if (!canvas) {
        std::cerr << "CRITICAL: No active canvas found on MainWindow!\n";
        return 1;
    }

    std::cout << "Startup Active Canvas Tool: " << static_cast<int>(canvas->currentTool())
              << " (" << ToolRegistry::getToolName(canvas->currentTool()).toStdString() << ")\n";

    auto toolBtns = win->mainToolButtons();
    std::cout << "Registered palette tool buttons count: " << toolBtns.size() << "\n\n";

    // Diagnostic 1: Palette button mouse click event routing
    std::cout << "[Diagnostic 1] Testing physical mouse clicks on palette buttons...\n";
    for (auto it = toolBtns.begin(); it != toolBtns.end(); ++it) {
        CanvasTool expectedTool = it.key();
        ChemDrawToolButton *btn = it.value();
        if (!btn) continue;

        // Reset canvas to something else first
        canvas->setTool(CanvasTool::Eraser);
        app.processEvents();

        // Perform actual QTest mouse click on the widget
        QTest::mouseClick(btn, Qt::LeftButton);
        app.processEvents();

        CanvasTool actualTool = canvas->currentTool();
        bool match = (actualTool == expectedTool);
        std::cout << "  Tool " << static_cast<int>(expectedTool)
                  << " (" << ToolRegistry::getToolName(expectedTool).toStdString() << "): "
                  << (match ? "PASS" : "FAIL (actual=" + std::to_string(static_cast<int>(actualTool)) + ")")
                  << " [btn->isChecked=" << btn->isChecked() << "]\n";
    }

    // Diagnostic 2: Canvas Drawing Operations
    std::cout << "\n[Diagnostic 2] Testing Canvas Drawing Operations...\n";

    // Clear canvas
    canvas->newDocument();
    app.processEvents();
    saveWindowScreenshot(win, outDir + "/01_empty_canvas.png");

    // Op 1: Ring Creation (Benzene)
    std::cout << "--- Op 1: Ring creation (Benzene) ---\n";
    ChemDrawToolButton *benzeneBtn = toolBtns.value(CanvasTool::RingBenzene, nullptr);
    if (benzeneBtn) {
        QTest::mouseClick(benzeneBtn, Qt::LeftButton);
        app.processEvents();
        std::cout << "  Clicked Benzene button. Canvas tool is: " << static_cast<int>(canvas->currentTool()) << "\n";
    }
    int molCountBefore = canvas->document()->molecules().size();
    QPoint ringPt = canvas->mapFromScene(QPointF(400, 300));
    QTest::mousePress(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ringPt);
    app.processEvents();
    QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ringPt);
    app.processEvents();
    saveWindowScreenshot(win, outDir + "/02_op1_ring_creation.png");
    int molCountAfter = canvas->document()->molecules().size();
    std::cout << "  Molecules before: " << molCountBefore << ", after: " << molCountAfter << "\n";
    if (molCountAfter > molCountBefore) {
        std::cout << "  Benzene atoms: " << canvas->document()->molecules().last().atomCount()
                  << ", bonds: " << canvas->document()->molecules().last().bondCount() << " -> PASS\n";
    } else {
        std::cout << "  -> FAIL: Benzene not created!\n";
    }

    // Op 2: Bond Creation (Single bond drag in empty space)
    std::cout << "\n--- Op 2: Bond creation (Drag in empty space) ---\n";
    ChemDrawToolButton *bondBtn = toolBtns.value(CanvasTool::BondSingle, nullptr);
    if (bondBtn) {
        QTest::mouseClick(bondBtn, Qt::LeftButton);
        app.processEvents();
        std::cout << "  Clicked Single Bond button. Canvas tool is: " << static_cast<int>(canvas->currentTool()) << "\n";
    }
    molCountBefore = canvas->document()->molecules().size();
    QPoint dragStart = canvas->mapFromScene(QPointF(600, 300));
    QPoint dragEnd = canvas->mapFromScene(QPointF(650, 300));
    QTest::mousePress(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, dragStart);
    app.processEvents();
    QTest::mouseMove(canvas->viewport(), dragEnd);
    app.processEvents();
    QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, dragEnd);
    app.processEvents();
    saveWindowScreenshot(win, outDir + "/03_op2_bond_drag.png");
    molCountAfter = canvas->document()->molecules().size();
    std::cout << "  Molecules before: " << molCountBefore << ", after: " << molCountAfter << "\n";
    if (molCountAfter > molCountBefore) {
        std::cout << "  Created bond atoms: " << canvas->document()->molecules().last().atomCount()
                  << ", bonds: " << canvas->document()->molecules().last().bondCount() << " -> PASS\n";
    } else {
        std::cout << "  -> FAIL: Bond not created!\n";
    }

    // Op 3: Atom Creation (Click on empty space with bond tool vs text tool)
    std::cout << "\n--- Op 3: Atom creation (Single click in empty space) ---\n";
    molCountBefore = canvas->document()->molecules().size();
    int atomCountBefore = totalAtoms(canvas->document());
    QPoint clickEmpty = canvas->mapFromScene(QPointF(200, 200));
    QTest::mousePress(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, clickEmpty);
    app.processEvents();
    QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, clickEmpty);
    app.processEvents();
    saveWindowScreenshot(win, outDir + "/04_op3_atom_creation.png");
    int atomCountAfter = totalAtoms(canvas->document());
    std::cout << "  Atoms before: " << atomCountBefore << ", after: " << atomCountAfter << "\n";
    if (atomCountAfter > atomCountBefore) {
        std::cout << "  -> PASS: Atom created on click\n";
    } else {
        std::cout << "  -> FAIL: Atom NOT created on single click!\n";
    }

    // Op 4: Bond Sprout (Click on an existing atom with single bond tool)
    std::cout << "\n--- Op 4: Bond sprout (Click on existing atom with bond tool) ---\n";
    if (!canvas->document()->molecules().isEmpty()) {
        const Atom &existingAt = canvas->document()->molecules().first().atoms().first();
        QPoint atPos = canvas->mapFromScene(existingAt.position());
        int bondsBefore = totalBonds(canvas->document());
        QTest::mousePress(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, atPos);
        app.processEvents();
        QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, atPos);
        app.processEvents();
        saveWindowScreenshot(win, outDir + "/05_op4_sprout_attempt.png");
        int bondsAfter = totalBonds(canvas->document());
        std::cout << "  Bonds before: " << bondsBefore << ", after: " << bondsAfter << "\n";
        if (bondsAfter > bondsBefore) {
            std::cout << "  -> PASS: Bond sprouted from clicked atom\n";
        } else {
            std::cout << "  -> FAIL: Clicking an existing atom DOES NOT sprout a bond!\n";
        }
    }

    // Op 5: Selection & Movement
    std::cout << "\n--- Op 5: Selection & Movement ---\n";
    ChemDrawToolButton *marqueeBtn = toolBtns.value(CanvasTool::SelectMarquee, nullptr);
    if (marqueeBtn) {
        QTest::mouseClick(marqueeBtn, Qt::LeftButton);
        app.processEvents();
    }
    // Marquee drag over all structures
    QPoint mTL = canvas->mapFromScene(QPointF(50, 50));
    QPoint mBR = canvas->mapFromScene(QPointF(800, 600));
    QTest::mousePress(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, mTL);
    app.processEvents();
    QTest::mouseMove(canvas->viewport(), mBR);
    app.processEvents();
    QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, mBR);
    app.processEvents();
    saveWindowScreenshot(win, outDir + "/06_op5_selection.png");
    std::cout << "  Selected atoms: " << canvas->selectedAtomIds().size()
              << ", bonds: " << canvas->selectedBondIds().size() << "\n";
    if (!canvas->selectedAtomIds().isEmpty()) {
        std::cout << "  Selection -> PASS\n";
        // Now test moving selection
        QRectF boundsBefore = canvas->selectionBoundingRect();
        QPoint moveStart = canvas->mapFromScene(boundsBefore.center() + QPointF(20, 20));
        QPoint moveEnd = canvas->mapFromScene(boundsBefore.center() + QPointF(120, 120));
        QTest::mousePress(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, moveStart);
        app.processEvents();
        QTest::mouseMove(canvas->viewport(), moveEnd);
        app.processEvents();
        QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, moveEnd);
        app.processEvents();
        saveWindowScreenshot(win, outDir + "/07_op5_moved.png");
        QRectF boundsAfter = canvas->selectionBoundingRect();
        double moveDist = std::hypot(boundsAfter.center().x() - boundsBefore.center().x(),
                                     boundsAfter.center().y() - boundsBefore.center().y());
        std::cout << "  Movement distance: " << moveDist << " -> " << (moveDist > 50.0 ? "PASS" : "FAIL") << "\n";
    } else {
        std::cout << "  Selection -> FAIL\n";
    }

    // Op 6: Delete
    std::cout << "\n--- Op 6: Delete Selection ---\n";
    int atomsBeforeDel = totalAtoms(canvas->document());
    QTest::keyClick(canvas, Qt::Key_Backspace);
    app.processEvents();
    saveWindowScreenshot(win, outDir + "/08_op6_deleted.png");
    int atomsAfterDel = totalAtoms(canvas->document());
    std::cout << "  Atoms before: " << atomsBeforeDel << ", after Backspace: " << atomsAfterDel << "\n";
    if (atomsAfterDel < atomsBeforeDel) {
        std::cout << "  Delete -> PASS\n";
    } else {
        std::cout << "  Delete -> FAIL: Backspace did not delete selection!\n";
    }

    // Op 7: Undo / Redo
    std::cout << "\n--- Op 7: Undo / Redo ---\n";
    canvas->undoStack()->undo();
    app.processEvents();
    saveWindowScreenshot(win, outDir + "/09_op7_undo.png");
    int atomsAfterUndo = totalAtoms(canvas->document());
    std::cout << "  Atoms after Undo: " << atomsAfterUndo << "\n";
    canvas->undoStack()->redo();
    app.processEvents();
    saveWindowScreenshot(win, outDir + "/10_op7_redo.png");
    int atomsAfterRedo = totalAtoms(canvas->document());
    std::cout << "  Atoms after Redo: " << atomsAfterRedo << "\n";
    if (atomsAfterUndo == atomsBeforeDel && atomsAfterRedo == atomsAfterDel) {
        std::cout << "  Undo/Redo -> PASS\n";
    } else {
        std::cout << "  Undo/Redo -> FAIL\n";
    }

    // Op 8: Zoom
    std::cout << "\n--- Op 8: Zoom ---\n";
    double zOrig = canvas->zoomLevel();
    canvas->zoomIn();
    app.processEvents();
    saveWindowScreenshot(win, outDir + "/11_op8_zoom_in.png");
    double zIn = canvas->zoomLevel();
    canvas->zoomOut();
    app.processEvents();
    saveWindowScreenshot(win, outDir + "/12_op8_zoom_out.png");
    double zOut = canvas->zoomLevel();
    std::cout << "  Zoom orig: " << zOrig << ", in: " << zIn << ", out: " << zOut << "\n";
    if (zIn > zOrig && std::abs(zOut - zOrig) < 1e-2) {
        std::cout << "  Zoom -> PASS\n";
    } else {
        std::cout << "  Zoom -> FAIL\n";
    }

    // Op 9: Database Insertion
    std::cout << "\n--- Op 9: Database Drag & Drop Insertion ---\n";
    canvas->newDocument();
    app.processEvents();
    QMimeData dbMime;
    dbMime.setText("CC(=O)Oc1ccccc1C(=O)O");
    bool dropRes = canvas->handleDrop(QPoint(300, 300), &dbMime);
    app.processEvents();
    saveWindowScreenshot(win, outDir + "/13_op9_database_drop.png");
    std::cout << "  handleDrop returned: " << dropRes << ", molecules: " << canvas->document()->molecules().size() << "\n";
    if (dropRes && !canvas->document()->molecules().isEmpty()) {
        std::cout << "  Database drop -> PASS\n";
    } else {
        std::cout << "  Database drop -> FAIL\n";
    }

    // Op 10: Save / Reopen
    std::cout << "\n--- Op 10: Save & Reopen ---\n";
    QString testSave = "test_output/forensic_save_test.json";
    QFile f(testSave);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(canvas->document()->toJson()).toJson());
        f.close();
        canvas->newDocument();
        app.processEvents();
        if (f.open(QIODevice::ReadOnly)) {
            *canvas->document() = Document::fromJson(QJsonDocument::fromJson(f.readAll()).object());
            f.close();
            canvas->rebuildScene();
            app.processEvents();
            saveWindowScreenshot(win, outDir + "/14_op10_reopened.png");
            std::cout << "  Reopened molecules: " << canvas->document()->molecules().size() << "\n";
            if (!canvas->document()->molecules().isEmpty()) {
                std::cout << "  Save/Reopen -> PASS\n";
            } else {
                std::cout << "  Save/Reopen -> FAIL\n";
            }
        }
    }

    std::cout << "\n====================================================================\n";
    std::cout << " FORENSIC DIAGNOSIS COMPLETE\n";
    std::cout << "====================================================================\n";
    return 0;
}
