#include "ThemeManager.h"

#include <QApplication>
#include <QFontDatabase>
#include <QFontInfo>

namespace MolForge {

ThemeManager::ThemeManager() {
    // Standard system font selection avoiding font alias resolution penalties
#if defined(Q_OS_MACOS)
    m_tokens.fontDefault = QFont("-apple-system", 11);
    if (!QFontInfo(m_tokens.fontDefault).exactMatch()) {
        m_tokens.fontDefault = QFont("Helvetica Neue", 11);
    }
    m_tokens.fontMonospace = QFont("SF Mono", 10);
    if (!QFontInfo(m_tokens.fontMonospace).exactMatch()) {
        m_tokens.fontMonospace = QFont("Menlo", 10);
    }
#elif defined(Q_OS_WIN)
    m_tokens.fontDefault = QFont("Segoe UI", 10);
    m_tokens.fontMonospace = QFont("Consolas", 10);
#else
    m_tokens.fontDefault = QFont("Ubuntu", 10);
    if (!QFontInfo(m_tokens.fontDefault).exactMatch()) {
        m_tokens.fontDefault = QFont("Roboto", 10);
    }
    m_tokens.fontMonospace = QFont("Monospace", 10);
#endif

    updateTokens(ThemeMode::Light);
}

ThemeManager& ThemeManager::instance() {
    static ThemeManager mgr;
    return mgr;
}

QColor ThemeManager::color(ColorToken token) const {
    switch (token) {
        case ColorToken::SurfaceBase: return m_tokens.surfaceBase;
        case ColorToken::SurfacePanel: return m_tokens.surfacePanel;
        case ColorToken::SurfaceToolbar: return m_tokens.surfaceToolbar;
        case ColorToken::SurfaceElevated: return m_tokens.surfaceElevated;
        case ColorToken::CanvasWorkspace: return m_tokens.canvasWorkspace;
        case ColorToken::CanvasPage: return m_tokens.canvasPage;
        case ColorToken::CanvasGrid: return m_tokens.canvasGrid;
        case ColorToken::BorderSubtle: return m_tokens.borderSubtle;
        case ColorToken::BorderMedium: return m_tokens.borderMedium;
        case ColorToken::BorderStrong: return m_tokens.borderStrong;
        case ColorToken::TextPrimary: return m_tokens.textPrimary;
        case ColorToken::TextSecondary: return m_tokens.textSecondary;
        case ColorToken::TextMuted: return m_tokens.textMuted;
        case ColorToken::AccentPrimary: return m_tokens.accentPrimary;
        case ColorToken::AccentHover: return m_tokens.accentHover;
        case ColorToken::AccentSubtle: return m_tokens.accentSubtle;
        case ColorToken::ValenceWarning: return m_tokens.valenceWarning;
        case ColorToken::TraceExperimental: return m_tokens.traceExperimental;
        case ColorToken::TraceCalculated: return m_tokens.traceCalculated;
        case ColorToken::TracePredicted: return m_tokens.tracePredicted;
    }
    return m_tokens.textPrimary;
}

void ThemeManager::updateTokens(ThemeMode mode) {
    m_mode = mode;
    if (mode == ThemeMode::Light) {
        m_tokens.surfaceBase = QColor(0xff, 0xff, 0xff);        // Crisp scientific white paper
        m_tokens.surfacePanel = QColor(0xf8, 0xf9, 0xfa);       // Side docks & panels
        m_tokens.surfaceToolbar = QColor(0xf0, 0xf2, 0xf5);     // Top command bars
        m_tokens.surfaceElevated = QColor(0xff, 0xff, 0xff);    // Menus & floating dialogs
        m_tokens.canvasWorkspace = QColor(0xe4, 0xe7, 0xeb);
        m_tokens.canvasPage = QColor(0xff, 0xff, 0xff);
        m_tokens.canvasGrid = QColor(0xe5, 0xe7, 0xeb);
        m_tokens.borderSubtle = QColor(0xe5, 0xe7, 0xeb);       // Inner table/form dividers
        m_tokens.borderMedium = QColor(0xd1, 0xd5, 0xdb);       // Outlines & input fields
        m_tokens.borderStrong = QColor(0x00, 0x66, 0xcc);       // Active focus outlines
        m_tokens.textPrimary = QColor(0x11, 0x18, 0x27);        // Primary typography
        m_tokens.textSecondary = QColor(0x4b, 0x55, 0x63);      // Unit labels & captions
        m_tokens.textMuted = QColor(0x9c, 0xa3, 0xaf);          // Disabled & placeholder
        m_tokens.accentPrimary = QColor(0x00, 0x66, 0xcc);      // Royal scientific blue
        m_tokens.accentHover = QColor(0x00, 0x52, 0xa3);        // Darker blue on hover
        m_tokens.accentSubtle = QColor(0xe6, 0xf0, 0xfa);       // Translucent selection wash
        m_tokens.valenceWarning = QColor(0xdc, 0x26, 0x26);     // Chemical valency error red
        m_tokens.traceExperimental = QColor(0xdc, 0x26, 0x26);  // Experimental benchmark red
        m_tokens.traceCalculated = QColor(0x02, 0x84, 0xc7);    // Quantum calculation blue
        m_tokens.tracePredicted = QColor(0x16, 0xa3, 0x4a);     // Empirical prediction green
    } else {
        m_tokens.surfaceBase = QColor(0x18, 0x18, 0x1b);        // Dark canvas drafting slate
        m_tokens.surfacePanel = QColor(0x20, 0x20, 0x24);       // Dark panels
        m_tokens.surfaceToolbar = QColor(0x1a, 0x1a, 0x1e);     // Dark command bars
        m_tokens.surfaceElevated = QColor(0x27, 0x27, 0x2a);    // Dark dialogs & popups
        m_tokens.canvasWorkspace = QColor(0x11, 0x13, 0x18);
        m_tokens.canvasPage = QColor(0xff, 0xff, 0xff);
        m_tokens.canvasGrid = QColor(0xe5, 0xe7, 0xeb);
        m_tokens.borderSubtle = QColor(0x2e, 0x2e, 0x33);       // Subtle borders
        m_tokens.borderMedium = QColor(0x3f, 0x3f, 0x46);       // Widget outlines
        m_tokens.borderStrong = QColor(0x38, 0xbd, 0xf8);       // Sky blue active focus
        m_tokens.textPrimary = QColor(0xf4, 0xf4, 0xf5);        // High-contrast text
        m_tokens.textSecondary = QColor(0xa1, 0xa1, 0xaa);      // Secondary annotations
        m_tokens.textMuted = QColor(0x71, 0x71, 0x7a);          // Muted text
        m_tokens.accentPrimary = QColor(0x00, 0x78, 0xd4);      // Vibrant electric blue
        m_tokens.accentHover = QColor(0x10, 0x6e, 0xbe);        // Active blue hover
        m_tokens.accentSubtle = QColor(0x1e, 0x29, 0x3b);       // Subtle slate selection wash
        m_tokens.valenceWarning = QColor(0xef, 0x44, 0x44);     // Vibrant warning red
        m_tokens.traceExperimental = QColor(0xf8, 0x71, 0x71);  // Reference red
        m_tokens.traceCalculated = QColor(0x38, 0xbd, 0xf8);    // Calculated cyan
        m_tokens.tracePredicted = QColor(0x4a, 0xde, 0x80);     // Predicted emerald
    }
}

QString ThemeManager::generateStyleSheet(ThemeMode mode) const {
    const bool dark = (mode == ThemeMode::Dark);

    const QString bgMain = dark ? "#18181b" : "#ffffff";
    const QString bgPanel = dark ? "#202024" : "#f8f9fa";
    const QString bgToolbar = dark ? "#1a1a1e" : "#f0f2f5";
    const QString bgElevated = dark ? "#27272a" : "#ffffff";
    const QString bgHover = dark ? "#2f2f35" : "#e9ecef";
    const QString bgInput = dark ? "#25252a" : "#ffffff";
    const QString fgText = dark ? "#f4f4f6" : "#1a1d20";
    const QString fgSec = dark ? "#9ca3af" : "#4b5563";
    const QString fgMuted = dark ? "#6b7280" : "#9ca3af";
    const QString borderSubtle = dark ? "#2d2d33" : "#e5e7eb";
    const QString borderMed = dark ? "#3e3e46" : "#d1d5db";
    const QString accent = dark ? "#0078d4" : "#0066cc";
    const QString accentHover = dark ? "#106ebe" : "#0052a3";
    const QString accentSubtle = dark ? "#1e293b" : "#e6f0fa";

    return QString(
        // Window & Dialog Bases
        "QMainWindow, QDialog { background-color: %1; color: %2; font-size: 11px; }\n"

        // Menu Bar & Menus
        "QMenuBar { background-color: %3; color: %2; border-bottom: 1px solid %4; padding: 2px 4px; }\n"
        "QMenuBar::item { background: transparent; padding: 4px 8px; border-radius: 3px; }\n"
        "QMenuBar::item:selected { background-color: %5; color: %6; }\n"
        "QMenu { background-color: %7; color: %2; border: 1px solid %8; border-radius: 4px; padding: 4px; }\n"
        "QMenu::item { padding: 5px 24px 5px 20px; border-radius: 3px; font-size: 11px; }\n"
        "QMenu::item:selected { background-color: %6; color: #ffffff; }\n"
        "QMenu::item:disabled { color: %9; }\n"
        "QMenu::separator { height: 1px; background: %4; margin: 4px 6px; }\n"

        // ToolBars & ToolButtons
        "QToolBar { background-color: %3; border: none; border-bottom: 1px solid %4; spacing: 4px; padding: 3px 6px; }\n"
        "QToolBar::separator { width: 1px; background: %4; margin: 4px 5px; }\n"
        "QToolButton { background-color: transparent; color: %2; border: 1px solid transparent; border-radius: 4px; padding: 4px; margin: 1px; font-weight: 500; font-size: 11px; }\n"
        "QToolButton:hover { background-color: %5; border-color: %8; }\n"
        "QToolButton:pressed { background-color: %10; border-color: %6; }\n"
        "QToolButton:checked { background-color: %10; border: 1px solid %6; color: %6; font-weight: bold; }\n"

        // Tab Widget & Bar
        "QTabWidget::pane { border: 1px solid %4; background-color: %11; top: -1px; }\n"
        "QTabBar::tab { background-color: %3; color: %12; border: 1px solid transparent; border-bottom: none; border-top-left-radius: 5px; border-top-right-radius: 5px; padding: 7px 14px; margin-right: 3px; font-weight: 500; font-size: 11px; }\n"
        "QTabBar::tab:hover { background-color: %5; color: %2; }\n"
        "QTabBar::tab:selected { background-color: %11; color: %2; font-weight: bold; border-top: 2px solid %6; border-bottom: 1px solid %11; }\n"
        "QTabBar::close-button { subcontrol-position: right; margin-left: 4px; }\n"

        // Dock Widgets
        "QDockWidget { titlebar-close-icon: url(); titlebar-normal-icon: url(); font-weight: bold; font-size: 11px; }\n"
        "QDockWidget::title { background-color: %3; color: %2; padding: 6px 8px; border-bottom: 1px solid %4; font-weight: bold; font-size: 11px; }\n"
        "QWidget#ChemicalPropertiesContent, QWidget#ChemicalPropertiesScrollContent, QWidget#AnalysisContent { background-color: %11; color: %2; }\n"
        "QDockWidget#ChemicalPropertiesWindow QScrollArea { background-color: %11; border: 1px solid %4; }\n"
        "QDockWidget#ChemicalPropertiesWindow QLabel, QDockWidget#AnalysisWindow QLabel { color: %2; background-color: transparent; }\n"
        "QDockWidget#ChemicalPropertiesWindow QCheckBox, QDockWidget#AnalysisWindow QCheckBox { color: %2; background-color: transparent; }\n"

        // Push Buttons
        "QPushButton { background-color: %5; color: %2; border: 1px solid %8; border-radius: 3px; padding: 5px 12px; font-weight: 500; font-size: 11px; min-height: 18px; }\n"
        "QPushButton:hover { background-color: %10; border-color: %6; }\n"
        "QPushButton:pressed { background-color: %6; color: #ffffff; }\n"
        "QPushButton:disabled { color: %9; background-color: transparent; border-color: %4; }\n"
        "QPushButton:default { background-color: %6; color: #ffffff; border-color: %13; font-weight: bold; }\n"
        "QPushButton:default:hover { background-color: %13; }\n"

        // Input Fields & Combos
        "QLineEdit, QTextEdit, QComboBox, QSpinBox, QDoubleSpinBox, QFontComboBox { background-color: %14; color: %2; border: 1px solid %8; border-radius: 3px; padding: 3px 6px; font-size: 11px; min-height: 18px; selection-background-color: %6; }\n"
        "QLineEdit:focus, QTextEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus { border: 1px solid %6; }\n"
        "QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: top right; width: 18px; border-left: 1px solid %4; }\n"

        // Group Boxes
        "QGroupBox { font-weight: bold; font-size: 11px; border: 1px solid %4; border-radius: 4px; margin-top: 8px; padding-top: 10px; background-color: %11; }\n"
        "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 8px; padding: 0 4px; color: %6; }\n"

        // Data Tables & Lists
        "QTableWidget, QListWidget, QTreeWidget { background-color: %14; color: %2; border: 1px solid %4; border-radius: 3px; gridline-color: %4; alternate-background-color: %3; font-size: 11px; selection-background-color: %10; selection-color: %2; }\n"
        "QHeaderView::section { background-color: %3; color: %12; border: none; border-right: 1px solid %4; border-bottom: 1px solid %4; padding: 4px 6px; font-weight: bold; font-size: 10px; }\n"

        // CheckBoxes & RadioButtons
        "QCheckBox, QRadioButton { color: %2; spacing: 6px; font-size: 11px; }\n"
        "QCheckBox::indicator, QRadioButton::indicator { width: 14px; height: 14px; border: 1px solid %8; border-radius: 2px; background-color: %14; }\n"
        "QCheckBox::indicator:checked { background-color: %6; border-color: %6; }\n"

        // Scrollbars
        "QScrollBar:vertical { background: %3; width: 10px; margin: 0; border: none; }\n"
        "QScrollBar::handle:vertical { background: %8; min-height: 20px; border-radius: 4px; margin: 2px; }\n"
        "QScrollBar::handle:vertical:hover { background: %12; }\n"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }\n"
        "QScrollBar:horizontal { background: %3; height: 10px; margin: 0; border: none; }\n"
        "QScrollBar::handle:horizontal { background: %8; min-width: 20px; border-radius: 4px; margin: 2px; }\n"
        "QScrollBar::handle:horizontal:hover { background: %12; }\n"
        "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }\n"

        // Sliders
        "QSlider::groove:horizontal { height: 4px; background: %4; border-radius: 2px; }\n"
        "QSlider::sub-page:horizontal { background: %6; border-radius: 2px; }\n"
        "QSlider::handle:horizontal { background: %11; border: 1px solid %8; width: 14px; height: 14px; margin: -5px 0; border-radius: 7px; }\n"
        "QSlider::handle:horizontal:hover { border-color: %6; background: %10; }\n"

        // Status Bar
        "QStatusBar { background-color: %3; color: %12; border-top: 1px solid %4; min-height: 22px; font-size: 11px; }\n"
        "QStatusBar::item { border: none; }\n"

        // ToolTips
        "QToolTip { background-color: %7; color: %2; border: 1px solid %8; border-radius: 3px; padding: 4px 8px; font-size: 11px; }\n"
    )
    .arg(bgMain)          // %1
    .arg(fgText)          // %2
    .arg(bgToolbar)       // %3
    .arg(borderSubtle)    // %4
    .arg(bgHover)         // %5
    .arg(accent)          // %6
    .arg(bgElevated)      // %7
    .arg(borderMed)       // %8
    .arg(fgMuted)         // %9
    .arg(accentSubtle)    // %10
    .arg(bgPanel)         // %11
    .arg(fgSec)           // %12
    .arg(accentHover)     // %13
    .arg(bgInput);        // %14
}

void ThemeManager::applyTheme(ThemeMode mode) {
    updateTokens(mode);

    if (qApp) {
        qApp->setFont(m_tokens.fontDefault);
        qApp->setStyleSheet(generateStyleSheet(mode));
    }

    emit themeChanged(mode);
}

} // namespace MolForge
