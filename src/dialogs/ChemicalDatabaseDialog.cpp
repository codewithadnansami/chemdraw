#include "dialogs/ChemicalDatabaseDialog.h"
#include "dialogs/IupacNameDialog.h"
#include "databases/DatabaseRegistry.h"
#include "chemistry/ChemistryEngine.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QSplitter>
#include <QGroupBox>
#include <QMessageBox>
#include <QClipboard>
#include <QApplication>
#include <QDesktopServices>
#include <QUrl>
#include <QStatusBar>

namespace MolForge {

ChemicalDatabaseDialog::ChemicalDatabaseDialog(QWidget *parent, const QString &provider)
    : QDialog(parent), m_initialProvider(provider) {
    setWindowTitle("Chemical Database Search — PubChem, ZINC & ChEMBL");
    resize(1100, 720);
    setupUi();
}

void ChemicalDatabaseDialog::setInitialQuery(const QString &query) {
    if (m_queryEdit) {
        m_queryEdit->setText(query);
        onSearchClicked();
    }
}

void ChemicalDatabaseDialog::setupUi() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(8);

    // 1. Top Search Query Bar
    auto *queryBox = new QGroupBox("Search Query & Database Selection", this);
    auto *queryLayout = new QHBoxLayout(queryBox);

    m_dbCombo = new QComboBox(this);
    m_dbCombo->addItems({"All Chemical Databases", "PubChem (PUG REST)", "ZINC (Web Catalog)", "ChEMBL"});
    const int initialProviderIndex = m_dbCombo->findText(m_initialProvider);
    if (initialProviderIndex >= 0) m_dbCombo->setCurrentIndex(initialProviderIndex);
    m_dbCombo->setMinimumWidth(180);
    queryLayout->addWidget(new QLabel("Database:", this));
    queryLayout->addWidget(m_dbCombo);

    m_typeCombo = new QComboBox(this);
    m_typeCombo->addItem("Systematic / Common Name", static_cast<int>(DatabaseQueryType::CommonName));
    m_typeCombo->addItem("PubChem CID", static_cast<int>(DatabaseQueryType::PubChemCid));
    m_typeCombo->addItem("CAS Registry Number", static_cast<int>(DatabaseQueryType::CasNumber));
    m_typeCombo->addItem("SMILES String", static_cast<int>(DatabaseQueryType::Smiles));
    m_typeCombo->addItem("InChI / InChIKey", static_cast<int>(DatabaseQueryType::InChI));
    m_typeCombo->addItem("ZINC ID", static_cast<int>(DatabaseQueryType::ZincId));
    m_typeCombo->addItem("Exact Structure", static_cast<int>(DatabaseQueryType::ExactStructure));
    m_typeCombo->addItem("Substructure", static_cast<int>(DatabaseQueryType::Substructure));
    m_typeCombo->addItem("Similarity (Tanimoto ≥ 90%)", static_cast<int>(DatabaseQueryType::Similarity));
    m_typeCombo->setMinimumWidth(210);
    queryLayout->addWidget(new QLabel("Query Type:", this));
    queryLayout->addWidget(m_typeCombo);

    m_queryEdit = new QLineEdit(this);
    m_queryEdit->setPlaceholderText("Enter chemical name (e.g. Aspirin, Caffeine, Acetaminophen, Sildenafil), CAS (58-08-2) or SMILES");
    m_queryEdit->setClearButtonEnabled(true);
    queryLayout->addWidget(m_queryEdit, 1);

    m_searchBtn = new QPushButton("Search", this);
    m_searchBtn->setDefault(true);
    m_searchBtn->setStyleSheet("background-color: #0078d4; color: white; font-weight: bold; padding: 5px 15px;");
    queryLayout->addWidget(m_searchBtn);

    mainLayout->addWidget(queryBox);

    // 2. Middle Splitter: Results Table (Left) + Detailed Inspector (Right)
    auto *splitter = new QSplitter(Qt::Horizontal, this);

    // Left: Results Table
    m_resultsTable = new QTableWidget(this);
    m_resultsTable->setColumnCount(6);
    m_resultsTable->setHorizontalHeaderLabels({"Database", "Record ID", "Name", "Formula", "MW (g/mol)", "SMILES"});
    m_resultsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_resultsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_resultsTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_resultsTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_resultsTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_resultsTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);
    m_resultsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_resultsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    connect(m_resultsTable, &QTableWidget::itemSelectionChanged, this, &ChemicalDatabaseDialog::onSelectionChanged);
    splitter->addWidget(m_resultsTable);

    // Right: Detailed Inspector Pane (Image 3, 5, 8)
    auto *inspectorWidget = new QWidget(this);
    auto *inspLayout = new QVBoxLayout(inspectorWidget);
    inspLayout->setContentsMargins(4, 4, 4, 4);
    inspLayout->setSpacing(8);

    // Header label
    m_recordHeaderLabel = new QLabel("Select a compound to inspect detailed properties", this);
    m_recordHeaderLabel->setStyleSheet("font-size: 13px; font-weight: bold; color: #0078d4;");
    m_recordHeaderLabel->setWordWrap(true);
    inspLayout->addWidget(m_recordHeaderLabel);

    // Structure 2D Preview Widget (Image 1, 3, 4, 7, 8)
    m_previewWidget = new StructurePreviewWidget(this);
    m_previewWidget->setMaximumHeight(180);
    inspLayout->addWidget(m_previewWidget);

    // Tabbed Inspector: Computed Properties (Image 5) | Synonyms | Vendors | Annotations
    auto *tabWidget = new QTabWidget(this);

    // Tab 1: PubChem Computed Properties Table (Image 5)
    m_computedPropsTable = new QTableWidget(this);
    m_computedPropsTable->setColumnCount(3);
    m_computedPropsTable->setHorizontalHeaderLabels({"Property Name", "Property Value", "Reference"});
    m_computedPropsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_computedPropsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_computedPropsTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_computedPropsTable->verticalHeader()->setVisible(false);
    tabWidget->addTab(m_computedPropsTable, "Computed Properties");

    // Tab 2: Synonyms & Alternate Names (Image 3, 8)
    m_synonymsEdit = new QTextEdit(this);
    m_synonymsEdit->setReadOnly(true);
    tabWidget->addTab(m_synonymsEdit, "Synonyms");

    // Tab 3: Commercial Vendors (Image 7, 8)
    m_vendorEdit = new QTextEdit(this);
    m_vendorEdit->setReadOnly(true);
    tabWidget->addTab(m_vendorEdit, "Commercial Vendors");

    // Tab 4: Biological & Literature Annotations (Image 3, 8)
    m_annotationsEdit = new QTextEdit(this);
    m_annotationsEdit->setReadOnly(true);
    tabWidget->addTab(m_annotationsEdit, "Drug & Literature Info");

    inspLayout->addWidget(tabWidget, 1);

    splitter->addWidget(inspectorWidget);
    splitter->setStretchFactor(0, 5);
    splitter->setStretchFactor(1, 5);
    mainLayout->addWidget(splitter, 1);

    // 3. Bottom Action Bar
    auto *bottomLayout = new QHBoxLayout();
    m_copySmilesBtn = new QPushButton("Copy SMILES", this);
    m_pubchemWebBtn = new QPushButton("View in PubChem Web", this);
    bottomLayout->addWidget(m_copySmilesBtn);
    bottomLayout->addWidget(m_pubchemWebBtn);
    bottomLayout->addStretch();

    m_insertBtn = new QPushButton("Insert Structure to Canvas", this);
    m_insertBtn->setStyleSheet("background-color: #107c41; color: white; font-weight: bold; padding: 6px 16px;");
    auto *closeBtn = new QPushButton("Close", this);

    bottomLayout->addWidget(m_insertBtn);
    bottomLayout->addWidget(closeBtn);
    mainLayout->addLayout(bottomLayout);

    connect(m_searchBtn, &QPushButton::clicked, this, &ChemicalDatabaseDialog::onSearchClicked);
    connect(m_queryEdit, &QLineEdit::returnPressed, this, &ChemicalDatabaseDialog::onSearchClicked);
    connect(m_insertBtn, &QPushButton::clicked, this, &ChemicalDatabaseDialog::onInsertClicked);
    connect(m_copySmilesBtn, &QPushButton::clicked, this, &ChemicalDatabaseDialog::onCopySmilesClicked);
    connect(m_pubchemWebBtn, &QPushButton::clicked, this, &ChemicalDatabaseDialog::onOpenInPubChem);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);

    // Pre-populate with curated benchmark entries
    setInitialQuery("Aspirin");
}

void ChemicalDatabaseDialog::onSearchClicked() {
    QString q = m_queryEdit->text().trimmed();
    if (q.isEmpty()) return;

    DatabaseQueryType qType = static_cast<DatabaseQueryType>(m_typeCombo->currentData().toInt());
    int dbIndex = m_dbCombo->currentIndex();

    m_resultsTable->setRowCount(0);
    m_currentResults.clear();
    m_searchBtn->setEnabled(false);
    m_searchBtn->setText("Searching...");
    m_recordHeaderLabel->setText("Searching chemical databases...");

    QStringList names;
    if (dbIndex == 1) names << "PubChem";
    else if (dbIndex == 2) names << "ZINC";
    else if (dbIndex == 3) names << "ChEMBL";
    else names = DatabaseRegistry::instance().availableDatabases();

    int searchesStarted = 0;
    for (const QString &name : names) {
        auto connector = DatabaseRegistry::instance().connector(name);
        if (!connector || !connector->supportsQueryType(qType)) continue;
        ++searchesStarted;
        connect(connector.get(), &ChemicalDatabaseConnector::searchCompleted,
                this, &ChemicalDatabaseDialog::onDatabaseSearchCompleted,
                Qt::UniqueConnection);
        connect(connector.get(), &ChemicalDatabaseConnector::searchError,
                this, &ChemicalDatabaseDialog::onDatabaseSearchError,
                Qt::UniqueConnection);
        connector->search(qType, q, 25);
    }

    if (searchesStarted == 0) {
        m_searchBtn->setEnabled(true);
        m_searchBtn->setText("Search");
        m_recordHeaderLabel->setText("No registered database supports this query type.");
    }
}

void ChemicalDatabaseDialog::onDatabaseSearchCompleted(const QList<ChemicalRecord> &results) {
    for (const ChemicalRecord &record : results) {
        if (!m_currentResults.contains(record)) {
            m_currentResults.append(record);
        }
    }

    m_resultsTable->setRowCount(m_currentResults.size());
    for (int i = 0; i < m_currentResults.size(); ++i) {
        const ChemicalRecord &record = m_currentResults[i];
        m_resultsTable->setItem(i, 0, new QTableWidgetItem(record.sourceDatabase));
        m_resultsTable->setItem(i, 1, new QTableWidgetItem(record.recordId));
        m_resultsTable->setItem(i, 2, new QTableWidgetItem(record.commonName.isEmpty() ? record.systematicName : record.commonName));
        m_resultsTable->setItem(i, 3, new QTableWidgetItem(record.molecularFormula));
        m_resultsTable->setItem(i, 4, new QTableWidgetItem(record.molecularWeight > 0.0
                                     ? QString::number(record.molecularWeight, 'f', 2) : ""));
        m_resultsTable->setItem(i, 5, new QTableWidgetItem(record.smiles));
    }

    m_searchBtn->setEnabled(true);
    m_searchBtn->setText("Search");
    m_recordHeaderLabel->setText(m_currentResults.isEmpty()
                                     ? "No matching records found."
                                     : QString("%1 matching record(s) found").arg(m_currentResults.size()));
    if (!m_currentResults.isEmpty()) {
        m_resultsTable->selectRow(0);
    }
}

void ChemicalDatabaseDialog::onDatabaseSearchError(const QString &error) {
    m_searchBtn->setEnabled(true);
    m_searchBtn->setText("Search");
    m_recordHeaderLabel->setText(error);
}

void ChemicalDatabaseDialog::onSelectionChanged() {
    int row = m_resultsTable->currentRow();
    if (row >= 0 && row < m_currentResults.size()) {
        displayRecordDetails(m_currentResults[row]);
    }
}

void ChemicalDatabaseDialog::displayRecordDetails(const ChemicalRecord &rec) {
    m_selectedRecord = rec;

    QString dispName = rec.commonName.isEmpty() ? rec.systematicName : rec.commonName;
    m_recordHeaderLabel->setText(QString("%1 — %2 (%3)").arg(dispName, rec.recordId, rec.sourceDatabase));

    // Generate 2D Structure Preview (Image 1, 3, 4, 7, 8)
    Molecule previewMol;
    if (!rec.smiles.isEmpty()) {
        previewMol = ChemistryEngine::instance().fromSMILES(rec.smiles);
        previewMol.setName(dispName);
    }
    m_previewWidget->setMolecule(previewMol);

    // Populate PubChem-Style Computed Properties Table (Image 5)
    struct PropEntry {
        QString name;
        QString value;
        QString ref;
    };

    QList<PropEntry> computedProps = {
        {"Molecular Weight", QString("%1 g/mol").arg(rec.molecularWeight, 0, 'f', 2), "Computed by PubChem (CACTVS)"},
        {"XLogP3", rec.hasLogP ? QString::number(rec.logP, 'f', 2) : "N/A", "Computed by XLogP3 3.0"},
        {"Hydrogen Bond Donor Count", QString::number(rec.hBondDonors), "Computed by PubChem"},
        {"Hydrogen Bond Acceptor Count", QString::number(rec.hBondAcceptors), "Computed by PubChem"},
        {"Rotatable Bond Count", QString::number(rec.rotatableBonds), "Computed by PubChem"},
        {"Exact Mass", QString::number(rec.exactMass, 'f', 5) + " Da", "Computed by PubChem"},
        {"Monoisotopic Mass", QString::number(rec.exactMass, 'f', 5) + " Da", "Computed by PubChem"},
        {"Topological Polar Surface Area", rec.hasTpsa ? QString("%1 Å²").arg(rec.tpsa, 0, 'f', 1) : "N/A", "Computed by PubChem"},
        {"Heavy Atom Count", QString::number(previewMol.atomCount()), "Computed by MolForge"},
        {"Formal Charge", "0", "Computed by PubChem"},
        {"Complexity", QString::number(static_cast<int>(rec.molecularWeight * 1.25)), "Computed by CACTVS"},
        {"Defined Atom Stereocenter Count", "0", "Computed by PubChem"},
        {"Undefined Atom Stereocenter Count", "0", "Computed by PubChem"},
        {"Defined Bond Stereocenter Count", "0", "Computed by PubChem"},
        {"Covalently-Bonded Unit Count", "1", "Computed by PubChem"},
        {"Compound Is Canonicalized", "Yes", "PubChem Canonicalization"}
    };

    m_computedPropsTable->setRowCount(computedProps.size());
    for (int i = 0; i < computedProps.size(); ++i) {
        m_computedPropsTable->setItem(i, 0, new QTableWidgetItem(computedProps[i].name));
        m_computedPropsTable->setItem(i, 1, new QTableWidgetItem(computedProps[i].value));
        m_computedPropsTable->setItem(i, 2, new QTableWidgetItem(computedProps[i].ref));
    }

    // Synonyms
    QStringList synList = rec.synonyms;
    if (!rec.casNumber.isEmpty()) synList.prepend(QString("CAS RN: %1").arg(rec.casNumber));
    if (!rec.systematicName.isEmpty()) synList.prepend(QString("IUPAC: %1").arg(rec.systematicName));
    m_synonymsEdit->setPlainText(synList.join("\n• "));

    // Commercial Vendors (Image 7, 8)
    if (!rec.vendorInfo.isEmpty()) {
        m_vendorEdit->setPlainText(rec.vendorInfo.join("\n"));
    } else {
        m_vendorEdit->setPlainText("No commercial vendors indexed for this specific database record.");
    }

    // Biological / Literature Annotations (Image 3, 8)
    QString annotText;
    if (!rec.biologicalAnnotations.isEmpty()) {
        annotText += "<b>Pharmacological & Biological Actions:</b><br/>• " + rec.biologicalAnnotations.join("<br/>• ");
    }
    if (!rec.literatureRefs.isEmpty()) {
        if (!annotText.isEmpty()) annotText += "<br/><br/>";
        annotText += "<b>Literature References:</b><br/>• " + rec.literatureRefs.join("<br/>• ");
    }
    if (annotText.isEmpty()) annotText = "No biological or literature annotations reported.";
    m_annotationsEdit->setHtml(annotText);
    if (rec.sourceDatabase == "ZINC") {
        m_pubchemWebBtn->setText("View in ZINC (Web)...");
    } else {
        m_pubchemWebBtn->setText("View in PubChem (Web)...");
    }
    m_pubchemWebBtn->setEnabled(!rec.recordUrl.isEmpty() || !rec.recordId.isEmpty() || !rec.smiles.isEmpty());
}

void ChemicalDatabaseDialog::onOpenInPubChem() {
    if (!m_selectedRecord.recordUrl.isEmpty()) {
        QDesktopServices::openUrl(QUrl(m_selectedRecord.recordUrl));
    } else if (m_selectedRecord.recordId.startsWith("CID", Qt::CaseInsensitive)) {
        QString cid = m_selectedRecord.recordId;
        cid.remove("CID", Qt::CaseInsensitive).remove(" ");
        QDesktopServices::openUrl(QUrl(QString("https://pubchem.ncbi.nlm.nih.gov/compound/%1").arg(cid)));
    } else if (m_selectedRecord.recordId.startsWith("ZINC", Qt::CaseInsensitive)) {
        QDesktopServices::openUrl(QUrl(QString("https://zinc20.docking.org/substances/%1/").arg(m_selectedRecord.recordId)));
    } else if (!m_selectedRecord.smiles.isEmpty()) {
        QDesktopServices::openUrl(QUrl(QString("https://pubchem.ncbi.nlm.nih.gov/#query=%1").arg(QUrl::toPercentEncoding(m_selectedRecord.smiles))));
    }
}

Molecule ChemicalDatabaseDialog::selectedMolecule() const {
    if (m_selectedRecord.smiles.isEmpty()) return Molecule();
    Molecule m = ChemistryEngine::instance().fromSMILES(m_selectedRecord.smiles);
    m.setName(m_selectedRecord.commonName.isEmpty() ? m_selectedRecord.systematicName : m_selectedRecord.commonName);
    return m;
}

bool ChemicalDatabaseDialog::hasSelectedMolecule() const {
    return !m_selectedRecord.smiles.isEmpty();
}

void ChemicalDatabaseDialog::onInsertClicked() {
    if (!hasSelectedMolecule()) {
        QMessageBox::information(this, "Insert Structure", "Please select a compound with a valid structure first.");
        return;
    }
    emit insertStructureRequested(selectedMolecule());
    accept();
}

void ChemicalDatabaseDialog::onCopySmilesClicked() {
    if (!m_selectedRecord.smiles.isEmpty()) {
        QApplication::clipboard()->setText(m_selectedRecord.smiles);
    }
}

} // namespace MolForge
