#include "dialogs/OrbitalStudioDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QColorDialog>
#include <cmath>

namespace MolForge {

OrbitalPreviewWidget::OrbitalPreviewWidget(QWidget *parent)
    : QWidget(parent) {
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(420, 320);
    setMouseTracking(true);
}

void OrbitalPreviewWidget::setOrbital(OrbitalType type, double size, double angle,
                                      const QColor &posColor, const QColor &negColor,
                                      bool nodalPlane, bool glossy3D) {
    m_type = type;
    m_size = size;
    m_angle = angle;
    m_posColor = posColor;
    m_negColor = negColor;
    m_nodalPlane = nodalPlane;
    m_glossy3D = glossy3D;
    update();
}

void OrbitalPreviewWidget::setCombination(const BondingCombination &combo) {
    m_combo = combo;
    update();
}

void OrbitalPreviewWidget::setAllCombinations(const QList<BondingCombination> &combos) {
    m_allCombos = combos;
    update();
}

void OrbitalPreviewWidget::setMODiagram(const MolecularOrbitalDiagram &diag) {
    m_diag = diag;
    update();
}

void OrbitalPreviewWidget::set3DRotation(double pitch, double yaw) {
    m_pitch = pitch;
    m_yaw = yaw;
    update();
}

void OrbitalPreviewWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        m_lastMousePos = event->pos();
    }
}

void OrbitalPreviewWidget::mouseMoveEvent(QMouseEvent *event) {
    if (event->buttons() & Qt::LeftButton) {
        QPoint delta = event->pos() - m_lastMousePos;
        m_lastMousePos = event->pos();
        m_yaw += delta.x() * 0.6;
        m_pitch = std::clamp(m_pitch + delta.y() * 0.6, -85.0, 85.0);
        update();
    }
}

void OrbitalPreviewWidget::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // Clean background
    painter.fillRect(rect(), QColor(0xfb, 0xfc, 0xfd));

    if (m_mode == PreviewMode::SingleOrbital) {
        // Grid background pattern
        painter.setPen(QPen(QColor(0xec, 0xf0, 0xf1), 1.0));
        for (int x = 0; x < width(); x += 30) painter.drawLine(x, 0, x, height());
        for (int y = 0; y < height(); y += 30) painter.drawLine(0, y, width(), y);

        // Center crosshair
        painter.setPen(QPen(QColor(0xbd, 0xc3, 0xc7), 1.0, Qt::DashLine));
        painter.drawLine(0, height() / 2, width(), height() / 2);
        painter.drawLine(width() / 2, 0, width() / 2, height());

        QPointF c(width() / 2.0, height() / 2.0);
        OrbitalEngine::renderOrbital2D(&painter, c, m_type, m_size, m_angle,
                                       m_posColor, m_negColor, m_nodalPlane, m_glossy3D);
    } else if (m_mode == PreviewMode::CombinationScheme) {
        QRectF r(20, 20, width() - 40, height() - 40);
        OrbitalEngine::renderCombinationScheme(&painter, r, m_combo);
    } else if (m_mode == PreviewMode::AllCombinations) {
        // All 6 rows stacked (Reference Image 2 Parity)
        int n = m_allCombos.size();
        if (n > 0) {
            double rowH = static_cast<double>(height()) / n;
            for (int i = 0; i < n; ++i) {
                QRectF rowRect(10, i * rowH, width() - 20, rowH);
                OrbitalEngine::renderCombinationScheme(&painter, rowRect, m_allCombos[i]);

                if (i < n - 1) {
                    painter.setPen(QPen(QColor(0xee, 0xee, 0xee), 1.0));
                    painter.drawLine(QPointF(20, (i + 1) * rowH), QPointF(width() - 20, (i + 1) * rowH));
                }
            }
        }
    } else if (m_mode == PreviewMode::MODiagram) {
        QRectF r(12, 12, width() - 24, height() - 24);
        OrbitalEngine::renderMODiagram(&painter, r, m_diag);
    } else if (m_mode == PreviewMode::Orbital3D) {
        // 3D Orbital Surface Simulation with Phong Shading
        painter.save();
        painter.translate(width() / 2.0, height() / 2.0);

        // Subtle 3D coordinate cage
        painter.setPen(QPen(QColor(0xbd, 0xc3, 0xc7), 1.0, Qt::DotLine));
        painter.drawLine(-120, 0, 120, 0);
        painter.drawLine(0, -120, 0, 120);

        QFont axFont("Helvetica", 8, QFont::Bold);
        painter.setFont(axFont);
        painter.setPen(QColor(0x7f, 0x8c, 0x8d));
        painter.drawText(QPointF(125, 4), "X");
        painter.drawText(QPointF(4, -125), "Z");

        // Rotate coordinate system based on mouse pitch & yaw
        painter.rotate(m_pitch);

        double s = m_size * 1.5;
        // Render 3D shaded orbital lobes with depth and orientation
        if (m_type == OrbitalType::S) {
            QRadialGradient grad(-s * 0.25, -s * 0.25, s * 1.3);
            grad.setColorAt(0.0, Qt::white);
            grad.setColorAt(0.3, m_posColor.lighter(130));
            grad.setColorAt(0.8, m_posColor);
            grad.setColorAt(1.0, m_posColor.darker(150));
            painter.setBrush(grad);
            painter.setPen(QPen(m_posColor.darker(160), 1.2));
            painter.drawEllipse(QPointF(0, 0), s, s);
        } else {
            // Rotated 3D p-orbital / hybrid lobes with glossy depth
            painter.save();
            painter.rotate(m_yaw);

            // Upper Positive Lobe (Blue)
            QRadialGradient gTop(0, -s * 0.7, s * 0.8);
            gTop.setColorAt(0.0, Qt::white);
            gTop.setColorAt(0.35, m_posColor.lighter(140));
            gTop.setColorAt(0.85, m_posColor);
            gTop.setColorAt(1.0, m_posColor.darker(150));

            QPainterPath topLobe;
            topLobe.moveTo(0, 0);
            topLobe.cubicTo(-s * 0.5, -s * 0.4, -s * 0.4, -s * 1.2, 0, -s * 1.3);
            topLobe.cubicTo(s * 0.4, -s * 1.2, s * 0.5, -s * 0.4, 0, 0);
            painter.setBrush(gTop);
            painter.setPen(QPen(m_posColor.darker(150), 1.2));
            painter.drawPath(topLobe);

            // Lower Negative Lobe (Yellow/Orange)
            QRadialGradient gBot(0, s * 0.7, s * 0.8);
            gBot.setColorAt(0.0, Qt::white);
            gBot.setColorAt(0.35, m_negColor.lighter(140));
            gBot.setColorAt(0.85, m_negColor);
            gBot.setColorAt(1.0, m_negColor.darker(150));

            QPainterPath botLobe;
            botLobe.moveTo(0, 0);
            botLobe.cubicTo(-s * 0.5, s * 0.4, -s * 0.4, s * 1.2, 0, s * 1.3);
            botLobe.cubicTo(s * 0.4, s * 1.2, s * 0.5, s * 0.4, 0, 0);
            painter.setBrush(gBot);
            painter.setPen(QPen(m_negColor.darker(150), 1.2));
            painter.drawPath(botLobe);

            painter.restore();
        }

        // Overlay rotation angles HUD
        painter.restore();
        painter.setFont(QFont("Helvetica", 9));
        painter.setPen(QColor(0x7f, 0x8c, 0x8d));
        painter.drawText(QPointF(15, height() - 15),
                         QString("3D Orbit: Pitch %1°, Yaw %2° (Click and drag to rotate)").arg(m_pitch, 0, 'f', 1).arg(m_yaw, 0, 'f', 1));
    }
}

// -----------------------------------------------------------------------------
// OrbitalStudioDialog Implementation
// -----------------------------------------------------------------------------
OrbitalStudioDialog::OrbitalStudioDialog(QWidget *parent)
    : QDialog(parent) {
    setWindowTitle("Orbital Drawing & Molecular Orbital (MO) Studio");
    resize(860, 620);
    setupUi();
    updateAtomicPreview();
}

void OrbitalStudioDialog::setupUi() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(10);

    m_tabs = new QTabWidget(this);
    connect(m_tabs, &QTabWidget::currentChanged, this, &OrbitalStudioDialog::onTabChanged);

    // =========================================================================
    // TAB 1: Atomic & Hybrid Orbitals
    // =========================================================================
    auto *tab1 = new QWidget(this);
    auto *t1Layout = new QHBoxLayout(tab1);

    m_atomicPreview = new OrbitalPreviewWidget(tab1);
    m_atomicPreview->setMode(OrbitalPreviewWidget::PreviewMode::SingleOrbital);
    t1Layout->addWidget(m_atomicPreview, 2);

    auto *t1Controls = new QVBoxLayout();
    t1Controls->setSpacing(8);

    auto *typeBox = new QGroupBox("Orbital Type & Symmetry", tab1);
    auto *typeLayout = new QVBoxLayout(typeBox);
    m_typeCombo = new QComboBox(typeBox);
    m_typeCombo->addItem("s Orbital (Spherical)", static_cast<int>(OrbitalType::S));
    m_typeCombo->addItem("px Orbital (Dumbbell x-axis)", static_cast<int>(OrbitalType::Px));
    m_typeCombo->addItem("py Orbital (Dumbbell y-axis)", static_cast<int>(OrbitalType::Py));
    m_typeCombo->addItem("pz Orbital (Dumbbell z-axis)", static_cast<int>(OrbitalType::Pz));
    m_typeCombo->addItem("sp Hybrid Orbital (Linear)", static_cast<int>(OrbitalType::HybridSp));
    m_typeCombo->addItem("sp² Hybrid Orbital (Trigonal)", static_cast<int>(OrbitalType::HybridSp2));
    m_typeCombo->addItem("sp³ Hybrid Orbital (Tetrahedral)", static_cast<int>(OrbitalType::HybridSp3));
    m_typeCombo->addItem("dxy Orbital (4-Lobe Cloverleaf)", static_cast<int>(OrbitalType::Dxy));
    m_typeCombo->addItem("dxz Orbital (4-Lobe Cloverleaf)", static_cast<int>(OrbitalType::Dxz));
    m_typeCombo->addItem("dyz Orbital (4-Lobe Cloverleaf)", static_cast<int>(OrbitalType::Dyz));
    m_typeCombo->addItem("dx²-y² Orbital (Axes Cloverleaf)", static_cast<int>(OrbitalType::Dx2y2));
    m_typeCombo->addItem("dz² Orbital (Dumbbell & Toroid)", static_cast<int>(OrbitalType::Dz2));
    m_typeCombo->setCurrentIndex(1); // px
    connect(m_typeCombo, &QComboBox::currentIndexChanged, this, &OrbitalStudioDialog::onOrbitalTypeChanged);
    typeLayout->addWidget(m_typeCombo);

    m_descLabel = new QLabel(tab1);
    m_descLabel->setWordWrap(true);
    m_descLabel->setStyleSheet("color: #555; font-size: 11px; margin-top: 4px;");
    typeLayout->addWidget(m_descLabel);
    t1Controls->addWidget(typeBox);

    auto *geomBox = new QGroupBox("Geometry & Rendering", tab1);
    auto *geomGrid = new QGridLayout(geomBox);

    geomGrid->addWidget(new QLabel("Size Scale:", tab1), 0, 0);
    m_sizeSlider = new QSlider(Qt::Horizontal, tab1);
    m_sizeSlider->setRange(15, 80);
    m_sizeSlider->setValue(40);
    connect(m_sizeSlider, &QSlider::valueChanged, this, &OrbitalStudioDialog::onSizeChanged);
    geomGrid->addWidget(m_sizeSlider, 0, 1);

    geomGrid->addWidget(new QLabel("Rotation Angle:", tab1), 1, 0);
    m_angleSlider = new QSlider(Qt::Horizontal, tab1);
    m_angleSlider->setRange(0, 360);
    m_angleSlider->setValue(0);
    connect(m_angleSlider, &QSlider::valueChanged, this, &OrbitalStudioDialog::onAngleChanged);
    geomGrid->addWidget(m_angleSlider, 1, 1);

    geomGrid->addWidget(new QLabel("Positive Phase (+):", tab1), 2, 0);
    m_posColorBtn = new QPushButton("Blue (#3498db)", tab1);
    m_posColorBtn->setStyleSheet("background-color: #3498db; color: white; font-weight: bold;");
    connect(m_posColorBtn, &QPushButton::clicked, this, &OrbitalStudioDialog::onColorPickPos);
    geomGrid->addWidget(m_posColorBtn, 2, 1);

    geomGrid->addWidget(new QLabel("Negative Phase (-):", tab1), 3, 0);
    m_negColorBtn = new QPushButton("Orange (#f39c12)", tab1);
    m_negColorBtn->setStyleSheet("background-color: #f39c12; color: white; font-weight: bold;");
    connect(m_negColorBtn, &QPushButton::clicked, this, &OrbitalStudioDialog::onColorPickNeg);
    geomGrid->addWidget(m_negColorBtn, 3, 1);

    m_nodalCheck = new QCheckBox("Show Nodal Plane (Dashed line)", tab1);
    m_nodalCheck->setChecked(true);
    connect(m_nodalCheck, &QCheckBox::toggled, this, [this](bool){ updateAtomicPreview(); });
    geomGrid->addWidget(m_nodalCheck, 4, 0, 1, 2);

    m_glossyCheck = new QCheckBox("3D Shaded Surface (Image 2 Parity)", tab1);
    m_glossyCheck->setChecked(true);
    connect(m_glossyCheck, &QCheckBox::toggled, this, [this](bool){ updateAtomicPreview(); });
    geomGrid->addWidget(m_glossyCheck, 5, 0, 1, 2);

    t1Controls->addWidget(geomBox);

    auto *insertOrbBtn = new QPushButton("Insert Orbital to ChemCanvas", tab1);
    insertOrbBtn->setStyleSheet("background-color: #0078d4; color: white; font-weight: bold; padding: 7px;");
    connect(insertOrbBtn, &QPushButton::clicked, this, &OrbitalStudioDialog::onInsertCurrentOrbital);
    t1Controls->addWidget(insertOrbBtn);

    t1Controls->addStretch();
    t1Layout->addLayout(t1Controls, 1);
    m_tabs->addTab(tab1, "Atomic & Hybrid Orbitals");

    // =========================================================================
    // TAB 2: Sigma & Pi Bonding Combinations (Image 2 Parity)
    // =========================================================================
    auto *tab2 = new QWidget(this);
    auto *t2Layout = new QVBoxLayout(tab2);

    auto *t2Top = new QHBoxLayout();
    t2Top->addWidget(new QLabel("<b>Select Bonding Combination Scheme:</b>", tab2));
    m_comboSelect = new QComboBox(tab2);
    m_comboSelect->addItem("All 6 Reference Combinations (Full Matrix — Image 2)", -1);
    const auto combos = OrbitalEngine::getBondingCombinations();
    for (int i = 0; i < combos.size(); ++i) {
        m_comboSelect->addItem(combos[i].name, i);
    }
    connect(m_comboSelect, &QComboBox::currentIndexChanged, this, &OrbitalStudioDialog::onComboSelected);
    t2Top->addWidget(m_comboSelect, 1);

    auto *insertComboBtn = new QPushButton("Insert Scheme to Canvas", tab2);
    insertComboBtn->setStyleSheet("background-color: #0078d4; color: white; font-weight: bold; padding: 5px 12px;");
    connect(insertComboBtn, &QPushButton::clicked, this, &OrbitalStudioDialog::onInsertBondingScheme);
    t2Top->addWidget(insertComboBtn);
    t2Layout->addLayout(t2Top);

    m_comboDescLabel = new QLabel(tab2);
    m_comboDescLabel->setStyleSheet("color: #444; font-style: italic; margin-bottom: 4px;");
    t2Layout->addWidget(m_comboDescLabel);

    m_comboPreview = new OrbitalPreviewWidget(tab2);
    m_comboPreview->setAllCombinations(combos);
    m_comboPreview->setMode(OrbitalPreviewWidget::PreviewMode::AllCombinations);
    t2Layout->addWidget(m_comboPreview, 1);
    m_tabs->addTab(tab2, "Bonding Combinations (σ & π)");

    // =========================================================================
    // TAB 3: Molecular Orbital Energy Level Diagrams
    // =========================================================================
    auto *tab3 = new QWidget(this);
    auto *t3Layout = new QVBoxLayout(tab3);

    auto *t3Top = new QHBoxLayout();
    t3Top->addWidget(new QLabel("<b>Target Diatomic / Conjugated Molecule:</b>", tab3));
    m_moSelect = new QComboBox(tab3);
    const auto diags = OrbitalEngine::getPredefinedMODiagrams();
    for (int i = 0; i < diags.size(); ++i) {
        m_moSelect->addItem(QString("%1 (%2) — %3").arg(diags[i].moleculeName).arg(diags[i].formula).arg(diags[i].magnetismDescription), i);
    }
    m_moSelect->setCurrentIndex(2); // N2 default
    connect(m_moSelect, &QComboBox::currentIndexChanged, this, &OrbitalStudioDialog::onMODiagramSelected);
    t3Top->addWidget(m_moSelect, 1);

    auto *insertMoBtn = new QPushButton("Insert MO Diagram to Canvas", tab3);
    insertMoBtn->setStyleSheet("background-color: #0078d4; color: white; font-weight: bold; padding: 5px 12px;");
    connect(insertMoBtn, &QPushButton::clicked, this, &OrbitalStudioDialog::onInsertMODiagram);
    t3Top->addWidget(insertMoBtn);
    t3Layout->addLayout(t3Top);

    m_moPreview = new OrbitalPreviewWidget(tab3);
    m_moPreview->setMODiagram(diags[2]); // N2
    m_moPreview->setMode(OrbitalPreviewWidget::PreviewMode::MODiagram);
    t3Layout->addWidget(m_moPreview, 1);
    m_tabs->addTab(tab3, "Molecular Orbital Diagrams");

    // =========================================================================
    // TAB 4: 3D Visualization
    // =========================================================================
    auto *tab4 = new QWidget(this);
    auto *t4Layout = new QVBoxLayout(tab4);

    auto *t4Header = new QLabel("<b>Interactive 3D Orbital Surface View (Drag mouse to rotate Pitch & Yaw)</b>", tab4);
    t4Header->setStyleSheet("color: #2c3e50; font-size: 13px;");
    t4Layout->addWidget(t4Header);

    m_3dPreview = new OrbitalPreviewWidget(tab4);
    m_3dPreview->setMode(OrbitalPreviewWidget::PreviewMode::Orbital3D);
    m_3dPreview->setOrbital(OrbitalType::Px, 55.0, 0.0, m_currentPosColor, m_currentNegColor, true, true);
    t4Layout->addWidget(m_3dPreview, 1);

    m_tabs->addTab(tab4, "3D Orbital Surface View");

    mainLayout->addWidget(m_tabs, 1);

    // Dialog bottom buttons
    auto *bottomRow = new QHBoxLayout();
    bottomRow->addStretch();
    auto *closeBtn = new QPushButton("Close", this);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    bottomRow->addWidget(closeBtn);
    mainLayout->addLayout(bottomRow);

    onOrbitalTypeChanged(1);
    onComboSelected(0);
}

void OrbitalStudioDialog::onTabChanged(int index) {
    if (index == 3) {
        // Sync 3D tab with currently selected orbital
        auto type = static_cast<OrbitalType>(m_typeCombo->currentData().toInt());
        m_3dPreview->setOrbital(type, 55.0, 0.0, m_currentPosColor, m_currentNegColor, true, true);
    }
}

void OrbitalStudioDialog::onOrbitalTypeChanged(int) {
    auto type = static_cast<OrbitalType>(m_typeCombo->currentData().toInt());
    m_descLabel->setText(OrbitalEngine::orbitalTypeDescription(type));
    updateAtomicPreview();
}

void OrbitalStudioDialog::onSizeChanged(int) {
    updateAtomicPreview();
}

void OrbitalStudioDialog::onAngleChanged(int) {
    updateAtomicPreview();
}

void OrbitalStudioDialog::onColorPickPos() {
    QColor c = QColorDialog::getColor(m_currentPosColor, this, "Select Positive Phase Color (+)");
    if (c.isValid()) {
        m_currentPosColor = c;
        m_posColorBtn->setStyleSheet(QString("background-color: %1; color: white; font-weight: bold;").arg(c.name()));
        m_posColorBtn->setText(QString("Positive (%1)").arg(c.name()));
        updateAtomicPreview();
    }
}

void OrbitalStudioDialog::onColorPickNeg() {
    QColor c = QColorDialog::getColor(m_currentNegColor, this, "Select Negative Phase Color (-)");
    if (c.isValid()) {
        m_currentNegColor = c;
        m_negColorBtn->setStyleSheet(QString("background-color: %1; color: white; font-weight: bold;").arg(c.name()));
        m_negColorBtn->setText(QString("Negative (%1)").arg(c.name()));
        updateAtomicPreview();
    }
}

void OrbitalStudioDialog::updateAtomicPreview() {
    auto type = static_cast<OrbitalType>(m_typeCombo->currentData().toInt());
    double s = static_cast<double>(m_sizeSlider->value());
    double angle = static_cast<double>(m_angleSlider->value());
    bool np = m_nodalCheck->isChecked();
    bool glossy = m_glossyCheck->isChecked();

    m_atomicPreview->setOrbital(type, s, angle, m_currentPosColor, m_currentNegColor, np, glossy);
}

void OrbitalStudioDialog::onComboSelected(int index) {
    const auto combos = OrbitalEngine::getBondingCombinations();
    if (index == 0) {
        // All 6 combinations
        m_comboDescLabel->setText("Displaying all 6 canonical combinations of s and p atomic orbitals forming σ, σ*, π, and π* molecular orbitals.");
        m_comboPreview->setAllCombinations(combos);
        m_comboPreview->setMode(OrbitalPreviewWidget::PreviewMode::AllCombinations);
    } else {
        int idx = index - 1;
        if (idx >= 0 && idx < combos.size()) {
            m_comboDescLabel->setText(combos[idx].description);
            m_comboPreview->setCombination(combos[idx]);
            m_comboPreview->setMode(OrbitalPreviewWidget::PreviewMode::CombinationScheme);
        }
    }
}

void OrbitalStudioDialog::onMODiagramSelected(int index) {
    const auto diags = OrbitalEngine::getPredefinedMODiagrams();
    if (index >= 0 && index < diags.size()) {
        m_moPreview->setMODiagram(diags[index]);
    }
}

void OrbitalStudioDialog::onInsertCurrentOrbital() {
    auto type = static_cast<OrbitalType>(m_typeCombo->currentData().toInt());
    GraphicObject obj(0, GraphicObjectType::Orbital);
    obj.setOrbitalType(type);
    obj.setOrbitalSize(static_cast<double>(m_sizeSlider->value()));
    obj.setOrbitalAngle(static_cast<double>(m_angleSlider->value()));
    obj.setOrbitalPosColor(m_currentPosColor);
    obj.setOrbitalNegColor(m_currentNegColor);
    obj.setShowNodalPlane(m_nodalCheck->isChecked());
    obj.setIs3D(m_glossyCheck->isChecked());
    obj.setPosition(QPointF(350, 300));
    obj.setOrbitalLabel(OrbitalEngine::orbitalTypeName(type));

    emit insertGraphicObjectRequested(obj);
    accept();
}

void OrbitalStudioDialog::onInsertBondingScheme() {
    // Insert Molecular bonding graphic object
    GraphicObject obj(0, GraphicObjectType::Orbital);
    obj.setOrbitalType(OrbitalType::PiBonding);
    obj.setOrbitalSize(35.0);
    obj.setPosition(QPointF(300, 260));
    obj.setOrbitalLabel("π Bonding MO Scheme");
    emit insertGraphicObjectRequested(obj);
    accept();
}

void OrbitalStudioDialog::onInsertMODiagram() {
    GraphicObject obj(0, GraphicObjectType::Orbital);
    obj.setOrbitalType(OrbitalType::MolecularDiagram);
    obj.setOrbitalSize(80.0);
    obj.setPosition(QPointF(300, 250));
    obj.setOrbitalLabel("MO Diagram: " + m_moSelect->currentText());
    emit insertGraphicObjectRequested(obj);
    accept();
}

} // namespace MolForge
