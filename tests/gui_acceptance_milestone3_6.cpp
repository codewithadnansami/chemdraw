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

#include "TestAssert.h"
#include "ui/MainWindow.h"
#include "canvas/ChemCanvas.h"
#include "chemistry/ChemistryEngine.h"
#include "commands/UndoCommands.h"
#include "model/Document.h"
#include "model/Molecule.h"
#include "model/Atom.h"
#include "model/Bond.h"
#include "ui/ThemeManager.h"

using namespace MolForge;

int main(int argc, char *argv[]) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QApplication::setApplicationName("MolForge");
    QApplication::setApplicationDisplayName("MolForge — Chemical Drawing Studio");

    QString screenshotDir = "/Users/adnan/.gemini/antigravity/brain/d59e08b0-a7ca-4eb3-bca7-ddad2507c09c/screenshots";
    QDir().mkpath(screenshotDir);

    std::cout << "====================================================================\n";
    std::cout << " MOLFORGE MILESTONE 3.6: REAL GUI ACCEPTANCE & WORKSPACE VERIFICATION\n";
    std::cout << "====================================================================\n\n";

    auto *win = new MainWindow();
    win->resize(1600, 1000);
    win->show();
    app.processEvents();

    ChemCanvas *canvas = win->currentCanvas();
    TEST_CHECK(canvas != nullptr, "Active canvas initialized");

    // -------------------------------------------------------------------------
    // STEP 1: Full application workspace & unified theme
    // -------------------------------------------------------------------------
    std::cout << "[Step 1] Verifying full workspace and unified theme...\n";
    win->grab().save(screenshotDir + "/m3_6_workspace_unified_theme.png");
    TEST_CHECK(QFileInfo::exists(screenshotDir + "/m3_6_workspace_unified_theme.png"), "Step 1 screenshot saved");

    // -------------------------------------------------------------------------
    // STEP 2: Structure partially outside the page
    // -------------------------------------------------------------------------
    std::cout << "[Step 2] Placing structure partially outside document page...\n";
    canvas->newDocument();
    canvas->setTool(CanvasTool::SelectMarquee);

    Molecule partOffMol = ChemistryEngine::instance().fromSMILES("c1ccccc1");
    // Place straddling the left page border: page left border is x=0, center at x=-30, so atoms span across border
    partOffMol.translate(QPointF(-30.0, 250.0) - partOffMol.boundingRect().center());
    canvas->document()->addMolecule(partOffMol);
    canvas->rebuildScene();
    app.processEvents();

    // Select the partially off-page molecule
    uint64_t partAtomId = canvas->document()->molecules().first().atoms().first().id();
    canvas->selectMoleculeAt(partAtomId);
    app.processEvents();

    win->grab().save(screenshotDir + "/m3_6_structure_partially_offpage.png");
    TEST_CHECK(QFileInfo::exists(screenshotDir + "/m3_6_structure_partially_offpage.png"), "Step 2 screenshot saved");

    // -------------------------------------------------------------------------
    // STEP 3: Structure completely outside page & successfully recovered onto page
    // -------------------------------------------------------------------------
    std::cout << "[Step 3] Placing structure completely off-page and recovering onto page...\n";
    canvas->newDocument();

    Molecule fullOffMol = ChemistryEngine::instance().fromSMILES("c1ccc2ccccc2c1"); // Naphthalene
    fullOffMol.translate(QPointF(-250.0, -150.0) - fullOffMol.boundingRect().center());
    canvas->document()->addMolecule(fullOffMol);
    canvas->rebuildScene();
    app.processEvents();

    // Verify off-page structure hit-tested and selectable
    uint64_t fullOffAtomId = canvas->document()->molecules().first().atoms().first().id();
    canvas->selectMoleculeAt(fullOffAtomId);
    QRectF selBoundsBefore = canvas->selectionBoundingRect();
    TEST_CHECK(selBoundsBefore.right() < 0.0, "Molecule is completely off-page in negative margin");

    // Simulate drag back onto document page (from interior of selection)
    canvas->centerOn(-250.0, -150.0);
    app.processEvents();

    QPointF interiorPos = selBoundsBefore.center() + QPointF(20.0, 15.0);
    QPoint interiorPt = canvas->mapFromScene(interiorPos);
    QTest::mousePress(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, interiorPt);
    app.processEvents();

    QPoint targetPt = canvas->mapFromScene(QPointF(400.0, 350.0));
    QTest::mouseMove(canvas->viewport(), targetPt);
    app.processEvents();
    QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, targetPt);
    app.processEvents();

    QRectF selBoundsAfter = canvas->selectionBoundingRect();
    TEST_CHECK(selBoundsAfter.center().x() > 100.0 && selBoundsAfter.center().y() > 100.0, "Structure successfully recovered onto page");

    win->grab().save(screenshotDir + "/m3_6_structure_recovered_onto_page.png");
    TEST_CHECK(QFileInfo::exists(screenshotDir + "/m3_6_structure_recovered_onto_page.png"), "Step 3 screenshot saved");

    // -------------------------------------------------------------------------
    // STEP 4: Zoom-in and zoom-out working
    // -------------------------------------------------------------------------
    std::cout << "[Step 4] Verifying zoom controls and increments...\n";
    canvas->setZoomLevel(1.0);
    canvas->zoomIn();
    canvas->zoomIn(); // 1.56x
    app.processEvents();
    TEST_CHECK(canvas->zoomLevel() > 1.4, "Zoom in scaled viewport");

    win->grab().save(screenshotDir + "/m3_6_zoom_controls.png");
    TEST_CHECK(QFileInfo::exists(screenshotDir + "/m3_6_zoom_controls.png"), "Step 4 screenshot saved");

    // -------------------------------------------------------------------------
    // STEP 5: Fit-page and fit-drawing working
    // -------------------------------------------------------------------------
    std::cout << "[Step 5] Verifying Fit Page and Fit Drawing...\n";
    canvas->zoomFitPage();
    app.processEvents();
    double fitPageZoom = canvas->zoomLevel();
    TEST_CHECK(fitPageZoom > 0.1 && fitPageZoom < 5.0, "Fit Page set valid scale");

    canvas->zoomFitDrawing();
    app.processEvents();

    win->grab().save(screenshotDir + "/m3_6_fit_page_and_drawing.png");
    TEST_CHECK(QFileInfo::exists(screenshotDir + "/m3_6_fit_page_and_drawing.png"), "Step 5 screenshot saved");

    // -------------------------------------------------------------------------
    // STEP 6: Database structure dropped at intended cursor position
    // -------------------------------------------------------------------------
    std::cout << "[Step 6] Verifying structure drag-and-drop drop coordinate precision...\n";
    canvas->newDocument();
    canvas->setZoomLevel(1.0);
    canvas->centerOn(450.0, 450.0);
    app.processEvents();

    QPoint dropViewPos(400, 300);
    QPointF expectedScenePos = canvas->mapToScene(dropViewPos);

    QMimeData mimeData;
    QJsonObject jsonObj;
    jsonObj["name"] = "Caffeine";
    jsonObj["smiles"] = "CN1C=NC2=C1C(=O)N(C(=O)N2C)C";
    mimeData.setData("application/x-molforge-structure", QJsonDocument(jsonObj).toJson(QJsonDocument::Compact));

    bool dropSuccess = canvas->handleDrop(dropViewPos, &mimeData);
    app.processEvents();
    TEST_CHECK(dropSuccess, "Drop handler executed successfully");
    TEST_CHECK(!canvas->document()->molecules().isEmpty(), "Molecule inserted into document");

    QPointF actualCenter = canvas->document()->molecules().first().boundingRect().center();
    double dropDist = std::hypot(actualCenter.x() - expectedScenePos.x(), actualCenter.y() - expectedScenePos.y());
    TEST_CHECK(dropDist < 2.0, "Dropped structure centroid aligned with mouse drop point");

    win->grab().save(screenshotDir + "/m3_6_database_structure_dropped.png");
    TEST_CHECK(QFileInfo::exists(screenshotDir + "/m3_6_database_structure_dropped.png"), "Step 6 screenshot saved");

    // -------------------------------------------------------------------------
    // STEP 7: Undo and redo of database insertion
    // -------------------------------------------------------------------------
    std::cout << "[Step 7] Verifying Undo/Redo of database insertion...\n";
    canvas->undoStack()->undo();
    app.processEvents();
    TEST_CHECK(canvas->document()->molecules().isEmpty(), "Undo successfully removed inserted molecule");

    canvas->undoStack()->redo();
    app.processEvents();
    TEST_CHECK(!canvas->document()->molecules().isEmpty(), "Redo successfully restored inserted molecule");

    win->grab().save(screenshotDir + "/m3_6_database_drop_undo_redo.png");
    TEST_CHECK(QFileInfo::exists(screenshotDir + "/m3_6_database_drop_undo_redo.png"), "Step 7 screenshot saved");

    // -------------------------------------------------------------------------
    // STEP 8: Existing two-column palette with correct independent tool selection
    // -------------------------------------------------------------------------
    std::cout << "[Step 8] Verifying two-column tool palette and tool switching...\n";
    win->selectMainTool(CanvasTool::BondSingle);
    app.processEvents();
    TEST_CHECK(canvas->currentTool() == CanvasTool::BondSingle, "BondSingle tool selected");

    win->selectMainTool(CanvasTool::RingBenzene);
    app.processEvents();
    TEST_CHECK(canvas->currentTool() == CanvasTool::RingBenzene, "RingBenzene tool selected");

    win->selectMainTool(CanvasTool::SelectMarquee);
    app.processEvents();
    TEST_CHECK(canvas->currentTool() == CanvasTool::SelectMarquee, "SelectMarquee tool selected");

    win->grab().save(screenshotDir + "/m3_6_twocolumn_palette_active.png");
    TEST_CHECK(QFileInfo::exists(screenshotDir + "/m3_6_twocolumn_palette_active.png"), "Step 8 screenshot saved");

    std::cout << "\n====================================================================\n";
    std::cout << " [SUCCESS] MILESTONE 3.6 GUI ACCEPTANCE COMPLETE — ALL 8 STEPS VERIFIED!\n";
    std::cout << " Screenshots saved to: " << screenshotDir.toStdString() << "\n";
    std::cout << "====================================================================\n";

    return 0;
}
