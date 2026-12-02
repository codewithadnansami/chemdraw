#include "ToolPalettePopup.h"
#include <QApplication>
#include <QCursor>
#include <QScreen>
#include <QPushButton>
#include <algorithm>
#include "ui/ThemeManager.h"

namespace MolForge {

namespace {

QString paletteButtonStyle() {
    const ThemeManager &theme = ThemeManager::instance();
    const QString text = theme.color(ColorToken::TextPrimary).name();
    const QString hover = theme.color(ColorToken::AccentSubtle).name();
    const QString border = theme.color(ColorToken::BorderMedium).name();
    const QString accent = theme.color(ColorToken::AccentPrimary).name();
    return QString(
        "QToolButton { color: %1; background: transparent; border: 1px solid transparent; border-radius: 3px; padding: 1px; }"
        "QToolButton:hover { background-color: %2; border-color: %3; }"
        "QToolButton:checked { background-color: %2; border: 1px solid %4; }"
        "QToolButton:pressed { background-color: %4; color: white; border: 1px solid %4; }")
        .arg(text, hover, border, accent);
}

QString paletteWindowStyle() {
    const ThemeManager &theme = ThemeManager::instance();
    return QString("QDialog { background-color: %1; color: %2; border: 1px solid %3; }")
        .arg(theme.color(ColorToken::SurfaceElevated).name(),
             theme.color(ColorToken::TextPrimary).name(),
             theme.color(ColorToken::BorderMedium).name());
}

}

// -----------------------------------------------------------------------------
// FloatingPaletteDialog Implementation
// -----------------------------------------------------------------------------
FloatingPaletteDialog::FloatingPaletteDialog(const QString &title, ChemDrawExpandablePalette *palette, QWidget *parent)
    : QDialog(parent, Qt::Tool | Qt::WindowTitleHint | Qt::WindowCloseButtonHint | Qt::CustomizeWindowHint),
      m_palette(palette)
{
    setWindowTitle(title);
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(3, 3, 3, 3);
    m_layout->setSpacing(0);
    auto applyTheme = [this] { setStyleSheet(paletteWindowStyle()); };
    applyTheme();
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, applyTheme);
}

void FloatingPaletteDialog::setGridWidget(QWidget *widget) {
    if (widget) {
        m_layout->addWidget(widget);
    }
}

void FloatingPaletteDialog::closeEvent(QCloseEvent *event) {
    if (m_palette) {
        m_palette->closeFloating();
    }
    event->accept();
}

// -----------------------------------------------------------------------------
// ChemDrawExpandablePalette Implementation
// -----------------------------------------------------------------------------
ChemDrawExpandablePalette::ChemDrawExpandablePalette(const QString &title, QWidget *parent)
    : QWidget(parent), m_title(title)
{
    setupUi();
}

ChemDrawExpandablePalette::~ChemDrawExpandablePalette() {
    if (m_floatingDialog) {
        delete m_floatingDialog;
        m_floatingDialog = nullptr;
    }
    if (m_popupFrame) {
        delete m_popupFrame;
        m_popupFrame = nullptr;
    }
}

void ChemDrawExpandablePalette::setupUi() {
    // 1. Popup Frame (Qt::Popup | Qt::FramelessWindowHint)
    m_popupFrame = new QFrame(nullptr, Qt::Popup | Qt::FramelessWindowHint);
    m_popupFrame->setObjectName("PalettePopupFrame");
    m_popupLayout = new QVBoxLayout(m_popupFrame);
    m_popupLayout->setContentsMargins(4, 3, 4, 4);
    m_popupLayout->setSpacing(3);

    // Header bar with palette title & Tear-Off button
    auto *headerWidget = new QWidget(m_popupFrame);
    auto *headerLayout = new QHBoxLayout(headerWidget);
    headerLayout->setContentsMargins(2, 0, 2, 0);
    headerLayout->setSpacing(4);

    auto *titleLbl = new QLabel(m_title, headerWidget);
    QFont f = titleLbl->font();
    f.setPointSize(9);
    f.setBold(true);
    titleLbl->setFont(f);
    headerLayout->addWidget(titleLbl);
    headerLayout->addStretch();

    auto *tearOffBtn = new QToolButton(headerWidget);
    tearOffBtn->setText("⧉ Tear Off");
    tearOffBtn->setObjectName("paletteTearOffButton");
    tearOffBtn->setToolTip("Tear off palette into a floating window that stays open");
    connect(tearOffBtn, &QToolButton::clicked, this, &ChemDrawExpandablePalette::tearOffToFloating);
    headerLayout->addWidget(tearOffBtn);

    m_popupLayout->addWidget(headerWidget);

    // Grid Container
    m_gridContainer = new QWidget(m_popupFrame);
    m_gridLayout = new QGridLayout(m_gridContainer);
    m_gridLayout->setContentsMargins(2, 2, 2, 2);
    m_gridLayout->setSpacing(2);

    m_btnGroup = new QButtonGroup(this);
    m_btnGroup->setExclusive(true);

    m_popupLayout->addWidget(m_gridContainer);

    connect(&ThemeManager::instance(), &ThemeManager::themeChanged,
            this, &ChemDrawExpandablePalette::refreshTheme);
    refreshTheme();
}

void ChemDrawExpandablePalette::refreshTheme() {
    const ThemeManager &theme = ThemeManager::instance();
    const QString background = theme.color(ColorToken::SurfaceElevated).name();
    const QString text = theme.color(ColorToken::TextPrimary).name();
    const QString border = theme.color(ColorToken::BorderMedium).name();
    const QString accent = theme.color(ColorToken::AccentPrimary).name();
    const QString hover = theme.color(ColorToken::AccentSubtle).name();
    m_popupFrame->setStyleSheet(QString(
        "QFrame#PalettePopupFrame { background-color: %1; color: %2; border: 1px solid %3; border-radius: 4px; }"
        "QFrame#PalettePopupFrame QLabel { color: %2; }"
        "QFrame#PalettePopupFrame QToolButton#paletteTearOffButton { color: %2; background: %1; border: 1px solid %3; border-radius: 3px; padding: 3px 6px; }"
        "QFrame#PalettePopupFrame QToolButton#paletteTearOffButton:hover { background: %4; border-color: %5; }")
        .arg(background, text, border, hover, accent));
    for (QToolButton *button : m_toolButtons) {
        button->setStyleSheet(paletteButtonStyle());
    }
}

void ChemDrawExpandablePalette::addTool(CanvasTool tool, const QString &tooltip, int row, int col) {
    PaletteToolItem item;
    item.tool = tool;
    item.tooltip = tooltip;
    item.row = row;
    item.col = col;
    m_items.append(item);

    auto *btn = new QToolButton(m_gridContainer);
    btn->setObjectName(QStringLiteral("paletteTool_%1").arg(static_cast<int>(tool)));
    btn->setIcon(ChemDrawIcons::getToolIcon(tool, false));
    btn->setIconSize(QSize(22, 22));
    btn->setToolTip(tooltip);
    btn->setCheckable(true);
    btn->setFixedSize(28, 28);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setStyleSheet(paletteButtonStyle());

    m_btnGroup->addButton(btn, static_cast<int>(tool));
    m_toolButtons[tool] = btn;
    m_gridLayout->addWidget(btn, row, col);

    connect(btn, &QToolButton::clicked, this, [this, tool] {
        onButtonClicked(tool);
    });
}

void ChemDrawExpandablePalette::setActiveTool(CanvasTool tool) {
    m_activeTool = tool;
    if (m_toolButtons.contains(tool)) {
        m_toolButtons[tool]->setChecked(true);
    }
}

QString ChemDrawExpandablePalette::toolTooltip(CanvasTool tool) const {
    for (const auto &item : m_items) {
        if (item.tool == tool) return item.tooltip;
    }
    return QString();
}

void ChemDrawExpandablePalette::onButtonClicked(CanvasTool tool) {
    m_activeTool = tool;
    setActiveTool(tool);
    emit toolSelected(tool);

    if (!m_isTornOff && m_popupFrame) {
        m_popupFrame->hide();
    }
}

void ChemDrawExpandablePalette::showAsPopup(const QPoint &globalPos) {
    if (m_isTornOff && m_floatingDialog) {
        m_floatingDialog->raise();
        m_floatingDialog->activateWindow();
        return;
    }

    if (!m_popupFrame) return;

    // Check bounds against screen
    QScreen *screen = QApplication::screenAt(globalPos);
    QRect screenGeom = screen ? screen->availableGeometry() : QRect(0, 0, 1920, 1080);

    m_popupFrame->adjustSize();
    QPoint pos = globalPos;
    if (pos.x() + m_popupFrame->width() > screenGeom.right()) {
        pos.setX(screenGeom.right() - m_popupFrame->width() - 5);
    }
    if (pos.y() + m_popupFrame->height() > screenGeom.bottom()) {
        pos.setY(screenGeom.bottom() - m_popupFrame->height() - 5);
    }

    m_popupFrame->move(pos);
    m_popupFrame->show();
    m_popupFrame->raise();
}

void ChemDrawExpandablePalette::tearOffToFloating() {
    if (!m_floatingDialog) {
        m_floatingDialog = new FloatingPaletteDialog(m_title, this, parentWidget());
    }
    if (m_isTornOff) {
        m_floatingDialog->show();
        m_floatingDialog->raise();
        m_floatingDialog->activateWindow();
        return;
    }

    if (m_popupFrame) m_popupFrame->hide();

    m_gridContainer->setParent(m_floatingDialog);
    m_floatingDialog->setGridWidget(m_gridContainer);
    m_floatingDialog->adjustSize();

    QPoint desiredPos = QCursor::pos() + QPoint(12, 12);
    QScreen *screen = QApplication::screenAt(desiredPos);
    if (!screen) screen = QApplication::primaryScreen();
    if (screen) {
        const QRect available = screen->availableGeometry();
        const QSize size = m_floatingDialog->sizeHint();
        desiredPos.setX(std::clamp(desiredPos.x(), available.left(),
                                   std::max(available.left(), available.right() - size.width() + 1)));
        desiredPos.setY(std::clamp(desiredPos.y(), available.top(),
                                   std::max(available.top(), available.bottom() - size.height() + 1)));
    }
    m_floatingDialog->move(desiredPos);
    m_floatingDialog->show();
    m_floatingDialog->raise();
    m_floatingDialog->activateWindow();

    m_isTornOff = true;
    emit tornOffChanged(true);
}

void ChemDrawExpandablePalette::closeFloating() {
    if (m_floatingDialog) m_floatingDialog->hide();
    m_isTornOff = false;
    if (m_popupLayout && m_gridContainer) {
        m_gridContainer->setParent(m_popupFrame);
        m_popupLayout->addWidget(m_gridContainer);
        m_popupFrame->adjustSize();
    }
    emit tornOffChanged(false);
}

// -----------------------------------------------------------------------------
// ChemDrawToolButton Implementation
// -----------------------------------------------------------------------------
ChemDrawToolButton::ChemDrawToolButton(CanvasTool defaultTool, const QString &defaultTooltip,
                                       bool hasFlyout,
                                       ChemDrawExpandablePalette *palette,
                                       QWidget *parent)
    : QToolButton(parent),
      m_defaultTool(defaultTool),
      m_currentTool(defaultTool),
      m_hasFlyout(hasFlyout),
      m_palette(palette)
{
    setIcon(ChemDrawIcons::getToolIcon(defaultTool, hasFlyout));
    setIconSize(QSize(22, 22));
    setToolTip(defaultTooltip);
    setCheckable(true);
    setFixedSize(28, 28);
    setCursor(Qt::PointingHandCursor);
    if (m_palette) {
        m_holdTimer = new QTimer(this);
        m_holdTimer->setSingleShot(true);
        connect(m_holdTimer, &QTimer::timeout, this, [this] {
            m_heldFired = true;
            showPalette();
        });

        connect(m_palette, &ChemDrawExpandablePalette::toolSelected, this, [this](CanvasTool tool) {
            setCurrentTool(tool, m_palette->toolTooltip(tool));
            emit toolTriggered(tool);
        });
    }

    connect(this, &QToolButton::clicked, this, [this] {
        if (!m_heldFired) {
            emit toolTriggered(m_currentTool);
        }
        m_heldFired = false;
    });
}

void ChemDrawToolButton::setCurrentTool(CanvasTool tool, const QString &tooltip) {
    m_currentTool = tool;
    setIcon(ChemDrawIcons::getToolIcon(tool, m_hasFlyout));
    if (!tooltip.isEmpty()) {
        setToolTip(tooltip);
    }
    if (m_palette) {
        m_palette->setActiveTool(tool);
    }
    setChecked(true);
}

void ChemDrawToolButton::showPalette() {
    if (!m_palette) return;
    QPoint pt = mapToGlobal(QPoint(width() + 2, 0));
    m_palette->showAsPopup(pt);
}

void ChemDrawToolButton::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        m_heldFired = false;
        // If click is in bottom-right corner where flyout triangle is, open immediately!
        if (m_hasFlyout && m_palette && event->pos().x() > width() - 9 && event->pos().y() > height() - 9) {
            showPalette();
            event->accept();
            return;
        }

        if (m_palette && m_holdTimer) {
            m_holdTimer->start(250); // 250ms press-and-hold
        }
    }
    QToolButton::mousePressEvent(event);
}

void ChemDrawToolButton::mouseReleaseEvent(QMouseEvent *event) {
    if (m_holdTimer && m_holdTimer->isActive()) {
        m_holdTimer->stop();
    }
    QToolButton::mouseReleaseEvent(event);
}

void ChemDrawToolButton::contextMenuEvent(QContextMenuEvent *event) {
    if (m_palette) {
        showPalette();
        event->accept();
        return;
    }
    QToolButton::contextMenuEvent(event);
}

} // namespace MolForge
