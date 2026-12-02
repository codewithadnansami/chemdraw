#pragma once

#include <QIcon>
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>
#include <QColor>
#include "canvas/ChemCanvas.h"

namespace MolForge {

enum class ActionIcon {
    // Document
    NewDoc, OpenDoc, SaveDoc, ExportPdf,
    // Edit & History
    Undo, Redo, Cut, Copy, Paste,
    // Alignment & Geometry
    AlignLeft, AlignCenterH, AlignRight, AlignTop, AlignMiddleV, AlignBottom,
    DistributeH, DistributeV, FlipH, FlipV, Rotate90, Group, Ungroup,
    // Structure & Intelligence
    Clean2D, CheckStructure, Conformer3D, NmrProton, NmrCarbon, NameToStructure,
    // BioDraw & Glassware
    Flask, Beaker, Condenser, Cell, Membrane, DnaHelix, Plasmid, Antibody, Receptor,
    // Biopolymers
    AminoAcid, DnaOligo, RnaOligo,
    // Formatting
    TextBold, TextItalic, TextUnderline, Subscript, Superscript, FormulaSubscript,
    // View
    ZoomIn, ZoomOut, ZoomFit, Zoom100
};

class ChemDrawIcons {
public:
    static QIcon getToolIcon(CanvasTool tool, bool hasFlyoutTriangle = false);
    static QPixmap getToolPixmap(CanvasTool tool, int size = 24, bool hasFlyoutTriangle = false);

    static QIcon getActionIcon(ActionIcon icon, const QColor &color = QColor(0x22, 0x22, 0x22), int size = 20);
    static QPixmap getActionPixmap(ActionIcon icon, int size = 20, const QColor &color = QColor(0x22, 0x22, 0x22));
};

} // namespace MolForge
