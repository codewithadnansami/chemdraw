#include "dialogs/IupacNameDialog.h"
#include "chemistry/IupacNaming.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QPainter>
#include <QClipboard>
#include <QApplication>
#include <cmath>

namespace MolForge {

StructurePreviewWidget::StructurePreviewWidget(QWidget *parent)
    : QWidget(parent) {
    setMinimumSize(320, 220);
    setStyleSheet("background-color: white; border: 1px solid #dcdcdc; border-radius: 4px;");
}

void StructurePreviewWidget::setMolecule(const Molecule &mol) {
    m_mol = mol;
    update();
}

void StructurePreviewWidget::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);

    if (m_mol.isEmpty()) {
        painter.setPen(QColor(0x88, 0x88, 0x88));
        painter.drawText(rect(), Qt::AlignCenter, "No Chemical Structure");
        return;
    }

    QRectF b = m_mol.boundingRect();
    if (b.width() < 1e-3 || b.height() < 1e-3) {
        b = QRectF(b.center().x() - 50, b.center().y() - 50, 100, 100);
    }

    double scaleX = (width() - 40.0) / b.width();
    double scaleY = (height() - 40.0) / b.height();
    double scale = std::min(scaleX, scaleY);
    if (scale > 2.0) scale = 2.0;

    QPointF widgetCenter(width() / 2.0, height() / 2.0);
    QPointF molCenter = b.center();

    auto mapPt = [&](const QPointF &pt) -> QPointF {
        return widgetCenter + (pt - molCenter) * scale;
    };

    // Draw Bonds
    for (const auto &bnd : m_mol.bonds()) {
        const auto *a1 = m_mol.atom(bnd.atom1Id());
        const auto *a2 = m_mol.atom(bnd.atom2Id());
        if (!a1 || !a2) continue;

        QPointF p1 = mapPt(a1->position());
        QPointF p2 = mapPt(a2->position());
        QPointF v = p2 - p1;
        double len = std::hypot(v.x(), v.y());
        if (len < 1e-3) continue;
        QPointF u = v / len;
        QPointF perp(-u.y(), u.x());

        QPen pen(Qt::black, 1.8, Qt::SolidLine, Qt::RoundCap);
        painter.setPen(pen);

        if (bnd.order() == BondOrder::Single) {
            painter.drawLine(p1, p2);
        } else if (bnd.order() == BondOrder::Double) {
            double offset = 2.2;
            painter.drawLine(p1 + perp * offset, p2 + perp * offset);
            painter.drawLine(p1 - perp * offset, p2 - perp * offset);
        } else if (bnd.order() == BondOrder::Triple) {
            double offset = 3.0;
            painter.drawLine(p1, p2);
            painter.drawLine(p1 + perp * offset, p2 + perp * offset);
            painter.drawLine(p1 - perp * offset, p2 - perp * offset);
        } else if (bnd.order() == BondOrder::Aromatic) {
            painter.drawLine(p1, p2);
            QPen dashPen(Qt::black, 1.5, Qt::DashLine);
            painter.setPen(dashPen);
            painter.drawLine(p1 + perp * 2.5, p2 + perp * 2.5);
        }
    }

    // Draw Atoms with Authentic Color Coding (Image 1, 4)
    QFont atomFont("Helvetica", 11, QFont::Bold);
    painter.setFont(atomFont);
    QFontMetrics fm(atomFont);

    for (const auto &at : m_mol.atoms()) {
        QString el = at.element();
        bool isSkeletalC = (el == "C" && m_mol.connectedBonds(at.id()).size() > 0 && at.formalCharge() == 0);
        if (isSkeletalC) continue;

        QPointF pos = mapPt(at.position());

        // Color coding matching Image 1: S (olive), O (red), N (blue), halogens (green)
        QColor atColor = Qt::black;
        if (el == "O") atColor = QColor(0xd9, 0x1e, 0x18);       // Red
        else if (el == "N") atColor = QColor(0x19, 0x47, 0xba);  // Blue
        else if (el == "S") atColor = QColor(0x9e, 0x8a, 0x00);  // Olive / Yellow
        else if (el == "Cl") atColor = QColor(0x13, 0x8a, 0x36); // Green
        else if (el == "Br") atColor = QColor(0x8a, 0x22, 0x13); // Brown-Red
        else if (el == "F") atColor = QColor(0x1e, 0x90, 0xff);  // Light Blue

        QString label = el;
        if (el == "O" && m_mol.implicitHydrogens(at.id()) > 0) {
            label = "HO";
        } else if (el == "N" && m_mol.connectedBonds(at.id()).size() <= 2) {
            label = "NH";
        } else if (el == "C" && m_mol.connectedBonds(at.id()).size() == 1) {
            label = "H3C";
        }

        QRect textR = fm.boundingRect(label);
        QRectF bgR(pos.x() - textR.width() / 2.0 - 2, pos.y() - textR.height() / 2.0 - 1,
                   textR.width() + 4, textR.height() + 2);

        painter.fillRect(bgR, Qt::white);
        painter.setPen(atColor);
        painter.drawText(bgR, Qt::AlignCenter, label);
    }
}

// -----------------------------------------------------------------------------
// IUPAC NAME DIALOG
// -----------------------------------------------------------------------------
IupacNameDialog::IupacNameDialog(const Molecule &mol, QWidget *parent)
    : QDialog(parent), m_molecule(mol) {
    setWindowTitle("IUPAC Name");
    setMinimumWidth(500);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);

    const bool nameVerified = IupacNaming::structureToName(
        m_molecule, m_preferredIupacName, m_resolutionStatus);

    // Top Header: "Preferred IUPAC Name = ..." (Image 1, Image 4)
    m_headerLabel = new QLabel(this);
    m_headerLabel->setWordWrap(true);
    m_headerLabel->setStyleSheet("font-size: 13px; font-weight: bold; color: #111; padding: 4px;");
    mainLayout->addWidget(m_headerLabel);

    // 2D Structure Preview Widget
    m_previewWidget = new StructurePreviewWidget(this);
    m_previewWidget->setMolecule(m_molecule);
    mainLayout->addWidget(m_previewWidget);

    // Options Group Box (Image 4)
    auto *optsBox = new QGroupBox("Naming Options", this);
    auto *optsLayout = new QVBoxLayout(optsBox);

    auto *radioBox = new QHBoxLayout();
    m_preferredRadio = new QRadioButton("Preferred IUPAC Name", this);
    m_preferredRadio->setChecked(true);
    m_traditionalRadio = new QRadioButton("Traditional Name", this);
    m_traditionalRadio->setVisible(false);
    radioBox->addWidget(m_preferredRadio);
    radioBox->addWidget(m_traditionalRadio);
    radioBox->addStretch();
    optsLayout->addLayout(radioBox);

    auto *chkBox = new QHBoxLayout();
    m_singleFragmentCheck = new QCheckBox("Single fragment mode", this);
    m_singleFragmentCheck->setChecked(true);
    m_pasteOnCanvasCheck = new QCheckBox("Paste name below structure", this);
    m_pasteOnCanvasCheck->setChecked(true);
    chkBox->addWidget(m_singleFragmentCheck);
    chkBox->addWidget(m_pasteOnCanvasCheck);
    chkBox->addStretch();
    optsLayout->addLayout(chkBox);

    mainLayout->addWidget(optsBox);

    // Scientific properties summary
    m_propsSummaryLabel = new QLabel(
        QString("<b>Formula:</b> %1 &nbsp;&nbsp;|&nbsp;&nbsp; <b>MW:</b> %2 g/mol &nbsp;&nbsp;|&nbsp;&nbsp; <b>Exact Mass:</b> %3 Da")
            .arg(m_molecule.formula())
            .arg(m_molecule.molecularWeight(), 0, 'f', 3)
            .arg(m_molecule.exactMass(), 0, 'f', 5), this);
    m_propsSummaryLabel->setStyleSheet("color: #555; font-size: 11px;");
    mainLayout->addWidget(m_propsSummaryLabel);

    // Action Buttons
    auto *btnLayout = new QHBoxLayout();
    m_copyBtn = new QPushButton("Copy Name", this);
    m_placeBtn = new QPushButton("Place Caption on Canvas", this);
    m_placeBtn->setDefault(true);
    m_copyBtn->setEnabled(nameVerified);
    m_placeBtn->setEnabled(nameVerified);
    auto *closeBtn = new QPushButton("Close", this);

    btnLayout->addWidget(m_copyBtn);
    btnLayout->addWidget(m_placeBtn);
    btnLayout->addStretch();
    btnLayout->addWidget(closeBtn);
    mainLayout->addLayout(btnLayout);

    connect(m_preferredRadio, &QRadioButton::toggled, this, &IupacNameDialog::updateDisplayedName);
    connect(m_traditionalRadio, &QRadioButton::toggled, this, &IupacNameDialog::updateDisplayedName);
    connect(m_copyBtn, &QPushButton::clicked, this, &IupacNameDialog::onCopyClicked);
    connect(m_placeBtn, &QPushButton::clicked, this, &IupacNameDialog::onPlaceOnCanvasClicked);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);

    updateDisplayedName();
}

QString IupacNameDialog::selectedName() const {
    if (m_traditionalRadio && m_traditionalRadio->isChecked()) {
        return m_traditionalName;
    }
    return m_preferredIupacName;
}

bool IupacNameDialog::pasteCaptionOnCanvas() const {
    return m_pasteOnCanvasCheck ? m_pasteOnCanvasCheck->isChecked() : true;
}

void IupacNameDialog::updateDisplayedName() {
    if (m_traditionalRadio->isVisible() && m_traditionalRadio->isChecked()) {
        m_headerLabel->setText(QString("Traditional Name = %1").arg(m_traditionalName));
    } else if (m_preferredIupacName.isEmpty()) {
        m_headerLabel->setText(QString("No verified IUPAC name found.\n%1").arg(m_resolutionStatus));
    } else {
        m_headerLabel->setText(QString("Preferred IUPAC Name = %1\n%2")
                                   .arg(m_preferredIupacName, m_resolutionStatus));
    }
}

void IupacNameDialog::onCopyClicked() {
    QApplication::clipboard()->setText(selectedName());
}

void IupacNameDialog::onPlaceOnCanvasClicked() {
    emit placeCaptionRequested(selectedName());
    accept();
}

} // namespace MolForge
