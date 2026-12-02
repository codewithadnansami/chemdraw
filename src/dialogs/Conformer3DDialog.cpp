#include "Conformer3DDialog.h"
#include "chemistry/ChemistryEngine.h"
#include "chemistry/PeriodicTable.h"
#include <QPainter>
#include <QRadialGradient>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QtMath>
#include <algorithm>

namespace MolForge {

Conformer3DWidget::Conformer3DWidget(const Molecule &mol, QWidget *parent)
    : QWidget(parent) {
    setMinimumSize(500, 450);
    m_hasGeneratedConformer = ChemistryEngine::instance().generate3D(mol, m_mol3D);
}

void Conformer3DWidget::resetOrientation() {
    m_rotX = 25.0;
    m_rotY = -35.0;
    m_zoom = 1.2;
    update();
}

void Conformer3DWidget::mousePressEvent(QMouseEvent *event) {
    m_lastMousePos = event->pos();
}

void Conformer3DWidget::mouseMoveEvent(QMouseEvent *event) {
    if (event->buttons() & Qt::LeftButton) {
        QPoint delta = event->pos() - m_lastMousePos;
        m_rotY += delta.x() * 0.8;
        m_rotX += delta.y() * 0.8;
        m_lastMousePos = event->pos();
        update();
    }
}

void Conformer3DWidget::wheelEvent(QWheelEvent *event) {
    if (event->angleDelta().y() > 0) m_zoom *= 1.15;
    else m_zoom /= 1.15;
    m_zoom = std::clamp(m_zoom, 0.2, 5.0);
    update();
}

void Conformer3DWidget::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), QColor(0x18, 0x18, 0x1a)); // Dark 3D viewport background

    if (m_mol3D.isEmpty()) {
        painter.setPen(Qt::white);
        painter.drawText(rect(), Qt::AlignCenter, "No 3D molecular structure loaded");
        return;
    }

    QPointF centerScreen(width() / 2.0, height() / 2.0);
    QPointF molCenter = m_mol3D.center();

    double radX = qDegreesToRadians(m_rotX);
    double radY = qDegreesToRadians(m_rotY);
    double cosX = std::cos(radX), sinX = std::sin(radX);
    double cosY = std::cos(radY), sinY = std::sin(radY);

    QList<ProjectedAtom> projected;
    QHash<uint64_t, ProjectedAtom> projMap;

    for (const auto &at : m_mol3D.atoms()) {
        double x = (at.position().x() - molCenter.x());
        double y = (at.position().y() - molCenter.y());
        double z = at.z();

        // 3D Rotation
        double x1 = x * cosY + z * sinY;
        double z1 = -x * sinY + z * cosY;
        double y2 = y * cosX - z1 * sinX;
        double z2 = y * sinX + z1 * cosX;

        double sx = centerScreen.x() + x1 * m_zoom;
        double sy = centerScreen.y() + y2 * m_zoom;

        const auto *elem = PeriodicTable::instance().get(at.element());
        double r = (elem ? elem->covalentRadius : 0.7) * 14.0 * m_zoom;
        if (m_style == DisplayStyle::SpaceFilling) r *= 1.8;
        else if (m_style == DisplayStyle::Wireframe) r = 4.0;

        QColor color = PeriodicTable::instance().elementColor(at.element());
        ProjectedAtom pa{at.id(), at.element(), sx, sy, z2, r, color};
        projected.append(pa);
        projMap[at.id()] = pa;
    }

    // Sort atoms by Z depth (back-to-front)
    std::sort(projected.begin(), projected.end(), [](const auto &a, const auto &b){ return a.z < b.z; });

    // Draw bonds
    for (const auto &b : m_mol3D.bonds()) {
        if (!projMap.contains(b.atom1Id()) || !projMap.contains(b.atom2Id())) continue;
        const auto &p1 = projMap[b.atom1Id()];
        const auto &p2 = projMap[b.atom2Id()];

        double lineWidth = (m_style == DisplayStyle::Wireframe) ? 2.0 : (6.0 * m_zoom);
        painter.setPen(QPen(QColor(0xaa, 0xaa, 0xaa), lineWidth, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPointF(p1.x, p1.y), QPointF(p2.x, p2.y));
    }

    // Draw atoms with 3D spherical lighting gradients
    for (const auto &pa : projected) {
        if (m_style == DisplayStyle::Wireframe) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(pa.color);
            painter.drawEllipse(QPointF(pa.x, pa.y), pa.radius, pa.radius);
        } else {
            QRadialGradient grad(pa.x - pa.radius * 0.35, pa.y - pa.radius * 0.35, pa.radius * 1.3);
            grad.setColorAt(0.0, Qt::white);
            grad.setColorAt(0.2, pa.color.lighter(130));
            grad.setColorAt(0.8, pa.color);
            grad.setColorAt(1.0, pa.color.darker(150));

            painter.setPen(Qt::NoPen);
            painter.setBrush(grad);
            painter.drawEllipse(QPointF(pa.x, pa.y), pa.radius, pa.radius);
        }
    }
}

Conformer3DDialog::Conformer3DDialog(const Molecule &mol, QWidget *parent)
    : QDialog(parent) {
    setWindowTitle("3D Conformer & Molecular Visualizer — MolForge");
    resize(700, 580);

    auto *mainLayout = new QVBoxLayout(this);
    m_viewer = new Conformer3DWidget(mol, this);
    auto *statusLabel = new QLabel(
        m_viewer->hasGeneratedConformer()
            ? "RDKit 3D conformer generated. Drag to rotate; scroll to zoom."
            : "Showing an approximate shape only: a true 3D conformer could not be generated.");
    statusLabel->setObjectName("ConformerGenerationStatus");
    statusLabel->setWordWrap(true);
    statusLabel->setStyleSheet(m_viewer->hasGeneratedConformer()
        ? "color: #166534; padding: 2px;"
        : "color: #b45309; padding: 2px;");
    mainLayout->addWidget(statusLabel);
    mainLayout->addWidget(m_viewer);

    auto *controls = new QHBoxLayout();
    controls->addWidget(new QLabel("Style:"));

    auto *styleCombo = new QComboBox();
    styleCombo->addItems({"Ball and Stick", "Space Filling", "Wireframe"});
    connect(styleCombo, &QComboBox::currentIndexChanged, this, [this](int idx) {
        if (idx == 0) m_viewer->setDisplayStyle(Conformer3DWidget::DisplayStyle::BallAndStick);
        else if (idx == 1) m_viewer->setDisplayStyle(Conformer3DWidget::DisplayStyle::SpaceFilling);
        else if (idx == 2) m_viewer->setDisplayStyle(Conformer3DWidget::DisplayStyle::Wireframe);
    });
    controls->addWidget(styleCombo);

    auto *resetBtn = new QPushButton("Reset View");
    connect(resetBtn, &QPushButton::clicked, m_viewer, &Conformer3DWidget::resetOrientation);
    controls->addWidget(resetBtn);

    controls->addStretch();
    auto *closeBtn = new QPushButton("Close");
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    controls->addWidget(closeBtn);

    mainLayout->addLayout(controls);
}

} // namespace MolForge
