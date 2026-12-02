#pragma once

#include <QDialog>
#include <QPushButton>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QSlider>
#include <QLabel>
#include <QTableWidget>
#include <QMenu>
#include "tlc/TlcPlate.h"

namespace MolForge {

class TlcCanvasWidget : public QWidget {
    Q_OBJECT
public:
    explicit TlcCanvasWidget(QWidget *parent = nullptr);
    void setPlate(const TlcPlate &plate);
    const TlcPlate& plate() const { return m_plate; }
    TlcPlate& plate() { return m_plate; }

    int selectedSpotIndex() const { return m_selectedSpotIdx; }
    void setSelectedSpotIndex(int idx);

signals:
    void plateChanged();
    void spotSelected(int spotIdx);
    void spotMoved(int spotIdx, double newRf);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    TlcPlate m_plate;
    int m_draggedSpotIdx{-1};
    int m_selectedSpotIdx{-1};
    QPointF m_mousePos;
    bool m_isDraggingOrigin{false};
    bool m_isDraggingFront{false};
};

class TlcPlateDialog : public QDialog {
    Q_OBJECT
public:
    explicit TlcPlateDialog(QWidget *parent = nullptr);
    ~TlcPlateDialog() override = default;

    const TlcPlate& plate() const { return m_plateWidget->plate(); }
    TlcPlate& plate() { return m_plateWidget->plate(); }
    TlcCanvasWidget* plateWidget() const { return m_plateWidget; }
    void setVisualization(TlcVisualization vis);

signals:
    void insertTlcPlateRequested(const TlcPlate &plate);

private slots:
    void onAddLane();
    void onRemoveLane();
    void onDuplicateLane();
    void onMoveLaneLeft();
    void onMoveLaneRight();
    void onVisualizationChanged(int index);
    void onStainChanged(int index);
    void onAddSpot();
    void onDeleteSpot();
    void onDuplicateSpot();
    void onSpotSelected(int idx);
    void onSpotPropertiesChanged();
    void onLoadScannedImage();
    void onOverlayOpacityChanged(int val);
    void onInsertClicked();
    void updateComparisonTable();

private:
    TlcCanvasWidget *m_plateWidget{nullptr};

    // Visualization controls
    QComboBox *m_visCombo{nullptr};
    QComboBox *m_stainCombo{nullptr};

    // Lane controls
    QSpinBox *m_currentLaneSpin{nullptr};
    QLineEdit *m_laneLabelEdit{nullptr};

    // Spot editor controls
    QDoubleSpinBox *m_spotRfSpin{nullptr};
    QDoubleSpinBox *m_spotWidthSpin{nullptr};
    QDoubleSpinBox *m_spotHeightSpin{nullptr};
    QComboBox *m_spotShapeCombo{nullptr};
    QComboBox *m_spotColorCombo{nullptr};
    QLineEdit *m_spotSampleEdit{nullptr};
    QPushButton *m_delSpotBtn{nullptr};
    QPushButton *m_dupSpotBtn{nullptr};

    // Scanned Image Overlay
    QPushButton *m_loadPhotoBtn{nullptr};
    QSlider *m_photoOpacitySlider{nullptr};
    QLabel *m_photoOpacityLabel{nullptr};

    // Comparative Analysis Table (Image 4)
    QTableWidget *m_compTable{nullptr};
    QLabel *m_matchSummaryLabel{nullptr};

    void setupUi();
};

} // namespace MolForge
