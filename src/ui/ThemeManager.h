#pragma once

#include <QObject>
#include <QColor>
#include <QFont>
#include <QString>

namespace MolForge {

enum class ThemeMode {
    Light,
    Dark
};

enum class ColorToken {
    SurfaceBase,         // Canvas document / primary paper
    SurfacePanel,        // Sidebars, docks, cards
    SurfaceToolbar,      // Toolbars, menu headers
    SurfaceElevated,     // Popups, tooltips, dialogs
    CanvasWorkspace,     // Work area surrounding the document page
    CanvasPage,          // Document page surface
    CanvasGrid,          // Page grid marks
    BorderSubtle,        // Dividers, inner card borders
    BorderMedium,        // Widget borders, input outlines
    BorderStrong,        // Active focus rings, selected handles
    TextPrimary,         // Main headers, primary labels
    TextSecondary,       // Annotations, units, secondary labels
    TextMuted,           // Placeholders, disabled text
    AccentPrimary,       // Active selection, brand accent, checked tool
    AccentHover,         // Hover state on accent buttons
    AccentSubtle,        // Subtle selection background tint
    ValenceWarning,      // Chemical valency violation, warning pills
    TraceExperimental,   // Experimental spectrum benchmark trace
    TraceCalculated,     // Theoretical / quantum chemical trace
    TracePredicted       // Empirical machine-learning / rule prediction trace
};

struct ThemeTokens {
    QColor surfaceBase;
    QColor surfacePanel;
    QColor surfaceToolbar;
    QColor surfaceElevated;
    QColor canvasWorkspace;
    QColor canvasPage;
    QColor canvasGrid;
    QColor borderSubtle;
    QColor borderMedium;
    QColor borderStrong;
    QColor textPrimary;
    QColor textSecondary;
    QColor textMuted;
    QColor accentPrimary;
    QColor accentHover;
    QColor accentSubtle;
    QColor valenceWarning;
    QColor traceExperimental;
    QColor traceCalculated;
    QColor tracePredicted;

    // Typography
    QFont fontDefault;
    QFont fontMonospace;
    int fontSizeSmall{9};
    int fontSizeBody{11};
    int fontSizeHeader{13};
    int fontSizeTitle{16};

    // Spacing
    int spaceXSmall{4};
    int spaceSmall{8};
    int spaceMedium{12};
    int spaceLarge{16};
    int spaceXLarge{24};
};

class ThemeManager : public QObject {
    Q_OBJECT

public:
    static ThemeManager& instance();

    void applyTheme(ThemeMode mode);
    ThemeMode currentTheme() const { return m_mode; }
    bool isDark() const { return m_mode == ThemeMode::Dark; }

    const ThemeTokens& tokens() const { return m_tokens; }
    QColor color(ColorToken token) const;

    QString generateStyleSheet(ThemeMode mode) const;

signals:
    void themeChanged(ThemeMode mode);

private:
    ThemeManager();
    ~ThemeManager() override = default;
    ThemeManager(const ThemeManager&) = delete;
    ThemeManager& operator=(const ThemeManager&) = delete;

    void updateTokens(ThemeMode mode);

    ThemeMode m_mode{ThemeMode::Light};
    ThemeTokens m_tokens;
};

} // namespace MolForge
