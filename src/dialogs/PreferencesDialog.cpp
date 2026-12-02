#include "PreferencesDialog.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QDialogButtonBox>

namespace MolForge {

PreferencesDialog::PreferencesDialog(DocumentStyle *style, PageSetup *pageSetup, QWidget *parent)
    : QDialog(parent), m_style(style), m_pageSetup(pageSetup) {
    setWindowTitle("Preferences & Drawing Defaults — MolForge");
    resize(420, 360);
    setupUi();
}

void PreferencesDialog::setupUi() {
    auto *mainLayout = new QVBoxLayout(this);
    auto *form = new QFormLayout();

    m_themeCombo = new QComboBox();
    m_themeCombo->addItems({"Dark Studio (Photoshop)", "Light Paper (Scientific Publication)"});
    form->addRow("Interface Theme:", m_themeCombo);

    m_colorModeCombo = new QComboBox();
    m_colorModeCombo->addItems({"Monochrome (Black & White)", "CPK Element Colors"});
    m_colorModeCombo->setCurrentIndex(m_style->colorMode == AtomColorMode::CPK ? 1 : 0);
    form->addRow("Atom Colors:", m_colorModeCombo);

    m_bondLenSpin = new QDoubleSpinBox();
    m_bondLenSpin->setRange(10.0, 100.0);
    m_bondLenSpin->setValue(m_style->standardBondLength);
    m_bondLenSpin->setSuffix(" pt");
    form->addRow("Standard Bond Length:", m_bondLenSpin);

    m_lineWidthSpin = new QDoubleSpinBox();
    m_lineWidthSpin->setRange(0.5, 5.0);
    m_lineWidthSpin->setSingleStep(0.1);
    m_lineWidthSpin->setValue(m_style->lineWidth);
    m_lineWidthSpin->setSuffix(" pt");
    form->addRow("Bond Line Width:", m_lineWidthSpin);

    m_angleSnapSpin = new QDoubleSpinBox();
    m_angleSnapSpin->setRange(5.0, 90.0);
    m_angleSnapSpin->setValue(m_pageSetup->angleSnapIncrement);
    m_angleSnapSpin->setSuffix("°");
    form->addRow("Angle Snapping:", m_angleSnapSpin);

    m_gridCheck = new QCheckBox("Show Grid Dots");
    m_gridCheck->setChecked(m_pageSetup->showGrid);
    form->addRow("Grid Display:", m_gridCheck);

    m_gridSizeSpin = new QDoubleSpinBox();
    m_gridSizeSpin->setRange(5.0, 50.0);
    m_gridSizeSpin->setValue(m_pageSetup->gridSize);
    m_gridSizeSpin->setSuffix(" pt");
    form->addRow("Grid Spacing:", m_gridSizeSpin);

    mainLayout->addLayout(form);

    auto *btnBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btnBox, &QDialogButtonBox::accepted, this, [this] {
        applySettings();
        accept();
    });
    connect(btnBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    mainLayout->addWidget(btnBox);
}

void PreferencesDialog::applySettings() {
    m_style->standardBondLength = m_bondLenSpin->value();
    m_style->lineWidth = m_lineWidthSpin->value();
    m_style->colorMode = (m_colorModeCombo->currentIndex() == 1) ? AtomColorMode::CPK : AtomColorMode::Monochrome;

    m_pageSetup->angleSnapIncrement = m_angleSnapSpin->value();
    m_pageSetup->showGrid = m_gridCheck->isChecked();
    m_pageSetup->gridSize = m_gridSizeSpin->value();

    emit themeChanged(m_themeCombo->currentIndex() == 0);
    emit preferencesApplied();
}

} // namespace MolForge
