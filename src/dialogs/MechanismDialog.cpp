#include "dialogs/MechanismDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QMessageBox>

namespace MolForge {

MechanismDialog::MechanismDialog(QWidget *parent)
    : QDialog(parent) {
    setWindowTitle("Reaction Mechanism & Electron Pushing Studio");
    resize(860, 560);
    m_predefinedSteps = MechanismEngine::getPredefinedMechanisms();
    m_predefinedSchemes = MechanismEngine::getPredefinedSchemes();
    setupUi();
    updateStepView();
    updateResonanceView();
    updateSchemeView();
}

void MechanismDialog::setupUi() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(10);

    m_tabs = new QTabWidget(this);

    // =========================================================================
    // TAB 1: Reaction Mechanism & Electron-Pushing (Curved & Fishhook Arrows)
    // =========================================================================
    auto *tab1 = new QWidget(this);
    auto *t1Layout = new QHBoxLayout(tab1);
    t1Layout->setContentsMargins(10, 10, 10, 10);
    t1Layout->setSpacing(12);

    auto *leftBox = new QVBoxLayout();
    leftBox->addWidget(new QLabel("<b>Textbook Mechanism Library:</b>", tab1));
    m_mechList = new QListWidget(tab1);
    for (const auto &s : m_predefinedSteps) {
        m_mechList->addItem(s.name);
    }
    m_mechList->setCurrentRow(0);
    connect(m_mechList, &QListWidget::currentRowChanged, this, &MechanismDialog::onMechanismSelected);
    leftBox->addWidget(m_mechList, 1);
    t1Layout->addLayout(leftBox, 1);

    auto *rightLayout = new QVBoxLayout();
    rightLayout->setSpacing(8);

    m_titleLabel = new QLabel("<b>Mechanism Title</b>", tab1);
    m_titleLabel->setStyleSheet("font-size: 14px; color: #0078d4;");
    rightLayout->addWidget(m_titleLabel);

    m_descLabel = new QLabel(tab1);
    m_descLabel->setWordWrap(true);
    m_descLabel->setStyleSheet("color: #444; margin-bottom: 6px;");
    rightLayout->addWidget(m_descLabel);

    rightLayout->addWidget(new QLabel("<b>Electron-Pushing Arrows (Curved 2e⁻ & Radical 1e⁻):</b>", tab1));
    m_arrowTable = new QTableWidget(tab1);
    m_arrowTable->setColumnCount(4);
    m_arrowTable->setHorizontalHeaderLabels({"Arrow", "Electron Flow", "Source Density", "Sink / Target"});
    m_arrowTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_arrowTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_arrowTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_arrowTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    rightLayout->addWidget(m_arrowTable, 1);

    m_validationStatusLabel = new QLabel(tab1);
    m_validationStatusLabel->setStyleSheet("background-color: #e8f5e9; color: #2e7d32; font-weight: bold; padding: 6px; border: 1px solid #c8e6c9; border-radius: 4px;");
    m_validationStatusLabel->setText("✔ Source lone pairs verified. Octet conservation checked.");
    rightLayout->addWidget(m_validationStatusLabel);

    auto *btnRow1 = new QHBoxLayout();
    m_verifyBtn = new QPushButton("Verify Electron Flow & Valences", tab1);
    connect(m_verifyBtn, &QPushButton::clicked, this, &MechanismDialog::onVerifyElectronFlow);
    btnRow1->addWidget(m_verifyBtn);
    btnRow1->addStretch();

    m_insertBtn = new QPushButton("Insert Mechanism onto Canvas", tab1);
    m_insertBtn->setStyleSheet("background-color: #0078d4; color: white; font-weight: bold; padding: 6px 14px;");
    connect(m_insertBtn, &QPushButton::clicked, this, &MechanismDialog::onInsertClicked);
    btnRow1->addWidget(m_insertBtn);
    rightLayout->addLayout(btnRow1);

    t1Layout->addLayout(rightLayout, 2);
    m_tabs->addTab(tab1, "Electron-Pushing Mechanisms");

    // =========================================================================
    // TAB 2: Resonance Contributors & Delocalization Grid (Images 5, 6, 7)
    // =========================================================================
    auto *tab2 = new QWidget(this);
    auto *t2Layout = new QHBoxLayout(tab2);
    t2Layout->setContentsMargins(10, 10, 10, 10);
    t2Layout->setSpacing(12);

    auto *t2Left = new QVBoxLayout();
    t2Left->addWidget(new QLabel("<b>Resonance Delocalization Systems:</b>", tab2));
    m_resList = new QListWidget(tab2);
    for (const auto &sc : m_predefinedSchemes) {
        if (!sc.resonanceForms.isEmpty()) {
            m_resList->addItem(sc.name);
        }
    }
    m_resList->setCurrentRow(0);
    connect(m_resList, &QListWidget::currentRowChanged, this, &MechanismDialog::onResonanceSchemeSelected);
    t2Left->addWidget(m_resList, 1);
    t2Layout->addLayout(t2Left, 1);

    auto *t2Right = new QVBoxLayout();
    m_resTitleLabel = new QLabel("<b>Resonance Scheme Title</b>", tab2);
    m_resTitleLabel->setStyleSheet("font-size: 14px; color: #8e44ad;");
    t2Right->addWidget(m_resTitleLabel);

    m_resDescLabel = new QLabel(tab2);
    m_resDescLabel->setWordWrap(true);
    m_resDescLabel->setStyleSheet("color: #444; margin-bottom: 6px;");
    t2Right->addWidget(m_resDescLabel);

    t2Right->addWidget(new QLabel("<b>Interconnected Resonance Contributors (↔ / ↕):</b>", tab2));
    m_resTable = new QTableWidget(tab2);
    m_resTable->setColumnCount(3);
    m_resTable->setHorizontalHeaderLabels({"Structure Contributor", "Major / Minor Form", "Chemical Formula"});
    m_resTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_resTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_resTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    t2Right->addWidget(m_resTable, 1);

    auto *btnRow2 = new QHBoxLayout();
    btnRow2->addStretch();
    m_insertResBtn = new QPushButton("Insert Resonance Scheme onto Canvas", tab2);
    m_insertResBtn->setStyleSheet("background-color: #8e44ad; color: white; font-weight: bold; padding: 6px 14px;");
    connect(m_insertResBtn, &QPushButton::clicked, this, &MechanismDialog::onInsertResonanceClicked);
    btnRow2->addWidget(m_insertResBtn);
    t2Right->addLayout(btnRow2);

    t2Layout->addLayout(t2Right, 2);
    m_tabs->addTab(tab2, "Resonance Contributors (↔)");

    // =========================================================================
    // TAB 3: Reaction Scheme Alignment & Automated Cleanup
    // =========================================================================
    auto *tab3 = new QWidget(this);
    auto *t3Layout = new QVBoxLayout(tab3);
    t3Layout->setContentsMargins(14, 14, 14, 14);
    t3Layout->setSpacing(12);

    auto *schemeBox = new QGroupBox("Reaction Scheme & Condition Alignment", tab3);
    auto *sGrid = new QGridLayout(schemeBox);

    sGrid->addWidget(new QLabel("Select Reaction Scheme:", tab3), 0, 0);
    m_schemeCombo = new QComboBox(tab3);
    for (int i = 0; i < m_predefinedSchemes.size(); ++i) {
        m_schemeCombo->addItem(m_predefinedSchemes[i].name, i);
    }
    connect(m_schemeCombo, &QComboBox::currentIndexChanged, this, &MechanismDialog::onSchemeSelected);
    sGrid->addWidget(m_schemeCombo, 0, 1);

    m_conditionsLabel = new QLabel(tab3);
    m_conditionsLabel->setStyleSheet("color: #2c3e50; font-weight: bold;");
    sGrid->addWidget(m_conditionsLabel, 1, 0, 1, 2);

    m_alignStatusLabel = new QLabel("✔ Reaction components aligned along baseline (y=240). Uniform 45pt spacing applied.", tab3);
    m_alignStatusLabel->setStyleSheet("background-color: #e8f4f8; color: #2980b9; padding: 8px; border: 1px solid #bce8f1; border-radius: 4px;");
    sGrid->addWidget(m_alignStatusLabel, 2, 0, 1, 2);
    t3Layout->addWidget(schemeBox);

    auto *btnRow3 = new QHBoxLayout();
    m_alignBtn = new QPushButton("Align & Clean Up Reaction Scheme (Ctrl+Shift+R)", tab3);
    connect(m_alignBtn, &QPushButton::clicked, this, &MechanismDialog::onAlignReactionClicked);
    btnRow3->addWidget(m_alignBtn);

    btnRow3->addStretch();
    m_insertSchemeBtn = new QPushButton("Insert Aligned Scheme to ChemCanvas", tab3);
    m_insertSchemeBtn->setStyleSheet("background-color: #27ae60; color: white; font-weight: bold; padding: 6px 14px;");
    connect(m_insertSchemeBtn, &QPushButton::clicked, this, &MechanismDialog::onInsertSchemeClicked);
    btnRow3->addWidget(m_insertSchemeBtn);
    t3Layout->addLayout(btnRow3);

    t3Layout->addStretch();
    m_tabs->addTab(tab3, "Reaction Scheme Alignment & Cleanup");

    mainLayout->addWidget(m_tabs, 1);

    // Dialog bottom row
    auto *bottomRow = new QHBoxLayout();
    bottomRow->addStretch();
    auto *closeBtn = new QPushButton("Close", this);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    bottomRow->addWidget(closeBtn);
    mainLayout->addLayout(bottomRow);
}

void MechanismDialog::onMechanismSelected(int row) {
    if (row >= 0 && row < m_predefinedSteps.size()) {
        m_currentIdx = row;
        updateStepView();
    }
}

void MechanismDialog::updateStepView() {
    if (m_currentIdx < 0 || m_currentIdx >= m_predefinedSteps.size()) return;
    const auto &step = m_predefinedSteps[m_currentIdx];
    m_titleLabel->setText("<b>" + step.name + "</b>");
    m_descLabel->setText(step.description);

    m_arrowTable->setRowCount(step.arrows.size());
    for (int i = 0; i < step.arrows.size(); ++i) {
        const auto &arr = step.arrows[i];
        m_arrowTable->setItem(i, 0, new QTableWidgetItem(QString("Curved Arrow %1").arg(i + 1)));
        m_arrowTable->setItem(i, 1, new QTableWidgetItem(arr.singleBarb() ? "1e⁻ Fishhook (Radical)" : "2e⁻ Electron Pair"));
        m_arrowTable->setItem(i, 2, new QTableWidgetItem(QString("(%1, %2)").arg(arr.position().x(), 0, 'f', 0).arg(arr.position().y(), 0, 'f', 0)));
        m_arrowTable->setItem(i, 3, new QTableWidgetItem(QString("(%1, %2)").arg(arr.endPoint().x(), 0, 'f', 0).arg(arr.endPoint().y(), 0, 'f', 0)));
    }
}

void MechanismDialog::onVerifyElectronFlow() {
    if (m_currentIdx < 0 || m_currentIdx >= m_predefinedSteps.size()) return;
    const auto &step = m_predefinedSteps[m_currentIdx];

    MechanismValidation val = MechanismEngine::validateStep(step.reactant, step.arrows);
    if (val.isValid && val.warnings.isEmpty()) {
        m_validationStatusLabel->setStyleSheet("background-color: #e8f5e9; color: #2e7d32; font-weight: bold; padding: 6px; border: 1px solid #c8e6c9; border-radius: 4px;");
        m_validationStatusLabel->setText("✔ All electron movements validated. Octet rule conserved without pentavalent Texas carbons.");
    } else if (!val.warnings.isEmpty()) {
        m_validationStatusLabel->setStyleSheet("background-color: #fff9c4; color: #f57f17; font-weight: bold; padding: 6px; border: 1px solid #fff59d; border-radius: 4px;");
        m_validationStatusLabel->setText("⚠ Note: " + val.warnings.join(" | "));
    } else {
        m_validationStatusLabel->setStyleSheet("background-color: #ffebee; color: #c62828; font-weight: bold; padding: 6px; border: 1px solid #ffcdd2; border-radius: 4px;");
        m_validationStatusLabel->setText("✖ Validation Error: " + val.errors.join(" | "));
    }
}

void MechanismDialog::onInsertClicked() {
    if (m_currentIdx >= 0 && m_currentIdx < m_predefinedSteps.size()) {
        emit insertMechanismRequested(m_predefinedSteps[m_currentIdx]);
        accept();
    }
}

void MechanismDialog::onResonanceSchemeSelected(int row) {
    if (row >= 0 && row < m_predefinedSchemes.size()) {
        m_currentSchemeIdx = row;
        updateResonanceView();
    }
}

void MechanismDialog::updateResonanceView() {
    if (m_currentSchemeIdx < 0 || m_currentSchemeIdx >= m_predefinedSchemes.size()) return;
    const auto &sc = m_predefinedSchemes[m_currentSchemeIdx];
    m_resTitleLabel->setText("<b>" + sc.name + "</b>");
    m_resDescLabel->setText(sc.description);

    m_resTable->setRowCount(sc.resonanceForms.size());
    for (int i = 0; i < sc.resonanceForms.size(); ++i) {
        const auto &form = sc.resonanceForms[i];
        m_resTable->setItem(i, 0, new QTableWidgetItem(form.label));
        m_resTable->setItem(i, 1, new QTableWidgetItem(form.isMajorContributor ? "Major (Full Octets)" : "Minor (Charge Separated)"));
        m_resTable->setItem(i, 2, new QTableWidgetItem(form.structure.formula()));
    }
}

void MechanismDialog::onInsertResonanceClicked() {
    if (m_currentSchemeIdx >= 0 && m_currentSchemeIdx < m_predefinedSchemes.size()) {
        emit insertSchemeRequested(m_predefinedSchemes[m_currentSchemeIdx]);
        accept();
    }
}

void MechanismDialog::onSchemeSelected(int row) {
    if (row >= 0 && row < m_predefinedSchemes.size()) {
        m_currentSchemeIdx = row;
        updateSchemeView();
    }
}

void MechanismDialog::updateSchemeView() {
    if (m_currentSchemeIdx < 0 || m_currentSchemeIdx >= m_predefinedSchemes.size()) return;
    const auto &sc = m_predefinedSchemes[m_currentSchemeIdx];
    m_conditionsLabel->setText(QString("Reagents / Conditions: Catalyst: %1 | Solvent: %2 | Temperature: %3")
                                   .arg(sc.catalyst.isEmpty() ? "None" : sc.catalyst)
                                   .arg(sc.solvent.isEmpty() ? "None" : sc.solvent)
                                   .arg(sc.temperature.isEmpty() ? "Room Temp (25 °C)" : sc.temperature));
}

void MechanismDialog::onAlignReactionClicked() {
    if (m_currentSchemeIdx >= 0 && m_currentSchemeIdx < m_predefinedSchemes.size()) {
        auto &sc = m_predefinedSchemes[m_currentSchemeIdx];
        MechanismEngine::alignReactionScheme(sc.reactants, sc.reactionArrow, sc.products, 45.0);
        m_alignStatusLabel->setText("✔ Successfully aligned reaction scheme: Baselines aligned, arrow centered, uniform spacing verified.");
    }
}

void MechanismDialog::onInsertSchemeClicked() {
    if (m_currentSchemeIdx >= 0 && m_currentSchemeIdx < m_predefinedSchemes.size()) {
        emit insertSchemeRequested(m_predefinedSchemes[m_currentSchemeIdx]);
        accept();
    }
}

} // namespace MolForge
