#include "ToolRegistry.h"

namespace MolForge {

QMap<CanvasTool, ToolDefinition> ToolRegistry::s_registry;
QList<CanvasTool> ToolRegistry::s_primaryTools;
QList<CanvasTool> ToolRegistry::s_allTools;
bool ToolRegistry::s_initialized = false;

void ToolRegistry::initialize() {
    if (s_initialized) return;

    s_registry.clear();
    s_primaryTools.clear();
    s_allTools.clear();

    auto reg = [](CanvasTool id, const QString &name, const QString &shortcut,
                  const QString &tooltip, const QString &cat, bool hasFlyout,
                  const QList<CanvasTool> &flyout, Qt::CursorShape cursor, bool isPrimary = false) {
        ToolDefinition def{id, name, shortcut, tooltip, cat, hasFlyout, flyout, cursor};
        s_registry[id] = def;
        s_allTools.append(id);
        if (isPrimary) {
            s_primaryTools.append(id);
        }
    };

    // =========================================================================
    // 36 CHEMDRAW PRIMARY PALETTE TOOLS (18 ROWS × 2 COLUMNS)
    // =========================================================================

    // Row 0: Selection Tools
    reg(CanvasTool::SelectLasso, "Lasso Selection", "",
        "Freehand lasso selection tool (select explicitly)", "Selection",
        true, {CanvasTool::SelectLasso, CanvasTool::SelectPolygonalLasso}, Qt::ArrowCursor, true);

    reg(CanvasTool::SelectMarquee, "Marquee Selection", "Spacebar",
        "Marquee Selection Tool [Spacebar] (Click/Hold for Selection Palette)", "Selection",
        true, {CanvasTool::SelectMarquee, CanvasTool::StructurePerspective}, Qt::ArrowCursor, true);

    // Row 1: Perspective & Fragmentation
    reg(CanvasTool::StructurePerspective, "Structure Perspective", "Alt+d",
        "Structure Perspective Tool [Alt+d]", "Selection",
        false, {}, Qt::ArrowCursor, true);

    reg(CanvasTool::MassFragmentation, "Mass Fragmentation", "Shift+m",
        "Mass Fragmentation Tool [Shift+m]", "Advanced",
        false, {}, Qt::CrossCursor, true);

    // Row 2: Solid Bond & Eraser
    reg(CanvasTool::BondSingle, "Solid Single Bond", "1 / x",
        "Solid Single Bond [1 / x]", "Bonds",
        false, {}, Qt::CrossCursor, true);

    reg(CanvasTool::Eraser, "Eraser", "Del / Backspace",
        "Eraser Tool [Del / Backspace]", "Drawing",
        false, {}, Qt::PointingHandCursor, true);

    // Row 3: Multiple Bond & Pen
    reg(CanvasTool::BondMultiple, "Multiple Bond", "2 / 3",
        "Multiple Bond [2 / 3] (Click/Hold for Multiple Bond Palette)", "Bonds",
        true, {CanvasTool::BondDouble, CanvasTool::BondDoubleCentered, CanvasTool::BondDoubleRing,
               CanvasTool::BondTriple, CanvasTool::BondQuadruple, CanvasTool::BondDative, CanvasTool::BondDoubleEither},
        Qt::CrossCursor, true);

    reg(CanvasTool::Pen, "Pen Tool", "p",
        "Pen Tool (Freehand Drawing)", "Drawing",
        false, {}, Qt::CrossCursor, true);

    // Row 4: Dashed Bond & Text
    reg(CanvasTool::BondDashed, "Dashed Bond", "d",
        "Dashed Bond [d]", "Bonds",
        false, {}, Qt::CrossCursor, true);

    reg(CanvasTool::TextAnnotation, "Text Tool", "t",
        "Text Tool [t]", "Drawing",
        false, {}, Qt::IBeamCursor, true);

    // Row 5: Hashed Bond & Reaction Arrow
    reg(CanvasTool::BondHashed, "Hashed Bond", "Shift+h",
        "Hashed Bond [Shift+h]", "Bonds",
        false, {}, Qt::CrossCursor, true);

    reg(CanvasTool::ReactionArrowForward, "Arrow Tool", "e",
        "Arrow Tool [e] (Click/Hold for Reaction Arrows)", "Drawing",
        true, {CanvasTool::ReactionArrowForward, CanvasTool::ReactionArrowEquilibrium,
               CanvasTool::ReactionArrowResonance, CanvasTool::ReactionArrowRetrosynthetic,
               CanvasTool::ReactionArrowReversible, CanvasTool::ReactionArrowNoReaction,
               CanvasTool::CurvedArrow, CanvasTool::CurvedArrowFishhook, CanvasTool::ReactionArrowArc},
        Qt::CrossCursor, true);

    // Row 6: Hashed Wedged Bond & Orbitals
    reg(CanvasTool::BondHashedWedge, "Hashed Wedged Bond", "h / 5",
        "Hashed Wedged Bond (Stereo Down) [h / 5]", "Bonds",
        false, {}, Qt::CrossCursor, true);

    reg(CanvasTool::OrbitalTool, "Orbital Tool", "Shift+g",
        "Orbital Tool [Shift+g] (Click/Hold for Orbitals)", "Drawing",
        true, {CanvasTool::OrbitalTool, CanvasTool::ShapeArc}, Qt::CrossCursor, true);

    // Row 7: Bold Bond & Drawing Shapes
    reg(CanvasTool::BondBold, "Bold Bond", "b",
        "Bold Bond [b]", "Bonds",
        false, {}, Qt::CrossCursor, true);

    reg(CanvasTool::DrawingTool, "Drawing Tool", "",
        "Drawing Tool (Shapes & Arcs) (Click/Hold for Shapes)", "Drawing",
        true, {CanvasTool::DrawingTool, CanvasTool::ShapeRectangle, CanvasTool::ShapeRoundedRectangle,
               CanvasTool::ShapeEllipse, CanvasTool::ShapeLine, CanvasTool::ShapeArc},
        Qt::CrossCursor, true);

    // Row 8: Wedged Bond & Brackets
    reg(CanvasTool::BondWedge, "Wedged Bond", "w / 4",
        "Wedged Bond (Stereo Up) [w / 4] (Click/Hold for Wedge Palette)", "Bonds",
        true, {CanvasTool::BondWedge, CanvasTool::BondHashedWedge, CanvasTool::BondHollowWedge},
        Qt::CrossCursor, true);

    reg(CanvasTool::BracketPolymer, "Bracket Tool", "Shift+t",
        "Bracket Tool [Shift+t] (Click/Hold for Brackets)", "Drawing",
        true, {CanvasTool::BracketSquare, CanvasTool::BracketRound, CanvasTool::BracketCurly,
               CanvasTool::BracketPolymer, CanvasTool::BracketTransitionState, CanvasTool::BracketCharge},
        Qt::CrossCursor, true);

    // Row 9: Hollow Wedged Bond & Chemical Symbols
    reg(CanvasTool::BondHollowWedge, "Hollow Wedged Bond", "Alt+w",
        "Hollow Wedged Bond [Alt+w]", "Bonds",
        false, {}, Qt::CrossCursor, true);

    reg(CanvasTool::ChemicalSymbols, "Chemical Symbols", "Shift+e",
        "Chemical Symbols [Shift+e / + / -] (Click/Hold for Charge Symbols)", "Symbols",
        true, {CanvasTool::ChargePositive, CanvasTool::ChargeNegative, CanvasTool::ChargeRadical,
               CanvasTool::ChargeLonePair, CanvasTool::ChargeRadicalCation, CanvasTool::ChargeRadicalAnion},
        Qt::CrossCursor, true);

    // Row 10: Wavy Bond & Query Tools
    reg(CanvasTool::BondWavy, "Wavy Bond", "y",
        "Wavy Bond (Either Stereochemistry) [y]", "Bonds",
        false, {}, Qt::CrossCursor, true);

    reg(CanvasTool::QueryTools, "Query Tools", "?",
        "Query Tools [?] (Click/Hold for Query Annotations)", "Symbols",
        true, {CanvasTool::QueryTools, CanvasTool::BondAny, CanvasTool::BondSingleOrDouble,
               CanvasTool::BondSingleOrAromatic, CanvasTool::BondDoubleOrAromatic},
        Qt::CrossCursor, true);

    // Row 11: Biopolymer Sequence & Advanced/TLC
    reg(CanvasTool::SequenceTool, "Sequence Tool", "",
        "Sequence Tool (Click/Hold for Biopolymers)", "Advanced",
        true, {CanvasTool::SequenceAminoAcid, CanvasTool::SequenceDNA,
               CanvasTool::SequenceRNA, CanvasTool::SequenceHELM},
        Qt::CrossCursor, true);

    reg(CanvasTool::TLCPlate, "Advanced Tool", "g",
        "Advanced Tool [g] (Click/Hold for TLC & Plasmid)", "Advanced",
        true, {CanvasTool::TLCPlate, CanvasTool::PlasmidMap, CanvasTool::MassFragmentation},
        Qt::CrossCursor, true);

    // Row 12: Acyclic Chain & Templates
    reg(CanvasTool::AcyclicChain, "Acyclic Chain", "Shift+x",
        "Acyclic Chain Tool [Shift+x]", "Rings",
        false, {}, Qt::CrossCursor, true);

    reg(CanvasTool::TemplatesTool, "Templates Tool", "",
        "Templates Tool (Click/Hold for Template Library)", "Rings",
        true, {CanvasTool::TemplatesTool, CanvasTool::RingBenzene, CanvasTool::RingChair1},
        Qt::CrossCursor, true);

    // Row 13: Cyclopropane & Cyclobutane
    reg(CanvasTool::Ring3, "Cyclopropane Ring", "v / 3",
        "Cyclopropane Ring (3) [v / 3]", "Rings",
        false, {}, Qt::CrossCursor, true);

    reg(CanvasTool::Ring4, "Cyclobutane Ring", "u / 4",
        "Cyclobutane Ring (4) [u / 4]", "Rings",
        false, {}, Qt::CrossCursor, true);

    // Row 14: Cyclopentane & Cyclohexane
    reg(CanvasTool::Ring5, "Cyclopentane Ring", "7 / 5",
        "Cyclopentane Ring (5) [7 / 5]", "Rings",
        false, {}, Qt::CrossCursor, true);

    reg(CanvasTool::Ring6, "Cyclohexane Ring", "6",
        "Cyclohexane Ring (6) [6]", "Rings",
        false, {}, Qt::CrossCursor, true);

    // Row 15: Cycloheptane & Cyclooctane
    reg(CanvasTool::Ring7, "Cycloheptane Ring", "7",
        "Cycloheptane Ring (7) [7]", "Rings",
        false, {}, Qt::CrossCursor, true);

    reg(CanvasTool::Ring8, "Cyclooctane Ring", "8",
        "Cyclooctane Ring (8) [8]", "Rings",
        false, {}, Qt::CrossCursor, true);

    // Row 16: Chair 1 & Chair 2
    reg(CanvasTool::RingChair1, "Chair Cyclohexane (1)", "9",
        "Chair Cyclohexane (1) [9]", "Rings",
        false, {}, Qt::CrossCursor, true);

    reg(CanvasTool::RingChair2, "Chair Cyclohexane (2)", "0",
        "Chair Cyclohexane (2) [0]", "Rings",
        false, {}, Qt::CrossCursor, true);

    // Row 17: Cyclopentadiene & Benzene
    reg(CanvasTool::RingCyclopentadiene, "Cyclopentadiene Ring", "Shift+j / z",
        "Cyclopentadiene Ring [Shift+j / z]", "Rings",
        false, {}, Qt::CrossCursor, true);

    reg(CanvasTool::RingBenzene, "Benzene Ring", "j / a",
        "Benzene Ring [j / a]", "Rings",
        false, {}, Qt::CrossCursor, true);

    // =========================================================================
    // SECONDARY / FLYOUT-ONLY VARIANTS
    // =========================================================================
    reg(CanvasTool::BondDouble, "Double Bond", "2", "Double Bond [2]", "Bonds", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::BondDoubleCentered, "Double Bond (Symmetric)", "", "Double Bond (Centered)", "Bonds", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::BondDoubleRing, "Double Bond (Ring Aligned)", "", "Double Bond (Ring Aligned)", "Bonds", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::BondTriple, "Triple Bond", "3", "Triple Bond [3]", "Bonds", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::BondQuadruple, "Quadruple Bond", "4", "Quadruple Bond [4]", "Bonds", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::BondDative, "Dative / Coordination Bond", "", "Dative Bond", "Bonds", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::BondDoubleEither, "Double Either Bond", "", "Double Either Bond", "Bonds", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::BondAny, "Any Bond (Query)", "", "Any Bond (Query)", "Bonds", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::BondSingleOrDouble, "Single or Double Bond (Query)", "", "Single or Double Bond (Query)", "Bonds", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::BondSingleOrAromatic, "Single or Aromatic Bond (Query)", "", "Single or Aromatic Bond (Query)", "Bonds", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::BondDoubleOrAromatic, "Double or Aromatic Bond (Query)", "", "Double or Aromatic Bond (Query)", "Bonds", false, {}, Qt::CrossCursor, false);

    reg(CanvasTool::SelectPolygonalLasso, "Polygonal Lasso", "", "Polygonal Lasso Selection", "Selection", false, {}, Qt::ArrowCursor, false);

    reg(CanvasTool::ReactionArrowEquilibrium, "Equilibrium Arrows", "", "Equilibrium Arrows (⇌)", "Drawing", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::ReactionArrowResonance, "Resonance Arrow", "", "Resonance Arrow (↔)", "Drawing", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::ReactionArrowRetrosynthetic, "Retrosynthetic Arrow", "", "Retrosynthetic Arrow (⇒)", "Drawing", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::ReactionArrowReversible, "Reversible Opposing Arrows", "", "Reversible Opposing Arrows", "Drawing", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::ReactionArrowNoReaction, "No-Reaction Arrow", "", "No-Reaction Arrow", "Drawing", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::CurvedArrow, "Curved Mechanism Arrow", "", "Curved Mechanism Arrow (2-Electron)", "Drawing", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::CurvedArrowFishhook, "Radical Fishhook Arrow", "", "Radical Fishhook Arrow (1-Electron)", "Drawing", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::ReactionArrowArc, "Curved Reaction Arc Arrow", "", "Curved Reaction Arc Arrow", "Drawing", false, {}, Qt::CrossCursor, false);

    reg(CanvasTool::ChargePositive, "Positive Charge (⊕)", "+", "Positive Charge (⊕)", "Symbols", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::ChargeNegative, "Negative Charge (⊖)", "-", "Negative Charge (⊖)", "Symbols", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::ChargeRadical, "Radical Dot (•)", "", "Radical Dot (•)", "Symbols", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::ChargeLonePair, "Lone Pair (:)", "", "Lone Pair (:)", "Symbols", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::ChargeRadicalCation, "Radical Cation (•+)", "", "Radical Cation (•+)", "Symbols", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::ChargeRadicalAnion, "Radical Anion (•-)", "", "Radical Anion (•-)", "Symbols", false, {}, Qt::CrossCursor, false);

    reg(CanvasTool::BracketSquare, "Square Brackets [ ]", "", "Square Brackets [ ]", "Drawing", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::BracketRound, "Round Brackets ( )", "", "Round Brackets ( )", "Drawing", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::BracketCurly, "Curly Braces { }", "", "Curly Braces { }", "Drawing", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::BracketTransitionState, "Transition State Brackets [ ]‡", "", "Transition State Brackets [ ]‡", "Drawing", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::BracketCharge, "Charged Formula Brackets", "", "Charged Formula Brackets", "Drawing", false, {}, Qt::CrossCursor, false);

    reg(CanvasTool::ShapeRectangle, "Rectangle Shape", "", "Rectangle Shape", "Drawing", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::ShapeRoundedRectangle, "Rounded Rectangle Shape", "", "Rounded Rectangle Shape", "Drawing", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::ShapeEllipse, "Ellipse Shape", "", "Ellipse Shape", "Drawing", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::ShapeLine, "Line Shape", "", "Line Shape", "Drawing", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::ShapeArc, "Arc Shape", "", "Arc Shape", "Drawing", false, {}, Qt::CrossCursor, false);

    reg(CanvasTool::SequenceAminoAcid, "Amino Acid Sequence", "", "Amino Acid Sequence", "Advanced", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::SequenceDNA, "DNA Sequence", "", "DNA Sequence", "Advanced", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::SequenceRNA, "RNA Sequence", "", "RNA Sequence", "Advanced", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::SequenceHELM, "HELM Sequence", "", "HELM Sequence", "Advanced", false, {}, Qt::CrossCursor, false);
    reg(CanvasTool::PlasmidMap, "Plasmid Map", "", "Circular Plasmid Map", "Advanced", false, {}, Qt::CrossCursor, false);

    s_initialized = true;
}

void ToolRegistry::ensureInitialized() {
    if (!s_initialized) {
        initialize();
    }
}

const ToolDefinition* ToolRegistry::getToolDefinition(CanvasTool tool) {
    ensureInitialized();
    auto it = s_registry.find(tool);
    if (it != s_registry.end()) {
        return &it.value();
    }
    return nullptr;
}

QString ToolRegistry::getToolName(CanvasTool tool) {
    const auto *def = getToolDefinition(tool);
    return def ? def->name : QString("Tool %1").arg(static_cast<int>(tool));
}

QString ToolRegistry::getToolTooltip(CanvasTool tool) {
    const auto *def = getToolDefinition(tool);
    return def ? def->tooltip : QString("Tool %1").arg(static_cast<int>(tool));
}

QString ToolRegistry::getToolShortcut(CanvasTool tool) {
    const auto *def = getToolDefinition(tool);
    return def ? def->shortcut : QString();
}

Qt::CursorShape ToolRegistry::getToolCursor(CanvasTool tool) {
    const auto *def = getToolDefinition(tool);
    return def ? def->cursor : Qt::CrossCursor;
}

bool ToolRegistry::hasFlyout(CanvasTool tool) {
    const auto *def = getToolDefinition(tool);
    return def ? def->hasFlyout : false;
}

QList<CanvasTool> ToolRegistry::getFlyoutTools(CanvasTool tool) {
    const auto *def = getToolDefinition(tool);
    return def ? def->flyoutTools : QList<CanvasTool>();
}

const QList<CanvasTool>& ToolRegistry::allPrimaryTools() {
    ensureInitialized();
    return s_primaryTools;
}

const QList<CanvasTool>& ToolRegistry::allTools() {
    ensureInitialized();
    return s_allTools;
}

bool ToolRegistry::isPrimaryTool(CanvasTool tool) {
    ensureInitialized();
    return s_primaryTools.contains(tool);
}

bool ToolRegistry::isBondTool(CanvasTool tool) {
    const auto *def = getToolDefinition(tool);
    return def && def->category == "Bonds";
}

bool ToolRegistry::isRingTool(CanvasTool tool) {
    const auto *def = getToolDefinition(tool);
    return def && def->category == "Rings";
}

bool ToolRegistry::isSelectionTool(CanvasTool tool) {
    const auto *def = getToolDefinition(tool);
    return def && def->category == "Selection";
}

} // namespace MolForge
