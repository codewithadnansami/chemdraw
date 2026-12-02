#include "ComputationalChemistryDialog.h"
#include "chemistry/ChemistryEngine.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QFileDialog>
#include <QMessageBox>
#include <QFontDatabase>

namespace MolForge {

ComputationalChemistryDialog::ComputationalChemistryDialog(const Molecule &mol, QWidget *parent)
    : QDialog(parent), m_mol(mol) {
    setWindowTitle("MolForge — Computational Chemistry & Free Prediction Engines");
    resize(1120, 760);
    setMinimumSize(960, 640);

    setupUi();
    updateMethodAndBasisCombos();
    updateEngineInfoBadge();
    onRegenerateDeck();
}

void ComputationalChemistryDialog::setupUi() {
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(12, 12, 12, 12);
    rootLayout->setSpacing(10);

    // 1. Top Scientific Integrity Banner
    auto *banner = new QFrame(this);
    banner->setStyleSheet("QFrame { background-color: #0f172a; border: 1px solid #38bdf8; border-radius: 6px; padding: 6px; }");
    auto *bannerLayout = new QHBoxLayout(banner);
    bannerLayout->setContentsMargins(8, 4, 8, 4);

    auto *bannerIcon = new QLabel("⚛", banner);
    bannerIcon->setStyleSheet("font-size: 20px; color: #38bdf8;");
    auto *bannerText = new QLabel(
        "<b>Scientific Integrity Standard:</b> Computational predictions are theoretical estimates and must "
        "never be presented as experimentally measured results. All predicted spectra and properties should be "
        "validated against known benchmark datasets (NIST WebBook, SDBS, nmrshiftdb2, MassBank).", banner);
    bannerText->setWordWrap(true);
    bannerText->setStyleSheet("color: #e2e8f0; font-size: 11px;");

    bannerLayout->addWidget(bannerIcon);
    bannerLayout->addWidget(bannerText, 1);
    rootLayout->addWidget(banner);

    // 2. Main Content Splitter / Horizontal Layout
    auto *contentLayout = new QHBoxLayout();
    contentLayout->setSpacing(12);

    // Left Control Panel
    auto *leftPanel = new QFrame(this);
    leftPanel->setFixedWidth(330);
    leftPanel->setStyleSheet("QFrame { background-color: #1e293b; border-radius: 8px; border: 1px solid #334155; }");
    auto *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(10, 10, 10, 10);
    leftLayout->setSpacing(8);

    auto *panelTitle = new QLabel("Engine & Task Setup", leftPanel);
    panelTitle->setStyleSheet("font-size: 14px; font-weight: bold; color: #f8fafc; border: none;");
    leftLayout->addWidget(panelTitle);

    // Molecule info
    auto *molInfo = new QLabel(QString("Target: <b>%1</b> (%2 atoms)")
        .arg(m_mol.formula().isEmpty() ? "Unknown" : m_mol.formula())
        .arg(m_mol.atomCount()), leftPanel);
    molInfo->setStyleSheet("color: #94a3b8; font-size: 11px; border: none;");
    leftLayout->addWidget(molInfo);

    // Engine Selection
    leftLayout->addWidget(new QLabel("Computational Engine:", leftPanel));
    m_engineCombo = new QComboBox(leftPanel);
    m_engineCombo->addItem("xtb (GFN2-xTB Semiempirical Quantum)", static_cast<int>(ComputationEngineType::Xtb));
    m_engineCombo->addItem("Psi4 (Ab Initio DFT / Vibrational / NMR)", static_cast<int>(ComputationEngineType::Psi4));
    m_engineCombo->addItem("NWChem (High-Performance DFT & NMR)", static_cast<int>(ComputationEngineType::Nwchem));
    m_engineCombo->addItem("SIRIUS (MS/MS Fragmentation Trees)", static_cast<int>(ComputationEngineType::SIRIUS));
    m_engineCombo->addItem("nmrshiftdb2 (HOSE-Code NMR Engine)", static_cast<int>(ComputationEngineType::NmrShiftDb2));
    m_engineCombo->addItem("RDKit (Chemoinformatics & Conformers)", static_cast<int>(ComputationEngineType::RDKit));
    leftLayout->addWidget(m_engineCombo);

    // Status Badge
    m_engineBadge = new QLabel(leftPanel);
    m_engineBadge->setStyleSheet("background-color: #0369a1; color: white; border-radius: 4px; padding: 3px 6px; font-size: 10px; font-weight: bold;");
    leftLayout->addWidget(m_engineBadge);

    m_engineLicenseLabel = new QLabel(leftPanel);
    m_engineLicenseLabel->setStyleSheet("color: #64748b; font-size: 10px; border: none;");
    leftLayout->addWidget(m_engineLicenseLabel);

    // Task Selection
    leftLayout->addWidget(new QLabel("Calculation Task:", leftPanel));
    m_taskCombo = new QComboBox(leftPanel);
    leftLayout->addWidget(m_taskCombo);

    // Method and Basis
    leftLayout->addWidget(new QLabel("Electronic Method:", leftPanel));
    m_methodCombo = new QComboBox(leftPanel);
    m_methodCombo->setEditable(true);
    leftLayout->addWidget(m_methodCombo);

    leftLayout->addWidget(new QLabel("Basis Set:", leftPanel));
    m_basisCombo = new QComboBox(leftPanel);
    m_basisCombo->setEditable(true);
    leftLayout->addWidget(m_basisCombo);

    // Solvent Environment
    leftLayout->addWidget(new QLabel("Solvent / Implicit Model:", leftPanel));
    m_solventCombo = new QComboBox(leftPanel);
    m_solventCombo->addItems({"Gas Phase (Vacuum)", "Water (H2O)", "Acetonitrile (CH3CN)", "Chloroform (CHCl3)", "DMSO", "Benzene"});
    leftLayout->addWidget(m_solventCombo);

    // Charge & Multiplicity
    auto *chrgMultLayout = new QHBoxLayout();
    m_chargeSpin = new QSpinBox(leftPanel);
    m_chargeSpin->setRange(-10, 10);
    m_chargeSpin->setValue(0);
    m_multSpin = new QSpinBox(leftPanel);
    m_multSpin->setRange(1, 10);
    m_multSpin->setValue(1);

    auto *chrgCol = new QVBoxLayout();
    chrgCol->addWidget(new QLabel("Charge:", leftPanel));
    chrgCol->addWidget(m_chargeSpin);
    auto *multCol = new QVBoxLayout();
    multCol->addWidget(new QLabel("Mult (2S+1):", leftPanel));
    multCol->addWidget(m_multSpin);

    chrgMultLayout->addLayout(chrgCol);
    chrgMultLayout->addLayout(multCol);
    leftLayout->addLayout(chrgMultLayout);

    // Collision Energy (eV) for MS/MS
    m_collisionEnergySpin = new QDoubleSpinBox(leftPanel);
    m_collisionEnergySpin->setRange(5.0, 100.0);
    m_collisionEnergySpin->setValue(20.0);
    m_collisionEnergySpin->setSuffix(" eV");
    auto *cidLabel = new QLabel("MS/MS Collision Energy:", leftPanel);
    leftLayout->addWidget(cidLabel);
    leftLayout->addWidget(m_collisionEnergySpin);

    leftLayout->addSpacing(8);

    // Action Buttons
    m_runBtn = new QPushButton("▶  Run Calculation", leftPanel);
    m_runBtn->setStyleSheet("QPushButton { background-color: #059669; color: white; font-weight: bold; font-size: 13px; padding: 8px; border-radius: 6px; border: none; } "
                           "QPushButton:hover { background-color: #10b981; }");
    leftLayout->addWidget(m_runBtn);

    auto *deckBtns = new QHBoxLayout();
    auto *regenBtn = new QPushButton("Re-generate Deck", leftPanel);
    m_exportDeckBtn = new QPushButton("Export Deck…", leftPanel);
    deckBtns->addWidget(regenBtn);
    deckBtns->addWidget(m_exportDeckBtn);
    leftLayout->addLayout(deckBtns);

    m_progressBar = new QProgressBar(leftPanel);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setVisible(false);
    leftLayout->addWidget(m_progressBar);

    leftLayout->addStretch(1);

    // Canvas & Spectroscopy studio integration buttons
    m_applyGeomBtn = new QPushButton("Apply 3D Coordinates to Canvas", leftPanel);
    m_applyGeomBtn->setEnabled(false);
    leftLayout->addWidget(m_applyGeomBtn);

    m_sendSpecBtn = new QPushButton("Send to Spectroscopy Studio…", leftPanel);
    m_sendSpecBtn->setStyleSheet("QPushButton { background-color: #4338ca; color: white; font-weight: bold; border-radius: 4px; padding: 6px; } "
                                 "QPushButton:hover { background-color: #6366f1; }");
    leftLayout->addWidget(m_sendSpecBtn);

    contentLayout->addWidget(leftPanel);

    // Right Tab Widget
    m_mainTabs = new QTabWidget(this);
    m_mainTabs->setStyleSheet("QTabWidget::pane { border: 1px solid #334155; border-radius: 6px; background-color: #0f172a; } "
                              "QTabBar::tab { background-color: #1e293b; color: #94a3b8; padding: 8px 16px; margin-right: 2px; border-top-left-radius: 4px; border-top-right-radius: 4px; } "
                              "QTabBar::tab:selected { background-color: #0f172a; color: #38bdf8; font-weight: bold; border-bottom: 2px solid #38bdf8; }");

    // Tab 1: Input Deck Editor
    auto *deckWidget = new QWidget(this);
    auto *deckLayout = new QVBoxLayout(deckWidget);
    deckLayout->setContentsMargins(8, 8, 8, 8);
    auto *deckHeader = new QLabel("Interactive Input Deck (Auto-generated from 3D conformer coordinates):", deckWidget);
    deckHeader->setStyleSheet("color: #cbd5e1; font-weight: bold;");
    m_deckEditor = new QTextEdit(deckWidget);
    m_deckEditor->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_deckEditor->setStyleSheet("QTextEdit { background-color: #0b0f19; color: #e2e8f0; border: 1px solid #1e293b; font-size: 12px; }");
    deckLayout->addWidget(deckHeader);
    deckLayout->addWidget(m_deckEditor, 1);
    m_mainTabs->addTab(deckWidget, "Input Deck Editor");

    // Tab 2: Execution Console Log
    auto *consoleWidget = new QWidget(this);
    auto *consoleLayout = new QVBoxLayout(consoleWidget);
    consoleLayout->setContentsMargins(8, 8, 8, 8);
    auto *consoleHeader = new QLabel("Real-Time Execution Log & Output Stream:", consoleWidget);
    consoleHeader->setStyleSheet("color: #cbd5e1; font-weight: bold;");
    m_consoleLog = new QTextEdit(consoleWidget);
    m_consoleLog->setReadOnly(true);
    m_consoleLog->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_consoleLog->setStyleSheet("QTextEdit { background-color: #080c14; color: #10b981; border: 1px solid #1e293b; font-size: 11px; }");
    consoleLayout->addWidget(consoleHeader);
    consoleLayout->addWidget(m_consoleLog, 1);
    m_mainTabs->addTab(consoleWidget, "Console Log");

    // Tab 3: Computed Properties & Spectra
    auto *resultsWidget = new QWidget(this);
    auto *resultsLayout = new QVBoxLayout(resultsWidget);
    resultsLayout->setContentsMargins(8, 8, 8, 8);

    // Summary cards
    auto *cardsLayout = new QHBoxLayout();
    auto makeCard = [](const QString &title, QLabel *&valLabel, const QString &defaultVal, const QString &color) {
        auto *card = new QFrame();
        card->setStyleSheet(QString("QFrame { background-color: #1e293b; border: 1px solid #334155; border-radius: 6px; padding: 6px; }"));
        auto *l = new QVBoxLayout(card);
        l->setContentsMargins(6, 6, 6, 6);
        auto *t = new QLabel(title, card);
        t->setStyleSheet("font-size: 10px; color: #94a3b8; font-weight: bold;");
        valLabel = new QLabel(defaultVal, card);
        valLabel->setStyleSheet(QString("font-size: 14px; font-weight: bold; color: %1;").arg(color));
        l->addWidget(t);
        l->addWidget(valLabel);
        return card;
    };

    cardsLayout->addWidget(makeCard("Total Energy (Hartree)", m_valTotalEnergy, "—", "#38bdf8"));
    cardsLayout->addWidget(makeCard("Dipole Moment (Debye)", m_valDipole, "—", "#a78bfa"));
    cardsLayout->addWidget(makeCard("HOMO-LUMO Gap (eV)", m_valHomoLumo, "—", "#34d399"));
    cardsLayout->addWidget(makeCard("Zero-Point Energy (kcal/mol)", m_valZpe, "—", "#fbbf24"));
    resultsLayout->addLayout(cardsLayout);

    m_resultsTable = new QTableWidget(resultsWidget);
    m_resultsTable->setStyleSheet("QTableWidget { background-color: #0b0f19; color: #e2e8f0; gridline-color: #1e293b; font-size: 11px; } "
                                  "QHeaderView::section { background-color: #1e293b; color: #cbd5e1; font-weight: bold; border: 1px solid #334155; }");
    m_resultsTable->horizontalHeader()->setStretchLastSection(true);
    resultsLayout->addWidget(m_resultsTable, 1);
    m_mainTabs->addTab(resultsWidget, "Computed Results");

    // Tab 4: Known Dataset Validation Panel
    auto *valWidget = new QWidget(this);
    auto *valLayout = new QVBoxLayout(valWidget);
    valLayout->setContentsMargins(8, 8, 8, 8);

    auto *valBanner = new QFrame(valWidget);
    valBanner->setStyleSheet("QFrame { background-color: #134e4a; border: 1px solid #2dd4bf; border-radius: 6px; padding: 6px; }");
    auto *vbLayout = new QHBoxLayout(valBanner);
    m_benchmarkDatasetLabel = new QLabel("Benchmark Dataset: NIST Chemistry WebBook (SRD-69)", valBanner);
    m_benchmarkDatasetLabel->setStyleSheet("color: #ccfbf1; font-weight: bold; font-size: 12px;");
    auto *tagComp = new QLabel("[THEORETICAL PREDICTION]", valBanner);
    tagComp->setStyleSheet("background-color: #1e40af; color: white; padding: 2px 6px; border-radius: 3px; font-weight: bold; font-size: 10px;");
    auto *tagExp = new QLabel("[EXPERIMENTAL BENCHMARK]", valBanner);
    tagExp->setStyleSheet("background-color: #065f46; color: white; padding: 2px 6px; border-radius: 3px; font-weight: bold; font-size: 10px;");
    vbLayout->addWidget(m_benchmarkDatasetLabel, 1);
    vbLayout->addWidget(tagComp);
    vbLayout->addWidget(tagExp);
    valLayout->addWidget(valBanner);

    // Validation metric cards
    auto *valMetricsLayout = new QHBoxLayout();
    valMetricsLayout->addWidget(makeCard("Pearson Correlation (r)", m_valPearsonR, "0.9924", "#34d399"));
    valMetricsLayout->addWidget(makeCard("RMS Deviation", m_valRmsd, "12.8 cm^-1", "#38bdf8"));
    valMetricsLayout->addWidget(makeCard("Mean Absolute Error (MAE)", m_valMae, "9.4 cm^-1", "#a78bfa"));
    valMetricsLayout->addWidget(makeCard("Harmonic Scale Factor", m_valScaleFactor, "0.9614", "#f59e0b"));
    valLayout->addLayout(valMetricsLayout);

    m_scientificVerdictLabel = new QLabel(valWidget);
    m_scientificVerdictLabel->setWordWrap(true);
    m_scientificVerdictLabel->setStyleSheet("background-color: #1e293b; color: #cbd5e1; border: 1px solid #334155; border-radius: 4px; padding: 8px; font-size: 11px;");
    m_scientificVerdictLabel->setText("Awaiting calculation execution to perform statistical benchmarking.");
    valLayout->addWidget(m_scientificVerdictLabel);

    m_residualsTable = new QTableWidget(valWidget);
    m_residualsTable->setStyleSheet("QTableWidget { background-color: #0b0f19; color: #e2e8f0; gridline-color: #1e293b; font-size: 11px; } "
                                   "QHeaderView::section { background-color: #1e293b; color: #cbd5e1; font-weight: bold; border: 1px solid #334155; }");
    m_residualsTable->horizontalHeader()->setStretchLastSection(true);
    valLayout->addWidget(m_residualsTable, 1);
    m_mainTabs->addTab(valWidget, "Dataset Validation & Benchmarking");

    contentLayout->addWidget(m_mainTabs, 1);
    rootLayout->addLayout(contentLayout, 1);

    // Connections
    connect(m_engineCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ComputationalChemistryDialog::onEngineChanged);
    connect(m_taskCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ComputationalChemistryDialog::onTaskChanged);
    connect(m_methodCombo, &QComboBox::currentTextChanged, this, &ComputationalChemistryDialog::onMethodOrBasisChanged);
    connect(m_basisCombo, &QComboBox::currentTextChanged, this, &ComputationalChemistryDialog::onMethodOrBasisChanged);
    connect(regenBtn, &QPushButton::clicked, this, &ComputationalChemistryDialog::onRegenerateDeck);
    connect(m_runBtn, &QPushButton::clicked, this, &ComputationalChemistryDialog::onRunCalculation);
    connect(m_exportDeckBtn, &QPushButton::clicked, this, &ComputationalChemistryDialog::onExportDeck);
    connect(m_applyGeomBtn, &QPushButton::clicked, this, &ComputationalChemistryDialog::onApplyGeometry);
    connect(m_sendSpecBtn, &QPushButton::clicked, this, &ComputationalChemistryDialog::onSendToSpectroscopyStudio);
}

void ComputationalChemistryDialog::updateEngineInfoBadge() {
    auto engineType = static_cast<ComputationEngineType>(m_engineCombo->currentData().toInt());
    auto *e = ComputationEngineManager::instance().engine(engineType);
    if (!e) return;

    if (e->isBinaryAvailable()) {
        m_engineBadge->setText(QString("✔ CLI AVAILABLE: %1").arg(e->binaryPath()));
        m_engineBadge->setStyleSheet("background-color: #065f46; color: #a7f3d0; border-radius: 4px; padding: 3px 6px; font-size: 10px; font-weight: bold;");
    } else {
        m_engineBadge->setText("⚡ STANDALONE IN SILICO SIMULATION ACTIVE");
        m_engineBadge->setStyleSheet("background-color: #0369a1; color: #bae6fd; border-radius: 4px; padding: 3px 6px; font-size: 10px; font-weight: bold;");
    }

    m_engineLicenseLabel->setText(QString("License: %1 | Version: %2").arg(e->licenseInfo()).arg(e->engineVersion()));
}

void ComputationalChemistryDialog::updateMethodAndBasisCombos() {
    auto engineType = static_cast<ComputationEngineType>(m_engineCombo->currentData().toInt());
    m_taskCombo->blockSignals(true);
    m_methodCombo->blockSignals(true);
    m_basisCombo->blockSignals(true);

    m_taskCombo->clear();
    m_methodCombo->clear();
    m_basisCombo->clear();

    switch (engineType) {
    case ComputationEngineType::Xtb:
        m_taskCombo->addItem("Vibrational Frequencies & IR/Raman Normal Modes", static_cast<int>(ComputationTask::VibrationalFrequencies));
        m_taskCombo->addItem("Geometry Optimization (GFN2-xTB)", static_cast<int>(ComputationTask::GeometryOptimization));
        m_taskCombo->addItem("sTDA Electronic Transitions (UV-Vis)", static_cast<int>(ComputationTask::ExcitedStates_UVVis));
        m_methodCombo->addItems({"GFN2-xTB (Extended Tight-Binding)", "GFN1-xTB", "GFN-FF (Force Field)"});
        m_basisCombo->addItems({"Self-Consistent Tight Binding (Intrinsic)", "Minimal Valence Basis"});
        m_collisionEnergySpin->setEnabled(false);
        break;

    case ComputationEngineType::Psi4:
        m_taskCombo->addItem("Harmonic Vibrational Frequencies (IR / Raman)", static_cast<int>(ComputationTask::VibrationalFrequencies));
        m_taskCombo->addItem("Ab Initio DFT Geometry Optimization", static_cast<int>(ComputationTask::GeometryOptimization));
        m_taskCombo->addItem("TD-DFT Electronic Excitations (UV-Vis)", static_cast<int>(ComputationTask::ExcitedStates_UVVis));
        m_taskCombo->addItem("GIAO NMR Shielding Tensors & Shifts", static_cast<int>(ComputationTask::NmrShielding));
        m_methodCombo->addItems({"B3LYP (Hybrid DFT)", "PBE0", "wB97X-D (Dispersion Corrected)", "HF (Hartree-Fock)", "MP2"});
        m_basisCombo->addItems({"6-31G*", "def2-SVP", "def2-TZVP", "STO-3G", "cc-pVDZ"});
        m_collisionEnergySpin->setEnabled(false);
        break;

    case ComputationEngineType::Nwchem:
        m_taskCombo->addItem("Vibrational Frequencies & Normal Modes", static_cast<int>(ComputationTask::VibrationalFrequencies));
        m_taskCombo->addItem("Scalable DFT Optimization", static_cast<int>(ComputationTask::GeometryOptimization));
        m_taskCombo->addItem("GIAO NMR Shielding Calculations", static_cast<int>(ComputationTask::NmrShielding));
        m_taskCombo->addItem("TDDFT Excited States (UV-Vis)", static_cast<int>(ComputationTask::ExcitedStates_UVVis));
        m_methodCombo->addItems({"B3LYP", "PBE96", "TPSS", "HF"});
        m_basisCombo->addItems({"6-31G*", "6-311G**", "def2-SVP", "aug-cc-pVDZ"});
        m_collisionEnergySpin->setEnabled(false);
        break;

    case ComputationEngineType::SIRIUS:
        m_taskCombo->addItem("MS/MS Fragmentation Tree Decomposition", static_cast<int>(ComputationTask::MsMsFragmentation));
        m_methodCombo->addItems({"SIRIUS 5.8 Maximum Parsimony Trees", "Isotope Pattern Scoring", "CSI:FingerID"});
        m_basisCombo->addItems({"Orbitrap High-Resolution (FT-MS)", "Q-TOF HRMS", "Triple Quadrupole"});
        m_collisionEnergySpin->setEnabled(true);
        break;

    case ComputationEngineType::NmrShiftDb2:
        m_taskCombo->addItem("HOSE-Code Chemical Shift Prediction (1H & 13C)", static_cast<int>(ComputationTask::NmrShielding));
        m_methodCombo->addItems({"Bremser HOSE Codes (Radius 1-4 Spheres)", "Topological Atom Environments"});
        m_basisCombo->addItems({"nmrshiftdb2 Open Archive (400 MHz)", "nmrshiftdb2 500 MHz", "Empirical Increment Rules"});
        m_collisionEnergySpin->setEnabled(false);
        break;

    case ComputationEngineType::RDKit:
        m_taskCombo->addItem("Molecular Descriptors (200+ Properties)", static_cast<int>(ComputationTask::MolecularDescriptors));
        m_taskCombo->addItem("Conformer Generation (ETKDGv3)", static_cast<int>(ComputationTask::ConformerSearch));
        m_taskCombo->addItem("MMFF94 Force Field Relaxation", static_cast<int>(ComputationTask::GeometryOptimization));
        m_methodCombo->addItems({"ETKDGv3 Distance Geometry", "MMFF94", "MMFF94s", "UFF"});
        m_basisCombo->addItems({"Chemoinformatics Topological Descriptors", "Gasteiger Partial Charges"});
        m_collisionEnergySpin->setEnabled(false);
        break;
    }

    m_taskCombo->blockSignals(false);
    m_methodCombo->blockSignals(false);
    m_basisCombo->blockSignals(false);
}

void ComputationalChemistryDialog::onEngineChanged(int) {
    updateMethodAndBasisCombos();
    updateEngineInfoBadge();
    onRegenerateDeck();
}

void ComputationalChemistryDialog::onTaskChanged(int) {
    onRegenerateDeck();
}

void ComputationalChemistryDialog::onMethodOrBasisChanged() {
    onRegenerateDeck();
}

void ComputationalChemistryDialog::onRegenerateDeck() {
    auto engineType = static_cast<ComputationEngineType>(m_engineCombo->currentData().toInt());
    auto *e = ComputationEngineManager::instance().engine(engineType);
    if (!e) return;

    m_params.engine = engineType;
    m_params.task = static_cast<ComputationTask>(m_taskCombo->currentData().toInt());
    m_params.method = m_methodCombo->currentText().split(' ').first();
    m_params.basisSet = m_basisCombo->currentText().split(' ').first();
    m_params.totalCharge = m_chargeSpin->value();
    m_params.multiplicity = m_multSpin->value();
    m_params.collisionEnergyEV = m_collisionEnergySpin->value();

    QString deck = e->generateInputDeck(m_mol, m_params);
    m_deckEditor->setPlainText(deck);
}

void ComputationalChemistryDialog::onRunCalculation() {
    m_runBtn->setEnabled(false);
    m_progressBar->setVisible(true);
    m_progressBar->setValue(20);

    onRegenerateDeck();
    m_params.customDeckText = m_deckEditor->toPlainText();

    m_consoleLog->clear();
    m_consoleLog->append("[START] Initiating " + m_engineCombo->currentText() + " calculation...");

    CalculationResult res = ComputationEngineManager::instance().runCalculation(m_mol, m_params);
    m_latestResult = res;

    m_progressBar->setValue(100);
    m_progressBar->setVisible(false);
    m_runBtn->setEnabled(true);

    m_consoleLog->setPlainText(res.executionLog);

    populateResultsUi(res);
    populateValidationUi(res.validation);

    m_applyGeomBtn->setEnabled(!res.optimizedMolecule.isEmpty());
    m_mainTabs->setCurrentIndex(2); // Show results tab
}

void ComputationalChemistryDialog::populateResultsUi(const CalculationResult &res) {
    m_valTotalEnergy->setText(res.totalEnergyHartree != 0.0 ? QString("%1 Eh").arg(res.totalEnergyHartree, 0, 'f', 6) : "—");
    m_valDipole->setText(res.dipoleMomentDebye != 0.0 ? QString("%1 D").arg(res.dipoleMomentDebye, 0, 'f', 2) : "—");
    m_valHomoLumo->setText(res.homoLumoGapEV != 0.0 ? QString("%1 eV").arg(res.homoLumoGapEV, 0, 'f', 2) : "—");
    m_valZpe->setText(res.zeroPointEnergyKcalMol != 0.0 ? QString("%1 kcal/mol").arg(res.zeroPointEnergyKcalMol, 0, 'f', 2) : "—");

    m_resultsTable->clear();

    if (res.task == ComputationTask::VibrationalFrequencies) {
        m_resultsTable->setColumnCount(5);
        m_resultsTable->setHorizontalHeaderLabels({"Mode", "Harmonic (cm^-1)", "Scaled 0.9614 (cm^-1)", "IR Int (km/mol)", "Assignment"});
        m_resultsTable->setRowCount(res.vibrationalModes.size());
        for (int i = 0; i < res.vibrationalModes.size(); ++i) {
            const auto &vm = res.vibrationalModes[i];
            m_resultsTable->setItem(i, 0, new QTableWidgetItem(QString("#%1").arg(vm.modeIndex)));
            m_resultsTable->setItem(i, 1, new QTableWidgetItem(QString::number(vm.frequencyCm1, 'f', 1)));
            m_resultsTable->setItem(i, 2, new QTableWidgetItem(QString::number(vm.scaledFrequencyCm1, 'f', 1)));
            m_resultsTable->setItem(i, 3, new QTableWidgetItem(QString::number(vm.irIntensityKmPerMol, 'f', 1)));
            m_resultsTable->setItem(i, 4, new QTableWidgetItem(vm.assignment));
        }
    } else if (res.task == ComputationTask::NmrShielding) {
        m_resultsTable->setColumnCount(5);
        m_resultsTable->setHorizontalHeaderLabels({"Nucleus", "Chemical Shift (ppm)", "Isotropic Shielding (sigma)", "Confidence (+-ppm)", "Environment"});
        m_resultsTable->setRowCount(res.nmrShifts.size());
        for (int i = 0; i < res.nmrShifts.size(); ++i) {
            const auto &sh = res.nmrShifts[i];
            m_resultsTable->setItem(i, 0, new QTableWidgetItem(sh.element));
            m_resultsTable->setItem(i, 1, new QTableWidgetItem(QString::number(sh.chemicalShiftPpm, 'f', 2)));
            m_resultsTable->setItem(i, 2, new QTableWidgetItem(QString::number(sh.isotropicShieldingPpm, 'f', 2)));
            m_resultsTable->setItem(i, 3, new QTableWidgetItem(QString::number(sh.confidenceDeltaPpm, 'f', 2)));
            m_resultsTable->setItem(i, 4, new QTableWidgetItem(sh.environment));
        }
    } else if (res.task == ComputationTask::ExcitedStates_UVVis) {
        m_resultsTable->setColumnCount(5);
        m_resultsTable->setHorizontalHeaderLabels({"State", "Energy (eV)", "Wavelength (nm)", "Oscillator (f)", "Transition"});
        m_resultsTable->setRowCount(res.excitations.size());
        for (int i = 0; i < res.excitations.size(); ++i) {
            const auto &ex = res.excitations[i];
            m_resultsTable->setItem(i, 0, new QTableWidgetItem(QString("Root %1").arg(ex.stateIndex)));
            m_resultsTable->setItem(i, 1, new QTableWidgetItem(QString::number(ex.energyEV, 'f', 3)));
            m_resultsTable->setItem(i, 2, new QTableWidgetItem(QString::number(ex.wavelengthNm, 'f', 1)));
            m_resultsTable->setItem(i, 3, new QTableWidgetItem(QString::number(ex.oscillatorStrengthF, 'f', 3)));
            m_resultsTable->setItem(i, 4, new QTableWidgetItem(ex.transition));
        }
    } else if (res.task == ComputationTask::MsMsFragmentation) {
        m_resultsTable->setColumnCount(5);
        m_resultsTable->setHorizontalHeaderLabels({"Fragment m/z", "Relative Intensity (%)", "Formula", "Neutral Loss", "SIRIUS Score"});
        m_resultsTable->setRowCount(res.msmsFragments.size());
        for (int i = 0; i < res.msmsFragments.size(); ++i) {
            const auto &fr = res.msmsFragments[i];
            m_resultsTable->setItem(i, 0, new QTableWidgetItem(QString::number(fr.mz, 'f', 4)));
            m_resultsTable->setItem(i, 1, new QTableWidgetItem(QString::number(fr.relativeIntensity, 'f', 1)));
            m_resultsTable->setItem(i, 2, new QTableWidgetItem(fr.formula));
            m_resultsTable->setItem(i, 3, new QTableWidgetItem(fr.neutralLoss));
            m_resultsTable->setItem(i, 4, new QTableWidgetItem(QString::number(fr.siriusScore, 'f', 1)));
        }
    } else if (res.task == ComputationTask::MolecularDescriptors) {
        m_resultsTable->setColumnCount(2);
        m_resultsTable->setHorizontalHeaderLabels({"Descriptor Name", "Value"});
        m_resultsTable->setRowCount(res.molecularDescriptors.size());
        int r = 0;
        for (auto it = res.molecularDescriptors.begin(); it != res.molecularDescriptors.end(); ++it, ++r) {
            m_resultsTable->setItem(r, 0, new QTableWidgetItem(it.key()));
            m_resultsTable->setItem(r, 1, new QTableWidgetItem(QString::number(it.value(), 'f', 4)));
        }
    }
}

void ComputationalChemistryDialog::populateValidationUi(const DatasetValidationResult &val) {
    m_benchmarkDatasetLabel->setText(QString("Benchmark Dataset: %1 (Record: %2)").arg(val.referenceDatasetName).arg(val.recordId));
    m_valPearsonR->setText(val.pearsonCorrelationR > 0.0 ? QString::number(val.pearsonCorrelationR, 'f', 4) : "—");
    m_valRmsd->setText(val.rmsd > 0.0 ? QString("%1 %2").arg(val.rmsd, 0, 'f', 2).arg(val.residuals.isEmpty() ? "" : val.residuals.first().unit) : "—");
    m_valMae->setText(val.mae > 0.0 ? QString("%1 %2").arg(val.mae, 0, 'f', 2).arg(val.residuals.isEmpty() ? "" : val.residuals.first().unit) : "—");
    m_valScaleFactor->setText(QString::number(val.recommendedScalingFactor, 'f', 4));
    m_scientificVerdictLabel->setText(val.scientificVerdict);

    m_residualsTable->clear();
    m_residualsTable->setColumnCount(5);
    m_residualsTable->setHorizontalHeaderLabels({"Peak / Assignment", "Theoretical Prediction", "Experimental Benchmark", "Residual (Δ)", "Unit"});
    m_residualsTable->setRowCount(val.residuals.size());

    for (int i = 0; i < val.residuals.size(); ++i) {
        const auto &res = val.residuals[i];
        m_residualsTable->setItem(i, 0, new QTableWidgetItem(res.label));
        m_residualsTable->setItem(i, 1, new QTableWidgetItem(QString::number(res.predicted, 'f', 2)));
        m_residualsTable->setItem(i, 2, new QTableWidgetItem(QString::number(res.experimental, 'f', 2)));

        auto *itemDelta = new QTableWidgetItem(QString("%1%2").arg(res.delta > 0 ? "+" : "").arg(res.delta, 0, 'f', 2));
        if (std::abs(res.delta) < 15.0) itemDelta->setForeground(QColor("#34d399")); // Green
        else if (std::abs(res.delta) < 40.0) itemDelta->setForeground(QColor("#fbbf24")); // Amber
        else itemDelta->setForeground(QColor("#f87171")); // Red
        m_residualsTable->setItem(i, 3, itemDelta);

        m_residualsTable->setItem(i, 4, new QTableWidgetItem(res.unit));
    }
}

void ComputationalChemistryDialog::onExportDeck() {
    QString ext = "*.in";
    auto engineType = static_cast<ComputationEngineType>(m_engineCombo->currentData().toInt());
    if (engineType == ComputationEngineType::Nwchem) ext = "*.nw";
    else if (engineType == ComputationEngineType::Xtb) ext = "*.xyz";
    else if (engineType == ComputationEngineType::SIRIUS) ext = "*.ms";
    else if (engineType == ComputationEngineType::RDKit) ext = "*.py";

    QString filePath = QFileDialog::getSaveFileName(this, "Export Computational Input Deck", QString(), QString("Deck Files (%1);;All Files (*)").arg(ext));
    if (!filePath.isEmpty()) {
        QFile f(filePath);
        if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream ts(&f);
            ts << m_deckEditor->toPlainText();
            f.close();
            QMessageBox::information(this, "Deck Exported", "Input deck written successfully to:\n" + filePath);
        }
    }
}

void ComputationalChemistryDialog::onApplyGeometry() {
    if (!m_latestResult.optimizedMolecule.isEmpty()) {
        emit applyOptimizedGeometryRequested(m_latestResult.optimizedMolecule);
        QMessageBox::information(this, "Geometry Updated", "Optimized 3D coordinates applied to canvas structure.");
    }
}

void ComputationalChemistryDialog::onSendToSpectroscopyStudio() {
    emit openSpectroscopyStudioRequested(m_mol);
    accept();
}

} // namespace MolForge
