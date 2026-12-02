#pragma once

#include <QDialog>
#include <QTabWidget>
#include <QComboBox>
#include <QSlider>
#include <QSpinBox>
#include <QCheckBox>
#include <QLabel>
#include <QPushButton>
#include <QColorDialog>
#include "orbitals/OrbitalEngine.h"
#include "model/GraphicObject.h"

namespace MolForge {

class OrbitalPreviewWidget : public QWidget {
    Q_OBJECT
public:
    explicit OrbitalPreviewWidget(QWidget *parent = nullptr);

    void setOrbital(OrbitalType type, double size, double angle,
                    const QColor &posColor, const QColor &negColor,
                    bool nodalPlane, bool glossy3D);
    void setCombination(const BondingCombination &combo);
    void setAllCombinations(const QList<BondingCombination> &combos);
    void setMODiagram(const MolecularOrbitalDiagram &diag);
    void set3DRotation(double pitch, double yaw);

    enum class PreviewMode {
        SingleOrbital,
        CombinationScheme,
        AllCombinations,
        MODiagram,
        Orbital3D
    };
    void setMode(PreviewMode mode) { m_mode = mode; update(); }

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private:
    PreviewMode m_mode{PreviewMode::SingleOrbital};
    OrbitalType m_type{OrbitalType::P};
    double m_size{40.0};
    double m_angle{0.0};
    QColor m_posColor{QColor(0x34, 0x98, 0xdb)};
    QColor m_negColor{QColor(0xf3, 0x9c, 0x12)};
    bool m_nodalPlane{true};
    bool m_glossy3D{true};

    BondingCombination m_combo;
    QList<BondingCombination> m_allCombos;
    MolecularOrbitalDiagram m_diag;

    // 3D interaction
    double m_pitch{20.0};
    double m_yaw{30.0};
    QPoint m_lastMousePos;
};

class OrbitalStudioDialog : public QDialog {
    Q_OBJECT
public:
    explicit OrbitalStudioDialog(QWidget *parent = nullptr);
    ~OrbitalStudioDialog() override = default;

signals:
    void insertGraphicObjectRequested(const GraphicObject &obj);

private slots:
    void onTabChanged(int index);
    void onOrbitalTypeChanged(int index);
    void onSizeChanged(int val);
    void onAngleChanged(int val);
    void onColorPickPos();
    void onColorPickNeg();
    void onComboSelected(int index);
    void onMODiagramSelected(int index);
    void onInsertCurrentOrbital();
    void onInsertBondingScheme();
    void onInsertMODiagram();

private:
    QTabWidget *m_tabs{nullptr};

    // Tab 1: Atomic & Hybrid Orbitals
    OrbitalPreviewWidget *m_atomicPreview{nullptr};
    QComboBox *m_typeCombo{nullptr};
    QSlider *m_sizeSlider{nullptr};
    QSlider *m_angleSlider{nullptr};
    QPushButton *m_posColorBtn{nullptr};
    QPushButton *m_negColorBtn{nullptr};
    QCheckBox *m_nodalCheck{nullptr};
    QCheckBox *m_glossyCheck{nullptr};
    QLabel *m_descLabel{nullptr};

    // Tab 2: Bonding Combinations (Image 2 Parity)
    OrbitalPreviewWidget *m_comboPreview{nullptr};
    QComboBox *m_comboSelect{nullptr};
    QLabel *m_comboDescLabel{nullptr};

    // Tab 3: MO Diagrams
    OrbitalPreviewWidget *m_moPreview{nullptr};
    QComboBox *m_moSelect{nullptr};
    QLabel *m_moSummaryLabel{nullptr};

    // Tab 4: 3D Visualization
    OrbitalPreviewWidget *m_3dPreview{nullptr};
    QSlider *m_isoSlider{nullptr};

    QColor m_currentPosColor{QColor(0x34, 0x98, 0xdb)};
    QColor m_currentNegColor{QColor(0xf3, 0x9c, 0x12)};

    void setupUi();
    void updateAtomicPreview();
};

} // namespace MolForge
