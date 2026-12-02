#pragma once

#include <QDialog>
#include <QTextEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QPushButton>
#include <QTabBar>
#include <QScrollArea>
#include <QLabel>
#include "biopolymers/BiopolymerEngine.h"
#include "canvas/ChemCanvas.h"

namespace MolForge {

class HelmBeadCanvas : public QWidget {
    Q_OBJECT
public:
    explicit HelmBeadCanvas(QWidget *parent = nullptr);
    void setGraph(const BiopolymerGraph &graph);
    const BiopolymerGraph& graph() const { return m_graph; }
    void setZoom(double z) { m_zoom = z; update(); }
    double zoom() const { return m_zoom; }

protected:
    void paintEvent(QPaintEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    BiopolymerGraph m_graph;
    double m_zoom{1.0};
};

class HelmEditorDialog : public QDialog {
    Q_OBJECT
public:
    explicit HelmEditorDialog(ChemCanvas *canvas, QWidget *parent = nullptr);

    BiopolymerGraph currentGraph() const { return m_previewCanvas->graph(); }

private slots:
    void onSequenceChanged();
    void onInsertMonomerSequence();
    void onInsertChemicalStructure();
    void onClear();
    void onQuickMonomerClicked(const QString &code);

private:
    void setupUi();

    ChemCanvas *m_canvas{nullptr};
    QTabBar *m_categoryBar{nullptr};
    QTabBar *m_viewTabBar{nullptr};
    QTextEdit *m_sequenceEdit{nullptr};
    QComboBox *m_sequenceTypeCombo{nullptr};
    QCheckBox *m_compStrandCheck{nullptr};
    QWidget *m_paletteWidget{nullptr};
    HelmBeadCanvas *m_previewCanvas{nullptr};
    QLabel *m_statusLabel{nullptr};
};

} // namespace MolForge
