#pragma once

#include <QString>
#include <QList>
#include <QMap>
#include <QCursor>
#include <QIcon>
#include <QPixmap>
#include "canvas/ChemCanvas.h"

namespace MolForge {

struct ToolDefinition {
    CanvasTool toolId;
    QString name;
    QString shortcut;
    QString tooltip;
    QString category; // "Selection", "Bonds", "Drawing", "Symbols", "Advanced", "Rings"
    bool hasFlyout;
    QList<CanvasTool> flyoutTools;
    Qt::CursorShape cursor;
};

class ToolRegistry {
public:
    static void initialize();
    static const ToolDefinition* getToolDefinition(CanvasTool tool);
    static QString getToolName(CanvasTool tool);
    static QString getToolTooltip(CanvasTool tool);
    static QString getToolShortcut(CanvasTool tool);
    static Qt::CursorShape getToolCursor(CanvasTool tool);
    static bool hasFlyout(CanvasTool tool);
    static QList<CanvasTool> getFlyoutTools(CanvasTool tool);

    static const QList<CanvasTool>& allPrimaryTools();
    static const QList<CanvasTool>& allTools();

    static bool isPrimaryTool(CanvasTool tool);
    static bool isBondTool(CanvasTool tool);
    static bool isRingTool(CanvasTool tool);
    static bool isSelectionTool(CanvasTool tool);

private:
    static void ensureInitialized();
    static QMap<CanvasTool, ToolDefinition> s_registry;
    static QList<CanvasTool> s_primaryTools;
    static QList<CanvasTool> s_allTools;
    static bool s_initialized;
};

} // namespace MolForge
