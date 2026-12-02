#include "dialogs/MarkushStructureDialog.h"
#include "chemistry/ChemistryEngine.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>

namespace MolForge {

MarkushStructureDialog::MarkushStructureDialog(QWidget *parent)
    : QDialog(parent) {
    setWindowTitle("Patent Markush & Advanced Chemical Structure Studio");
    resize(820, 540);

    // Initialize 7 Reference Patent Compounds matching User Uploaded Image
    // 1. Dacomitinib (US 2005/0250761 A1)
    {
        PatentMarkushCompound c;
        c.name = "Dacomitinib";
        c.patentNumber = "US 2005/0250761 A1";
        c.description = "Quinazoline-4-amine derivative with acrylamide Michael acceptor and variable phenyl ring substituents (R1, R2).";
        c.smiles = "C=CC(=O)Nc1cc2c(nc[nH]2)cc1Nc3ccccc3";
        c.rGroupCandidates["R1"] = {"H", "F", "Cl", "Me"};
        c.rGroupCandidates["R2"] = {"H", "Cl", "CF3"};
        c.rGroupCandidates["R3"] = {"Me", "Et", "iPr"};
        c.rGroupCandidates["R4"] = {"H", "Me", "CH2NMe2"};
        m_compounds.append(c);
    }

    // 2. Abemaciclib (US 2010/0160340 A1)
    {
        PatentMarkushCompound c;
        c.name = "Abemaciclib";
        c.patentNumber = "US 2010/0160340 A1";
        c.description = "Benzimidazole-pyridine-pyrimidine CDK4/6 inhibitor core with variable heterocyclic diamine sidechain.";
        c.smiles = "Cc1nc2cc(ccc2n1C)c3cnc(nc3)Nc4ccc(nc4)N5CCNCC5";
        c.rGroupCandidates["R1"] = {"Et", "iPr", "Cyclopropyl"};
        c.rGroupCandidates["R2"] = {"H", "F"};
        c.rGroupCandidates["R3"] = {"F", "Cl"};
        c.rGroupCandidates["R4"] = {"H", "Me"};
        c.rGroupCandidates["R5"] = {"Et", "CH2CF3"};
        m_compounds.append(c);
    }

    // 3. Tafenoquine (US 4617394 A / US 2001/000007031 A1)
    {
        PatentMarkushCompound c;
        c.name = "Tafenoquine";
        c.patentNumber = "US 4617394 A / US 2001/000007031 A1";
        c.description = "8-Aminoquinoline antimalarial with 5-aryloxy group carrying variable substituents (R4, R5, R6) and diamine chain.";
        c.smiles = "COc1cc2c(cc1Oc3ccccc3)nc(C)c(NCCN)c2";
        c.rGroupCandidates["R1"] = {"-CH(CH3)(CH2)3-", "-CH2CH2-"};
        c.rGroupCandidates["R3"] = {"H", "Me"};
        c.rGroupCandidates["R4"] = {"CF3", "F", "Cl"};
        c.rGroupCandidates["R5"] = {"H", "F"};
        c.rGroupCandidates["R6"] = {"H", "Cl"};
        m_compounds.append(c);
    }

    // 4. Ertugliflozin (US 2010/0056618 A1)
    {
        PatentMarkushCompound c;
        c.name = "Ertugliflozin";
        c.patentNumber = "US 2010/0056618 A1";
        c.description = "Dioxabicyclo[3.2.1]octane C-aryl glucoside SGLT2 inhibitor scaffold with diarylmethane core.";
        c.smiles = "OCC12OC(C(O)C(O)C1O)c3cc(Cc4ccc(OCC)cc4)ccc3Cl";
        c.rGroupCandidates["R1"] = {"Cl", "Me", "F"};
        c.rGroupCandidates["R2"] = {"OEt", "OMe", "Et"};
        c.rGroupCandidates["R3"] = {"H", "Me"};
        m_compounds.append(c);
    }

    // 5. Rufinamide (EP 0199262 B1)
    {
        PatentMarkushCompound c;
        c.name = "Rufinamide";
        c.patentNumber = "EP 0199262 B1";
        c.description = "1,2,3-Triazole-4-carboxamide anticonvulsant with 1-(2,6-difluorobenzyl) moiety and variable halogenation.";
        c.smiles = "NC(=O)c1cn(Cc2c(F)cccc2F)nn1";
        c.rGroupCandidates["R1"] = {"H", "Me"};
        c.rGroupCandidates["R2"] = {"CONH2", "CN"};
        c.rGroupCandidates["R3"] = {"F", "Cl"};
        c.rGroupCandidates["R4"] = {"F", "H"};
        m_compounds.append(c);
    }

    // 6. Azilsartan Medoxomil (US 2006/0281795 A1)
    {
        PatentMarkushCompound c;
        c.name = "Azilsartan Medoxomil";
        c.patentNumber = "US 2006/0281795 A1";
        c.description = "Benzimidazole-7-carboxylic acid biphenyl prodrug with 1,2,4-oxadiazol-5-one bioisostere.";
        c.smiles = "CCOc1nc2c(C(=O)O)cccc2n1Cc3ccc(cc3)c4ccccc4c5noc(=O)[nH]5";
        c.rGroupCandidates["R1"] = {"(5-methyl-2-oxo-1,3-dioxol-4-yl)methyl", "H", "Et"};
        m_compounds.append(c);
    }

    // 7. Leflunomide (US 4087535)
    {
        PatentMarkushCompound c;
        c.name = "Leflunomide";
        c.patentNumber = "US 4087535";
        c.description = "5-Methylisoxazole-4-carboxamide DMARD scaffold with variable trifluoromethyl/halogenated phenyl ring.";
        c.smiles = "Cc1noc(C)c1C(=O)Nc2ccc(C(F)(F)F)cc2";
        c.rGroupCandidates["R1"] = {"CF3", "Cl"};
        c.rGroupCandidates["R2"] = {"H", "F"};
        c.rGroupCandidates["R3"] = {"H", "Cl"};
        m_compounds.append(c);
    }

    setupUi();
    updateView();
}

void MarkushStructureDialog::setupUi() {
    auto *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(12);

    // Left: Compound list
    auto *leftBox = new QVBoxLayout();
    leftBox->addWidget(new QLabel("<b>Patent Markush Structures:</b>", this));
    m_compoundList = new QListWidget(this);
    for (const auto &c : m_compounds) {
        m_compoundList->addItem(QString("%1\n%2").arg(c.name, c.patentNumber));
    }
    m_compoundList->setCurrentRow(0);
    connect(m_compoundList, &QListWidget::currentRowChanged, this, &MarkushStructureDialog::onCompoundSelected);
    leftBox->addWidget(m_compoundList, 1);
    mainLayout->addLayout(leftBox, 1);

    // Right: Details, R-group table, & actions
    auto *rightLayout = new QVBoxLayout();
    rightLayout->setSpacing(8);

    m_nameLabel = new QLabel("<b>Compound Name</b>", this);
    m_nameLabel->setStyleSheet("font-size: 15px; color: #0078d4;");
    rightLayout->addWidget(m_nameLabel);

    m_patentLabel = new QLabel("<b>Patent:</b> -", this);
    m_patentLabel->setStyleSheet("color: #666; font-size: 11px;");
    rightLayout->addWidget(m_patentLabel);

    m_descLabel = new QLabel(this);
    m_descLabel->setWordWrap(true);
    m_descLabel->setStyleSheet("color: #333; margin: 4px 0;");
    rightLayout->addWidget(m_descLabel);

    rightLayout->addWidget(new QLabel("<b>Markush R-Group Substituent Definitions:</b>", this));
    m_rTable = new QTableWidget(this);
    m_rTable->setColumnCount(2);
    m_rTable->setHorizontalHeaderLabels({"R-Group Variable", "Permitted Substituents / Variants"});
    m_rTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_rTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    rightLayout->addWidget(m_rTable, 1);

    // Bottom action buttons
    auto *btnRow = new QHBoxLayout();
    btnRow->addStretch();
    m_insertBtn = new QPushButton("Insert Markush Scaffold onto Canvas", this);
    m_insertBtn->setStyleSheet("background-color: #0078d4; color: white; font-weight: bold; padding: 6px 14px;");
    connect(m_insertBtn, &QPushButton::clicked, this, &MarkushStructureDialog::onInsertClicked);
    btnRow->addWidget(m_insertBtn);

    auto *closeBtn = new QPushButton("Close", this);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    btnRow->addWidget(closeBtn);

    rightLayout->addLayout(btnRow);
    mainLayout->addLayout(rightLayout, 2);
}

void MarkushStructureDialog::onCompoundSelected(int row) {
    if (row >= 0 && row < m_compounds.size()) {
        m_currentIdx = row;
        updateView();
    }
}

void MarkushStructureDialog::updateView() {
    if (m_currentIdx < 0 || m_currentIdx >= m_compounds.size()) return;
    const auto &c = m_compounds[m_currentIdx];
    m_nameLabel->setText("<b>" + c.name + "</b>");
    m_patentLabel->setText("<b>Patent Record:</b> " + c.patentNumber);
    m_descLabel->setText(c.description);

    m_rTable->setRowCount(c.rGroupCandidates.size());
    int row = 0;
    for (auto it = c.rGroupCandidates.begin(); it != c.rGroupCandidates.end(); ++it, ++row) {
        m_rTable->setItem(row, 0, new QTableWidgetItem(it.key()));
        m_rTable->setItem(row, 1, new QTableWidgetItem(it.value().join(", ")));
    }
}

void MarkushStructureDialog::onInsertClicked() {
    if (m_currentIdx >= 0 && m_currentIdx < m_compounds.size()) {
        const auto &c = m_compounds[m_currentIdx];
        Molecule mol = ChemistryEngine::instance().fromSMILES(c.smiles);
        mol.setName(c.name + " (" + c.patentNumber + ")");
        ChemistryEngine::instance().clean2D(mol, 35.0);
        emit insertMoleculeRequested(mol);
        accept();
    }
}

} // namespace MolForge
