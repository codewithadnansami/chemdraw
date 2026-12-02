#include <QApplication>
#include <QTest>
#include <QFileInfo>
#include <QFile>
#include <QDir>
#include <QPixmap>
#include <QImage>
#include <QPainter>
#include <QDebug>
#include <iostream>
#include <iomanip>
#include <vector>

#include "TestAssert.h"
#include "ui/MainWindow.h"
#include "canvas/ChemCanvas.h"
#include "ui/ChemDrawIcons.h"
#include "ui/ToolRegistry.h"
#include "ui/ToolPalettePopup.h"
#include "ui/ThemeManager.h"

using namespace MolForge;

int main(int argc, char *argv[]) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QApplication::setApplicationName("MolForge");
    QDir().mkpath("test_output");
    QDir().mkpath("/Users/adnan/.gemini/antigravity/brain/d59e08b0-a7ca-4eb3-bca7-ddad2507c09c/screenshots");

    std::cout << "====================================================================\n";
    std::cout << " MOLFORGE: LEFT TOOL PALETTE REDESIGN & FUNCTIONAL VERIFICATION     \n";
    std::cout << "====================================================================\n\n";

    MainWindow win;
    win.resize(1600, 1000);
    win.show();
    app.processEvents();

    ChemCanvas *canvas = win.currentCanvas();
    TEST_CHECK(canvas != nullptr, "Canvas active");

    // -------------------------------------------------------------------------
    // TEST 0: Palette Theme Consistency
    // -------------------------------------------------------------------------
    std::cout << "[Test 0] Palette Theme Consistency...\n";
    QFrame *palettePopup = nullptr;
    for (QWidget *widget : QApplication::allWidgets()) {
        if (widget->objectName() == "PalettePopupFrame") {
            palettePopup = qobject_cast<QFrame *>(widget);
            if (palettePopup) break;
        }
    }
    TEST_CHECK(palettePopup != nullptr, "Expandable palette popup exists");
    auto paletteButtons = palettePopup->findChildren<QToolButton*>();
    TEST_CHECK(!paletteButtons.isEmpty(), "Expandable palette has tool buttons");
    ThemeManager::instance().applyTheme(ThemeMode::Dark);
    app.processEvents();
    QToolButton *paletteToolButton = nullptr;
    for (QToolButton *button : paletteButtons) {
        if (button->objectName() != "paletteTearOffButton") {
            paletteToolButton = button;
            break;
        }
    }
    TEST_CHECK(paletteToolButton != nullptr, "Expandable palette contains a selectable tool button");
    TEST_CHECK(paletteToolButton->styleSheet().contains("#f4f4f5"),
               "Palette tool buttons use dark-theme text colors");
    TEST_CHECK(palettePopup->styleSheet().contains("#27272a"),
               "Palette popup uses dark-theme elevated surface");
    ThemeManager::instance().applyTheme(ThemeMode::Light);
    app.processEvents();
    TEST_CHECK(paletteToolButton->styleSheet().contains("#111827"),
               "Palette tool buttons update to light-theme text colors");

    // -------------------------------------------------------------------------
    // TEST 1: Tool Registry Completeness & Uniqueness
    // -------------------------------------------------------------------------
    std::cout << "[Test 1] Tool Registry Completeness & Uniqueness...\n";
    const auto &primaryTools = ToolRegistry::allPrimaryTools();
    TEST_CHECK(primaryTools.size() == 36, "Exactly 36 primary tools registered in ToolRegistry");

    QSet<CanvasTool> uniqueTools;
    QSet<QString> uniqueNames;
    for (CanvasTool t : primaryTools) {
        TEST_CHECK(!uniqueTools.contains(t), "No duplicate tool IDs in primary registry");
        uniqueTools.insert(t);

        const auto *def = ToolRegistry::getToolDefinition(t);
        TEST_CHECK(def != nullptr, "Tool definition exists");
        TEST_CHECK(!def->name.isEmpty(), "Tool definition has valid name");
        TEST_CHECK(!def->tooltip.isEmpty(), "Tool definition has valid tooltip");
        TEST_CHECK(!uniqueNames.contains(def->name), "Tool name is unique across primary tools");
        uniqueNames.insert(def->name);
    }
    std::cout << "  - Verified: 36 unique primary tools registered.\n\n";

    // -------------------------------------------------------------------------
    // TEST 2: Left-Side Palette Button Mapping (36 Buttons, 18 Rows × 2 Columns)
    // -------------------------------------------------------------------------
    std::cout << "[Test 2] Main Tool Palette Button Mapping...\n";
    auto toolButtons = win.mainToolButtons();
    TEST_CHECK(toolButtons.size() == 36, "Exact 36 buttons in main tool buttons map");

    for (CanvasTool t : primaryTools) {
        TEST_CHECK(toolButtons.contains(t), "Tool button exists in palette map for tool");
        ChemDrawToolButton *btn = toolButtons.value(t);
        TEST_CHECK(btn != nullptr, "Button pointer is valid");
        TEST_CHECK(btn->currentTool() == t, "Button currentTool matches its registered tool");
        TEST_CHECK(!btn->toolTip().isEmpty(), "Button has meaningful tooltip");
    }
    std::cout << "  - Verified: All 36 buttons mapped with 1-to-1 fidelity.\n\n";

    // -------------------------------------------------------------------------
    // TEST 3: Dedicated Ring & Chain Tools Stability (No Overwriting)
    // -------------------------------------------------------------------------
    std::cout << "[Test 3] Ring & Chain Tools Stability & Immutability...\n";
    QList<CanvasTool> ringTools = {
        CanvasTool::Ring3, CanvasTool::Ring4, CanvasTool::Ring5, CanvasTool::Ring6,
        CanvasTool::Ring7, CanvasTool::Ring8, CanvasTool::RingChair1, CanvasTool::RingChair2,
        CanvasTool::RingCyclopentadiene, CanvasTool::RingBenzene, CanvasTool::AcyclicChain
    };

    for (CanvasTool rt : ringTools) {
        ChemDrawToolButton *btn = toolButtons.value(rt);
        TEST_CHECK(btn != nullptr, "Ring button exists");
        TEST_CHECK(btn->palette() == nullptr, "Ring button has NO shared expandable palette");
        TEST_CHECK(ToolRegistry::hasFlyout(rt) == false, "Ring tool has hasFlyout=false");
    }

    // Activate each ring tool sequentially and verify other ring tools remain completely intact
    for (CanvasTool rt : ringTools) {
        win.selectMainTool(rt);
        app.processEvents();
        TEST_CHECK(canvas->currentTool() == rt, "Canvas received correct ring tool");
        TEST_CHECK(toolButtons.value(rt)->isChecked(), "Selected ring button is checked");

        // Verify other ring buttons still maintain their own identities
        for (CanvasTool otherRt : ringTools) {
            TEST_CHECK(toolButtons.value(otherRt)->currentTool() == otherRt,
                       "Other ring button retains its own unique tool ID");
        }
    }
    std::cout << "  - Verified: Selecting ring tools never overwrites other ring buttons.\n\n";

    // -------------------------------------------------------------------------
    // TEST 4: Rapid Switching Between Unrelated Tools (No Cross-Contamination)
    // Selection -> Bond -> Eraser -> Chain -> Ring -> Text -> Wedge -> Selection
    // -------------------------------------------------------------------------
    std::cout << "[Test 4] Rapid Tool Switching & Isolation...\n";
    QList<CanvasTool> switchCycle = {
        CanvasTool::SelectMarquee,
        CanvasTool::BondSingle,
        CanvasTool::Eraser,
        CanvasTool::AcyclicChain,
        CanvasTool::Ring6,
        CanvasTool::TextAnnotation,
        CanvasTool::BondWedge,
        CanvasTool::SelectLasso,
        CanvasTool::RingBenzene
    };

    for (int cycle = 0; cycle < 3; ++cycle) {
        for (CanvasTool st : switchCycle) {
            win.selectMainTool(st);
            app.processEvents();
            TEST_CHECK(canvas->currentTool() == st, "Canvas active tool matches switch target");

            ChemDrawToolButton *btn = toolButtons.value(st);
            TEST_CHECK(btn != nullptr && btn->isChecked(), "Target button is checked");

            // Verify cursor matches registry
            Qt::CursorShape expectedCursor = ToolRegistry::getToolCursor(st);
            TEST_CHECK(canvas->cursor().shape() == expectedCursor, "Canvas cursor matches tool registry");
        }
    }
    std::cout << "  - Verified: Repeated switching between unrelated tools preserves isolated state.\n\n";

    // -------------------------------------------------------------------------
    // TEST 5: Actual Drawing Behavior for Representative Tools
    // -------------------------------------------------------------------------
    std::cout << "[Test 5] Actual Canvas Drawing Behavior Verification...\n";

    // A. Cyclohexane ring stamp
    canvas->document()->clear();
    canvas->undoStack()->clear();
    win.selectMainTool(CanvasTool::Ring6);
    app.processEvents();

    QPoint ptCenter = canvas->mapFromScene(QPointF(400, 400));
    QTest::mousePress(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ptCenter);
    QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ptCenter);
    app.processEvents();

    TEST_CHECK(!canvas->document()->molecules().isEmpty(), "Molecule created by Ring6 stamp");
    TEST_CHECK(canvas->document()->molecules().first().atomCount() == 6, "Cyclohexane has exactly 6 atoms");
    TEST_CHECK(canvas->document()->molecules().first().bonds().size() == 6, "Cyclohexane has exactly 6 bonds");

    // B. Benzene ring stamp on empty canvas
    canvas->document()->clear();
    canvas->undoStack()->clear();
    win.selectMainTool(CanvasTool::RingBenzene);
    app.processEvents();

    QTest::mousePress(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ptCenter);
    QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ptCenter);
    app.processEvents();

    TEST_CHECK(!canvas->document()->molecules().isEmpty(), "Molecule created by RingBenzene stamp");
    TEST_CHECK(canvas->document()->molecules().first().atomCount() == 6, "Benzene has exactly 6 atoms");
    // Verify Kekule alternating single and double bonds
    int doubleBonds = 0;
    int singleBonds = 0;
    for (const auto &b : canvas->document()->molecules().first().bonds()) {
        if (b.order() == BondOrder::Double) doubleBonds++;
        if (b.order() == BondOrder::Single) singleBonds++;
    }
    TEST_CHECK(doubleBonds == 3 && singleBonds == 3, "Benzene has 3 double and 3 single bonds (Kekule)");

    // C. Cyclopropane ring stamp
    canvas->document()->clear();
    canvas->undoStack()->clear();
    win.selectMainTool(CanvasTool::Ring3);
    app.processEvents();

    QTest::mousePress(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ptCenter);
    QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ptCenter);
    app.processEvents();

    TEST_CHECK(!canvas->document()->molecules().isEmpty(), "Molecule created by Ring3 stamp");
    TEST_CHECK(canvas->document()->molecules().first().atomCount() == 3, "Cyclopropane has exactly 3 atoms");
    TEST_CHECK(canvas->document()->molecules().first().bonds().size() == 3, "Cyclopropane has exactly 3 bonds");

    // D. Solid Bond creation
    canvas->document()->clear();
    canvas->undoStack()->clear();
    win.selectMainTool(CanvasTool::BondSingle);
    app.processEvents();

    QPoint pt1 = canvas->mapFromScene(QPointF(300, 300));
    QPoint pt2 = canvas->mapFromScene(QPointF(350, 350));
    QTest::mousePress(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, pt1);
    QTest::mouseMove(canvas->viewport(), pt2);
    QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, pt2);
    app.processEvents();

    TEST_CHECK(!canvas->document()->molecules().isEmpty(), "Molecule created by BondSingle");
    TEST_CHECK(canvas->document()->molecules().first().atomCount() == 2, "Bond has exactly 2 atoms");
    TEST_CHECK(canvas->document()->molecules().first().bonds().size() == 1, "Single bond created");
    TEST_CHECK(canvas->document()->molecules().first().bonds().first().order() == BondOrder::Single, "Bond order is Single");

    // E. Acyclic Chain creation
    canvas->document()->clear();
    canvas->undoStack()->clear();
    win.selectMainTool(CanvasTool::AcyclicChain);
    app.processEvents();

    QPoint ptChainStart = canvas->mapFromScene(QPointF(200, 200));
    QPoint ptChainEnd = canvas->mapFromScene(QPointF(400, 200));
    QTest::mousePress(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ptChainStart);
    QTest::mouseMove(canvas->viewport(), ptChainEnd);
    QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, ptChainEnd);
    app.processEvents();

    TEST_CHECK(!canvas->document()->molecules().isEmpty(), "Chain drawn by AcyclicChain tool");
    TEST_CHECK(canvas->document()->molecules().first().atomCount() >= 4, "Acyclic chain has multiple atoms");

    std::cout << "  - Verified: Representative tools perform authentic chemical operations.\n\n";

    // -------------------------------------------------------------------------
    // TEST 6: Capture High-Resolution Verified GUI Screenshots
    // -------------------------------------------------------------------------
    std::cout << "[Test 6] Capturing High-Resolution Screenshots for Acceptance Evidence...\n";

    // Clear canvas and draw representative chemical showcase
    canvas->document()->clear();
    canvas->undoStack()->clear();

    // 1. Draw Benzene ring
    win.selectMainTool(CanvasTool::RingBenzene);
    app.processEvents();
    QPoint pBenz = canvas->mapFromScene(QPointF(350, 300));
    QTest::mousePress(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, pBenz);
    QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, pBenz);
    app.processEvents();

    // 2. Draw Cyclopentane ring
    win.selectMainTool(CanvasTool::Ring5);
    app.processEvents();
    QPoint pPent = canvas->mapFromScene(QPointF(550, 300));
    QTest::mousePress(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, pPent);
    QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, pPent);
    app.processEvents();

    // 3. Draw Cyclopropane ring
    win.selectMainTool(CanvasTool::Ring3);
    app.processEvents();
    QPoint pTri = canvas->mapFromScene(QPointF(750, 300));
    QTest::mousePress(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, pTri);
    QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, pTri);
    app.processEvents();

    // 4. Draw Acyclic chain
    win.selectMainTool(CanvasTool::AcyclicChain);
    app.processEvents();
    QPoint pCh1 = canvas->mapFromScene(QPointF(350, 500));
    QPoint pCh2 = canvas->mapFromScene(QPointF(600, 500));
    QTest::mousePress(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, pCh1);
    QTest::mouseMove(canvas->viewport(), pCh2);
    QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, pCh2);
    app.processEvents();

    // Select Marquee tool to show active selection state
    win.selectMainTool(CanvasTool::SelectMarquee);
    app.processEvents();

    // Capture Full Window Screenshot
    QPixmap fullWin = win.grab();
    fullWin.save("test_output/palette_redesign_full_window.png");
    fullWin.save("/Users/adnan/.gemini/antigravity/brain/d59e08b0-a7ca-4eb3-bca7-ddad2507c09c/screenshots/palette_redesign_full_window.png");

    // Capture Close-Up of the Complete 36-Tool Two-Column Palette
    ChemDrawToolButton *firstBtn = toolButtons.value(CanvasTool::SelectLasso);
    ChemDrawToolButton *lastBtn = toolButtons.value(CanvasTool::RingBenzene);
    TEST_CHECK(firstBtn != nullptr && lastBtn != nullptr, "Tool buttons exist for geometry grab");

    QWidget *gridContainer = firstBtn->parentWidget();
    TEST_CHECK(gridContainer != nullptr, "Grid container found for pixel-perfect palette grab");

    QRect fullGridRect = firstBtn->geometry().united(lastBtn->geometry()).adjusted(-2, -2, 2, 2);
    QPixmap paletteCloseUp = gridContainer->grab(fullGridRect);
    paletteCloseUp.save("test_output/palette_complete_twocolumn.png");
    paletteCloseUp.save("/Users/adnan/.gemini/antigravity/brain/d59e08b0-a7ca-4eb3-bca7-ddad2507c09c/screenshots/palette_complete_twocolumn.png");

    // 2x Scaled version for high-DPI viewing in documentation
    QPixmap palette2x = paletteCloseUp.scaled(paletteCloseUp.width() * 2, paletteCloseUp.height() * 2,
                                             Qt::KeepAspectRatio, Qt::SmoothTransformation);
    palette2x.save("/Users/adnan/.gemini/antigravity/brain/d59e08b0-a7ca-4eb3-bca7-ddad2507c09c/screenshots/palette_complete_twocolumn_2x.png");

    // Exact grab of Selection Group (Lasso, Marquee, Perspective, Fragmentation)
    QRect rSel = toolButtons.value(CanvasTool::SelectLasso)->geometry()
                 .united(toolButtons.value(CanvasTool::MassFragmentation)->geometry()).adjusted(-2, -2, 2, 2);
    QPixmap selPix = gridContainer->grab(rSel);
    QPixmap sel2x = selPix.scaled(selPix.width() * 2, selPix.height() * 2, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    sel2x.save("/Users/adnan/.gemini/antigravity/brain/d59e08b0-a7ca-4eb3-bca7-ddad2507c09c/screenshots/palette_group_selection.png");

    // Exact grab of Bonds Group (Solid, Eraser, Multiple, Pen, Dashed, Text, Hashed, Arrow, Hashed Wedge, Orbital, Bold, Drawing, Wedge, Bracket, Hollow Wedge, Symbols, Wavy, Query)
    QRect rBonds = toolButtons.value(CanvasTool::BondSingle)->geometry()
                   .united(toolButtons.value(CanvasTool::QueryTools)->geometry()).adjusted(-2, -2, 2, 2);
    QPixmap bondsPix = gridContainer->grab(rBonds);
    QPixmap bonds2x = bondsPix.scaled(bondsPix.width() * 2, bondsPix.height() * 2, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    bonds2x.save("/Users/adnan/.gemini/antigravity/brain/d59e08b0-a7ca-4eb3-bca7-ddad2507c09c/screenshots/palette_group_bonds_closeup.png");

    // Exact grab of Rings & Chains Group (Acyclic Chain, Templates, Cyclopropane, Cyclobutane, Cyclopentane, Cyclohexane, Cycloheptane, Cyclooctane, Chair 1, Chair 2, Cyclopentadiene, Benzene)
    QRect rRings = toolButtons.value(CanvasTool::AcyclicChain)->geometry()
                   .united(toolButtons.value(CanvasTool::RingBenzene)->geometry()).adjusted(-2, -2, 2, 2);
    QPixmap ringsPix = gridContainer->grab(rRings);
    QPixmap rings2x = ringsPix.scaled(ringsPix.width() * 2, ringsPix.height() * 2, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    rings2x.save("/Users/adnan/.gemini/antigravity/brain/d59e08b0-a7ca-4eb3-bca7-ddad2507c09c/screenshots/palette_group_rings_closeup.png");

    // Capture Canvas Close-Up with Chemical Drawings
    QPixmap canvasCloseUp = canvas->grab();
    canvasCloseUp.save("test_output/palette_representative_drawings.png");
    canvasCloseUp.save("/Users/adnan/.gemini/antigravity/brain/d59e08b0-a7ca-4eb3-bca7-ddad2507c09c/screenshots/palette_representative_drawings.png");

    std::cout << "  - Screenshot 1: palette_redesign_full_window.png\n";
    std::cout << "  - Screenshot 2: palette_complete_twocolumn.png & 2x\n";
    std::cout << "  - Screenshot 3: palette_group_selection.png\n";
    std::cout << "  - Screenshot 4: palette_group_bonds_closeup.png\n";
    std::cout << "  - Screenshot 5: palette_group_rings_closeup.png\n";
    std::cout << "  - Screenshot 6: palette_representative_drawings.png\n\n";

    std::cout << "====================================================================\n";
    std::cout << " ALL PALETTE REDESIGN & FUNCTIONAL TESTS PASSED (100% SUCCESS)!     \n";
    std::cout << "====================================================================\n";

    std::exit(0);
}
