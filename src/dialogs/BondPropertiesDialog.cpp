#include "dialogs/BondPropertiesDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QColorDialog>

namespace MolForge {

BondPropertiesDialog::BondPropertiesDialog(const Bond &bond, QWidget *parent)
    : QDialog(parent), m_color(bond.color()), m_highlightColor(bond.highlightColor()) {
    setWindowTitle("Bond Properties");
    setFixedWidth(360);
    setupUi(bond);
}

void BondPropertiesDialog::setupUi(const Bond &bond) {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);

    auto *grid = new QGridLayout();
    grid->setSpacing(8);

    // 1. Bond Type (Image 5, 6, 9)
    grid->addWidget(new QLabel("Type:", this), 0, 0);
    m_typeCombo = new QComboBox(this);
    m_typeCombo->addItem("Single", 1);
    m_typeCombo->addItem("Double", 2);
    m_typeCombo->addItem("Triple", 3);
    m_typeCombo->addItem("Quadruple", 4);
    m_typeCombo->addItem("Aromatic", 5);
    m_typeCombo->addItem("Wedge (Up)", 101);
    m_typeCombo->addItem("Hashed Wedge (Down)", 102);
    m_typeCombo->addItem("Dashed", 103);
    m_typeCombo->addItem("Wavy", 104);
    m_typeCombo->addItem("Dative / Coordination", 6);
    m_typeCombo->addItem("Any (Query)", 999);

    if (bond.style() == BondStyle::Wedge) m_typeCombo->setCurrentIndex(5);
    else if (bond.style() == BondStyle::HashedWedge) m_typeCombo->setCurrentIndex(6);
    else if (bond.style() == BondStyle::Dashed) m_typeCombo->setCurrentIndex(7);
    else if (bond.style() == BondStyle::Wavy) m_typeCombo->setCurrentIndex(8);
    else if (bond.order() == BondOrder::Double) m_typeCombo->setCurrentIndex(1);
    else if (bond.order() == BondOrder::Triple) m_typeCombo->setCurrentIndex(2);
    else if (bond.order() == BondOrder::Aromatic) m_typeCombo->setCurrentIndex(4);
    else if (bond.order() == BondOrder::Dative) m_typeCombo->setCurrentIndex(9);
    else m_typeCombo->setCurrentIndex(0);

    grid->addWidget(m_typeCombo, 0, 1);

    // 2. Topology (Image 5, 6, 9)
    grid->addWidget(new QLabel("Topology:", this), 1, 0);
    m_topologyCombo = new QComboBox(this);
    m_topologyCombo->addItems({"Unspecified", "Ring", "Chain", "Either"});
    int topoIdx = m_topologyCombo->findText(bond.topology());
    if (topoIdx >= 0) m_topologyCombo->setCurrentIndex(topoIdx);
    grid->addWidget(m_topologyCombo, 1, 1);

    // 3. Reacting Center (Image 6, 9)
    grid->addWidget(new QLabel("Reacting Center:", this), 2, 0);
    m_reactingCenterCombo = new QComboBox(this);
    m_reactingCenterCombo->addItems({
        "Unspecified", "Center", "Make/Break", "Change", "Make&Change", "Not Center", "Not Modified", "Unmapped"
    });
    int rcIdx = m_reactingCenterCombo->findText(bond.reactingCenter());
    if (rcIdx >= 0) m_reactingCenterCombo->setCurrentIndex(rcIdx);
    grid->addWidget(m_reactingCenterCombo, 2, 1);

    // 4. Custom Thickness
    grid->addWidget(new QLabel("Thickness (pt):", this), 3, 0);
    m_thicknessSpin = new QDoubleSpinBox(this);
    m_thicknessSpin->setRange(0.5, 8.0);
    m_thicknessSpin->setSingleStep(0.2);
    m_thicknessSpin->setValue(bond.customThickness() > 0.0 ? bond.customThickness() : 1.2);
    grid->addWidget(m_thicknessSpin, 3, 1);

    // 5. Stroke Color
    grid->addWidget(new QLabel("Stroke Color:", this), 4, 0);
    m_colorBtn = new QPushButton(this);
    m_colorBtn->setText(m_color.name());
    m_colorBtn->setStyleSheet(QString("background-color: %1; color: %2; font-weight: bold;")
                                  .arg(m_color.name(), m_color.lightness() > 128 ? "black" : "white"));
    connect(m_colorBtn, &QPushButton::clicked, this, &BondPropertiesDialog::onSelectColor);
    grid->addWidget(m_colorBtn, 4, 1);

    mainLayout->addLayout(grid);

    // 6. Highlight Palette (Image 1, 3, 7, 10)
    auto *hlBox = new QGroupBox("Highlight Glow Color", this);
    auto *hlLayout = new QVBoxLayout(hlBox);

    auto *swatchLayout = new QHBoxLayout();
    QList<QColor> palette = {
        QColor(0xe5, 0x39, 0x35), // Red
        QColor(0xfb, 0x8c, 0x00), // Orange
        QColor(0xfd, 0xd8, 0x35), // Yellow
        QColor(0x43, 0xa0, 0x47), // Green
        QColor(0x00, 0xac, 0xc1), // Cyan
        QColor(0x1e, 0x88, 0xe5), // Blue
        QColor(0x8e, 0x24, 0xaa), // Purple
        QColor(0xd8, 0x1b, 0x60)  // Pink
    };

    for (const auto &c : palette) {
        auto *btn = new QPushButton(this);
        btn->setFixedSize(24, 24);
        btn->setStyleSheet(QString("background-color: %1; border: 1px solid #999; border-radius: 3px;").arg(c.name()));
        connect(btn, &QPushButton::clicked, this, [this, c]{ onSelectHighlightColor(c); });
        swatchLayout->addWidget(btn);
    }
    auto *noHlBtn = new QPushButton("None", this);
    connect(noHlBtn, &QPushButton::clicked, this, [this]{ onSelectHighlightColor(Qt::transparent); });
    swatchLayout->addWidget(noHlBtn);
    hlLayout->addLayout(swatchLayout);

    m_highlightLabel = new QLabel(this);
    onSelectHighlightColor(m_highlightColor);
    hlLayout->addWidget(m_highlightLabel);

    mainLayout->addWidget(hlBox);

    // 7. Buttons (Image 5: Cancel / Apply)
    auto *btnLayout = new QHBoxLayout();
    auto *cancelBtn = new QPushButton("Cancel", this);
    auto *applyBtn = new QPushButton("Apply", this);
    applyBtn->setDefault(true);
    applyBtn->setStyleSheet("background-color: #0078d4; color: white; font-weight: bold; padding: 5px 15px;");

    btnLayout->addStretch();
    btnLayout->addWidget(cancelBtn);
    btnLayout->addWidget(applyBtn);
    mainLayout->addLayout(btnLayout);

    connect(applyBtn, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

void BondPropertiesDialog::onSelectColor() {
    QColor c = QColorDialog::getColor(m_color, this, "Select Bond Stroke Color");
    if (c.isValid()) {
        m_color = c;
        m_colorBtn->setText(m_color.name());
        m_colorBtn->setStyleSheet(QString("background-color: %1; color: %2; font-weight: bold;")
                                      .arg(m_color.name(), m_color.lightness() > 128 ? "black" : "white"));
    }
}

void BondPropertiesDialog::onSelectHighlightColor(const QColor &color) {
    m_highlightColor = color;
    if (m_highlightColor.isValid() && m_highlightColor != Qt::transparent) {
        m_highlightLabel->setText(QString("Current Highlight: %1").arg(m_highlightColor.name()));
        m_highlightLabel->setStyleSheet(QString("color: %1; font-weight: bold;").arg(m_highlightColor.name()));
    } else {
        m_highlightLabel->setText("Current Highlight: None");
        m_highlightLabel->setStyleSheet("color: #666; font-style: italic;");
    }
}

BondOrder BondPropertiesDialog::selectedOrder() const {
    int val = m_typeCombo->currentData().toInt();
    if (val == 2) return BondOrder::Double;
    if (val == 3) return BondOrder::Triple;
    if (val == 4) return BondOrder::Quadruple;
    if (val == 5) return BondOrder::Aromatic;
    if (val == 6) return BondOrder::Dative;
    return BondOrder::Single;
}

BondStyle BondPropertiesDialog::selectedStyle() const {
    int val = m_typeCombo->currentData().toInt();
    if (val == 101) return BondStyle::Wedge;
    if (val == 102) return BondStyle::HashedWedge;
    if (val == 103) return BondStyle::Dashed;
    if (val == 104) return BondStyle::Wavy;
    return BondStyle::Plain;
}

QString BondPropertiesDialog::selectedTopology() const {
    return m_topologyCombo ? m_topologyCombo->currentText() : "Unspecified";
}

QString BondPropertiesDialog::selectedReactingCenter() const {
    return m_reactingCenterCombo ? m_reactingCenterCombo->currentText() : "Unspecified";
}

double BondPropertiesDialog::selectedThickness() const {
    return m_thicknessSpin ? m_thicknessSpin->value() : 1.2;
}

QColor BondPropertiesDialog::selectedColor() const {
    return m_color;
}

QColor BondPropertiesDialog::selectedHighlightColor() const {
    return m_highlightColor;
}

} // namespace MolForge
