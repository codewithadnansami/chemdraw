#include <QApplication>
#include <QTest>
#include <QFileInfo>
#include <QFile>
#include <QDir>
#include <QPixmap>
#include <QImage>
#include <QPainter>
#include <iostream>
#include <iomanip>

#include "TestAssert.h"
#include "ui/MainWindow.h"
#include "canvas/ChemCanvas.h"
#include "commands/UndoCommands.h"
#include "model/Document.h"
#include "model/Molecule.h"
#include "model/Atom.h"
#include "model/Bond.h"

using namespace MolForge;

int main(int argc, char *argv[]) {
    // Automated Qt GUI test in headless offscreen mode
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QApplication::setApplicationName("MolForge");
    QApplication::setApplicationDisplayName("MolForge — Chemical Drawing Studio");
    QDir().mkpath("test_output");
    QString screenshotDir = "/Users/adnan/.gemini/antigravity/brain/d59e08b0-a7ca-4eb3-bca7-ddad2507c09c/screenshots";
    QDir().mkpath(screenshotDir);

    std::cout << "====================================================================\n";
    std::cout << " MOLFORGE MILESTONE 3.5.1: AUTOMATED GUI ACCEPTANCE WORKFLOW        \n";
    std::cout << " (Note: Automated Qt viewport test, not manual human interaction)   \n";
    std::cout << "====================================================================\n\n";

    auto *win = new MainWindow();
    win->resize(1600, 1000);
    win->show();
    app.processEvents();

    ChemCanvas *canvas = win->currentCanvas();
    TEST_CHECK(canvas != nullptr, "Active canvas initialized");
    canvas->newDocument();
    app.processEvents();

    // -------------------------------------------------------------------------
    // STEP 1: Setup Two Structures with Overlapping Local Atom IDs
    // -------------------------------------------------------------------------
    std::cout << "[Step 1] Placing two molecules with overlapping local IDs on canvas...\n";
    Molecule mol1(1, "Benzene");
    for (int i = 0; i < 6; ++i) {
        double ang = i * M_PI / 3.0;
        mol1.addAtom(Atom(i + 1, "C", QPointF(350 + std::cos(ang) * 40, 400 + std::sin(ang) * 40)));
    }
    for (int i = 0; i < 6; ++i) {
        mol1.addBond(Bond(i + 1, i + 1, (i + 1) % 6 + 1, (i % 2 == 0) ? BondOrder::Double : BondOrder::Single));
    }

    Molecule mol2(2, "Cyclopentane");
    // Overlapping atom IDs 1..5
    for (int i = 0; i < 5; ++i) {
        double ang = -M_PI / 2.0 + i * 2.0 * M_PI / 5.0;
        mol2.addAtom(Atom(i + 1, "C", QPointF(650 + std::cos(ang) * 40, 400 + std::sin(ang) * 40)));
    }
    for (int i = 0; i < 5; ++i) {
        mol2.addBond(Bond(i + 1, i + 1, (i + 1) % 5 + 1, BondOrder::Single));
    }

    canvas->document()->molecules().insert(1, mol1);
    canvas->document()->molecules().insert(2, mol2);
    canvas->rebuildScene();
    app.processEvents();

    TEST_CHECK(canvas->document()->molecules().size() == 2, "Two distinct molecules on canvas");

    // Identify rightmost atom of Mol 1 and leftmost atom of Mol 2
    uint64_t m1AtomId = 0;
    double maxM1X = -1e9;
    for (const auto &at : mol1.atoms()) {
        if (at.position().x() > maxM1X) {
            maxM1X = at.position().x();
            m1AtomId = at.id();
        }
    }

    uint64_t m2AtomId = 0;
    double minM2X = 1e9;
    for (const auto &at : mol2.atoms()) {
        if (at.position().x() < minM2X) {
            minM2X = at.position().x();
            m2AtomId = at.id();
        }
    }

    TEST_CHECK(m1AtomId != 0 && m2AtomId != 0, "Anchor atoms identified");

    // -------------------------------------------------------------------------
    // STEP 2: Forward Drag Merge (Mol 1 -> Mol 2) via Viewport Mouse Events
    // -------------------------------------------------------------------------
    std::cout << "[Step 2] Executing Forward Drag Merge (Mol 1 -> Mol 2)...\n";
    win->selectMainTool(CanvasTool::BondSingle);
    app.processEvents();

    QPoint pt1 = canvas->mapFromScene(mol1.atom(m1AtomId)->position());
    QPoint pt2 = canvas->mapFromScene(mol2.atom(m2AtomId)->position());

    QTest::mousePress(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, pt1);
    QTest::mouseMove(canvas->viewport(), pt2);
    QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, pt2);
    app.processEvents();

    TEST_CHECK(canvas->document()->molecules().size() == 1, "Forward drag successfully merged molecules into 1");
    Molecule *fwdMerged = canvas->document()->molecule(1);
    TEST_CHECK(fwdMerged != nullptr, "Merged molecule 1 exists");
    TEST_CHECK(fwdMerged->atomCount() == 11, "Merged molecule contains all 11 atoms (6 + 5)");
    TEST_CHECK(fwdMerged->bondCount() == 12, "Merged molecule contains all 12 bonds (6 + 5 + 1 connecting)");

    win->grab().save(screenshotDir + "/m3_5_1_gui_step1_forward_merge.png");

    // -------------------------------------------------------------------------
    // STEP 3: Undo Merge
    // -------------------------------------------------------------------------
    std::cout << "[Step 3] Undoing Forward Merge...\n";
    canvas->undoStack()->undo();
    canvas->rebuildScene();
    app.processEvents();

    TEST_CHECK(canvas->document()->molecules().size() == 2, "Undo restored both distinct molecules");
    TEST_CHECK(canvas->document()->molecule(1)->atomCount() == 6, "Mol 1 restored with 6 atoms");
    TEST_CHECK(canvas->document()->molecule(2)->atomCount() == 5, "Mol 2 restored with 5 atoms");

    win->grab().save(screenshotDir + "/m3_5_1_gui_step2_undo_restored.png");

    // -------------------------------------------------------------------------
    // STEP 4: Reverse Drag Merge (Mol 2 -> Mol 1) with Wedge Bond Tool
    // -------------------------------------------------------------------------
    std::cout << "[Step 4] Executing Reverse Drag Merge (Mol 2 -> Mol 1) with Wedge tool...\n";
    win->selectMainTool(CanvasTool::BondWedge);
    app.processEvents();

    // Drag in reverse: from Mol 2 (pt2) to Mol 1 (pt1)
    QTest::mousePress(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, pt2);
    QTest::mouseMove(canvas->viewport(), pt1);
    QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, pt1);
    app.processEvents();

    TEST_CHECK(canvas->document()->molecules().size() == 1, "Reverse drag merged molecules into 1");
    Molecule *revMerged = canvas->document()->molecule(2); // Since drag started on Mol 2, Mol 2 is target
    if (!revMerged) revMerged = canvas->document()->molecule(1);
    TEST_CHECK(revMerged != nullptr, "Merged molecule exists after reverse drag");
    TEST_CHECK(revMerged->atomCount() == 11, "Reverse merged molecule contains all 11 atoms");
    TEST_CHECK(revMerged->bondCount() == 12, "Reverse merged molecule contains all 12 bonds");

    win->grab().save(screenshotDir + "/m3_5_1_gui_step3_reverse_merge.png");

    // -------------------------------------------------------------------------
    // STEP 5: Undo and Redo Verification
    // -------------------------------------------------------------------------
    std::cout << "[Step 5] Verifying Undo/Redo cycles...\n";
    canvas->undoStack()->undo();
    app.processEvents();
    TEST_CHECK(canvas->document()->molecules().size() == 2, "Undo restored 2 molecules");

    canvas->undoStack()->redo();
    app.processEvents();
    TEST_CHECK(canvas->document()->molecules().size() == 1, "Redo re-merged into 1 molecule");

    win->grab().save(screenshotDir + "/m3_5_1_gui_step4_redo_merge.png");

    // -------------------------------------------------------------------------
    // STEP 6: Save, Clear, and Reopen Document
    // -------------------------------------------------------------------------
    std::cout << "[Step 6] Saving, clearing and reopening document...\n";
    QString savePath = "test_output/m3_5_1_merged_persisted.json";
    QFile f(savePath);
    TEST_CHECK(f.open(QIODevice::WriteOnly), "File opened for write");
    f.write(QJsonDocument(canvas->document()->toJson()).toJson());
    f.close();

    canvas->newDocument();
    app.processEvents();
    TEST_CHECK(canvas->document()->isEmpty(), "Canvas cleared to empty");

    TEST_CHECK(f.open(QIODevice::ReadOnly), "File opened for read");
    QJsonDocument loadedDoc = QJsonDocument::fromJson(f.readAll());
    f.close();
    *canvas->document() = Document::fromJson(loadedDoc.object());
    canvas->rebuildScene();
    app.processEvents();

    TEST_CHECK(canvas->document()->molecules().size() == 1, "Reopened document has exactly 1 merged molecule");
    Molecule *reopenedMol = &canvas->document()->molecules().first();
    TEST_CHECK(reopenedMol->atomCount() == 11, "Reopened molecule contains all 11 atoms");
    TEST_CHECK(reopenedMol->bondCount() == 12, "Reopened molecule contains all 12 bonds");

    win->grab().save(screenshotDir + "/m3_5_1_gui_step5_reopened_persisted.png");

    std::cout << "\n====================================================================\n";
    std::cout << " [SUCCESS] GUI ACCEPTANCE COMPLETE — ALL STEPS VERIFIED 100%!       \n";
    std::cout << " Screenshots saved to: " << screenshotDir.toStdString() << "\n";
    std::cout << "====================================================================\n";

    return 0;
}
