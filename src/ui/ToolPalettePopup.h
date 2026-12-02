#pragma once

#include <QWidget>
#include <QFrame>
#include <QDialog>
#include <QToolButton>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QButtonGroup>
#include <QMouseEvent>
#include <QContextMenuEvent>
#include <QTimer>
#include <QMap>
#include <QList>
#include <QString>
#include <QCloseEvent>
#include "canvas/ChemCanvas.h"
#include "ChemDrawIcons.h"

namespace MolForge {

struct PaletteToolItem {
    CanvasTool tool;
    QString tooltip;
    int row;
    int col;
};

class ChemDrawExpandablePalette;

class FloatingPaletteDialog : public QDialog {
    Q_OBJECT
public:
    explicit FloatingPaletteDialog(const QString &title, ChemDrawExpandablePalette *palette, QWidget *parent = nullptr);
    void setGridWidget(QWidget *widget);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    ChemDrawExpandablePalette *m_palette;
    QVBoxLayout *m_layout;
};

class ChemDrawExpandablePalette : public QWidget {
    Q_OBJECT
public:
    explicit ChemDrawExpandablePalette(const QString &title, QWidget *parent = nullptr);
    ~ChemDrawExpandablePalette() override;

    void addTool(CanvasTool tool, const QString &tooltip, int row, int col);
    void setActiveTool(CanvasTool tool);
    CanvasTool activeTool() const { return m_activeTool; }
    QString toolTooltip(CanvasTool tool) const;
    QString title() const { return m_title; }
    const QList<PaletteToolItem>& items() const { return m_items; }

    void showAsPopup(const QPoint &globalPos);
    void tearOffToFloating();
    void closeFloating();
    bool isTornOff() const { return m_isTornOff; }
    FloatingPaletteDialog *floatingWindow() const { return m_floatingDialog; }

signals:
    void toolSelected(CanvasTool tool);
    void tornOffChanged(bool isTornOff);

private:
    QString m_title;
    CanvasTool m_activeTool{CanvasTool::BondSingle};
    QList<PaletteToolItem> m_items;
    QMap<CanvasTool, QToolButton*> m_toolButtons;
    QButtonGroup *m_btnGroup{nullptr};

    QFrame *m_popupFrame{nullptr};
    QVBoxLayout *m_popupLayout{nullptr};
    FloatingPaletteDialog *m_floatingDialog{nullptr};
    QWidget *m_gridContainer{nullptr};
    QGridLayout *m_gridLayout{nullptr};
    bool m_isTornOff{false};

    void setupUi();
    void refreshTheme();
    void onButtonClicked(CanvasTool tool);

    friend class FloatingPaletteDialog;
};

class ChemDrawToolButton : public QToolButton {
    Q_OBJECT
public:
    explicit ChemDrawToolButton(CanvasTool defaultTool, const QString &defaultTooltip,
                                bool hasFlyout = false,
                                ChemDrawExpandablePalette *palette = nullptr,
                                QWidget *parent = nullptr);

    CanvasTool currentTool() const { return m_currentTool; }
    void setCurrentTool(CanvasTool tool, const QString &tooltip = QString());
    ChemDrawExpandablePalette *palette() const { return m_palette; }

signals:
    void toolTriggered(CanvasTool tool);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    CanvasTool m_defaultTool;
    CanvasTool m_currentTool;
    bool m_hasFlyout{false};
    ChemDrawExpandablePalette *m_palette{nullptr};
    QTimer *m_holdTimer{nullptr};
    bool m_heldFired{false};

    void showPalette();
};

} // namespace MolForge
