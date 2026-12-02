#include "AnalysisDialog.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QDialogButtonBox>
#include <QLabel>
#include <QClipboard>
#include <QApplication>

namespace MolForge {

AnalysisDialog::AnalysisDialog(const Molecule &mol, QWidget *parent)
    : QDialog(parent), m_mol(mol) {
    setWindowTitle("Chemical Structure Analysis — MolForge");
    resize(480, 420);
    setupUi();
    populateData();
}

void AnalysisDialog::setupUi() {
    auto *mainLayout = new QVBoxLayout(this);

    auto *form = new QFormLayout();
    m_formulaLabel = new QLabel();
    m_formulaLabel->setStyleSheet("font-weight: bold; font-size: 14px; color: #0078d4;");
    form->addRow("Chemical Formula:", m_formulaLabel);

    m_mwLabel = new QLabel();
    form->addRow("Molecular Weight (MW):", m_mwLabel);

    m_exactMassLabel = new QLabel();
    form->addRow("Exact Mass:", m_exactMassLabel);

    m_mzLabel = new QLabel();
    form->addRow("m/z ([M+H]+):", m_mzLabel);

    mainLayout->addLayout(form);

    auto *compHeader = new QLabel("Elemental Composition:");
    compHeader->setStyleSheet("font-weight: bold; margin-top: 8px;");
    mainLayout->addWidget(compHeader);

    m_compTable = new QTableWidget(0, 2);
    m_compTable->setHorizontalHeaderLabels({"Element", "% Mass"});
    m_compTable->horizontalHeader()->setStretchLastSection(true);
    m_compTable->verticalHeader()->setVisible(false);
    mainLayout->addWidget(m_compTable);

    auto *btnLayout = new QHBoxLayout();
    auto *copyBtn = new QPushButton("Copy Analysis to Clipboard");
    connect(copyBtn, &QPushButton::clicked, this, [this] {
        QApplication::clipboard()->setText(analysisSummaryText());
    });
    btnLayout->addWidget(copyBtn);

    auto *closeBtn = new QPushButton("Close");
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    btnLayout->addWidget(closeBtn);

    mainLayout->addLayout(btnLayout);
}

void AnalysisDialog::populateData() {
    QString formula = m_mol.formula();
    if (formula.isEmpty()) formula = "None";
    m_formulaLabel->setText(formula);

    double mw = m_mol.molecularWeight();
    m_mwLabel->setText(QString("%1 g/mol").arg(mw, 0, 'f', 3));

    double exactMass = m_mol.exactMass();
    m_exactMassLabel->setText(QString("%1 Da").arg(exactMass, 0, 'f', 5));

    double mz = exactMass + 1.007825; // [M+H]+
    m_mzLabel->setText(QString("%1").arg(mz, 0, 'f', 4));

    auto comp = m_mol.elementalComposition();
    m_compTable->setRowCount(comp.size());
    int row = 0;
    for (auto it = comp.begin(); it != comp.end(); ++it, ++row) {
        m_compTable->setItem(row, 0, new QTableWidgetItem(it.key()));
        m_compTable->setItem(row, 1, new QTableWidgetItem(QString("%1 %").arg(it.value(), 0, 'f', 2)));
    }
}

QString AnalysisDialog::analysisSummaryText() const {
    QString text;
    text += QString("Chemical Formula: %1\n").arg(m_mol.formula());
    text += QString("Molecular Weight: %1 g/mol\n").arg(m_mol.molecularWeight(), 0, 'f', 3);
    text += QString("Exact Mass: %1 Da\n").arg(m_mol.exactMass(), 0, 'f', 5);
    text += QString("m/z ([M+H]+): %1\n").arg(m_mol.exactMass() + 1.007825, 0, 'f', 4);
    text += "Elemental Analysis:\n";
    auto comp = m_mol.elementalComposition();
    for (auto it = comp.begin(); it != comp.end(); ++it) {
        text += QString("  %1: %2%\n").arg(it.key()).arg(it.value(), 0, 'f', 2);
    }
    return text;
}

} // namespace MolForge
