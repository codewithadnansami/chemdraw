#include "dialogs/InsertStructureDialog.h"
#include "chemistry/IupacNaming.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>

namespace MolForge {

InsertStructureDialog::InsertStructureDialog(QWidget *parent)
    : QDialog(parent) {
    setWindowTitle("Insert Structure");
    setFixedWidth(460);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(12);

    auto *promptLabel = new QLabel("Insert Structure whose name is:", this);
    promptLabel->setStyleSheet("font-weight: 500; font-size: 13px;");
    mainLayout->addWidget(promptLabel);

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText("e.g. Caffeine, Aspirin, Acetaminophen, Benzene, or CAS (58-08-2)");
    m_nameEdit->setMinimumHeight(28);
    mainLayout->addWidget(m_nameEdit);

    m_pasteNameCheck = new QCheckBox("Paste name below structure", this);
    m_pasteNameCheck->setChecked(true);
    mainLayout->addWidget(m_pasteNameCheck);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setStyleSheet("color: #666; font-size: 11px;");
    m_statusLabel->setWordWrap(true);
    mainLayout->addWidget(m_statusLabel);

    auto *btnLayout = new QHBoxLayout();
    auto *dbSearchBtn = new QPushButton("Search Databases…", this);
    btnLayout->addWidget(dbSearchBtn);
    btnLayout->addStretch();

    m_okBtn = new QPushButton("OK", this);
    m_okBtn->setDefault(true);
    auto *cancelBtn = new QPushButton("Cancel", this);
    btnLayout->addWidget(m_okBtn);
    btnLayout->addWidget(cancelBtn);

    mainLayout->addLayout(btnLayout);

    connect(m_okBtn, &QPushButton::clicked, this, &InsertStructureDialog::onOkClicked);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(dbSearchBtn, &QPushButton::clicked, this, &InsertStructureDialog::onSearchDatabaseClicked);
    connect(m_nameEdit, &QLineEdit::returnPressed, this, &InsertStructureDialog::onOkClicked);

    m_nameEdit->setFocus();
}

QString InsertStructureDialog::enteredName() const {
    return m_nameEdit ? m_nameEdit->text().trimmed() : QString();
}

bool InsertStructureDialog::pasteNameBelowStructure() const {
    return m_pasteNameCheck ? m_pasteNameCheck->isChecked() : false;
}

void InsertStructureDialog::onOkClicked() {
    QString q = enteredName();
    if (q.isEmpty()) {
        m_statusLabel->setText("Please enter a chemical name, CAS number, or SMILES.");
        return;
    }

    m_statusLabel->setText("Resolving chemical structure…");

    QString status;
    if (IupacNaming::nameToStructure(q, m_molecule, status)) {
        m_statusLabel->setText(status);
        accept();
        return;
    }

    m_statusLabel->setText(status + " Try 'Search Databases…' to inspect possible catalog matches.");
}

void InsertStructureDialog::onSearchDatabaseClicked() {
    QString q = enteredName();
    emit openDatabaseSearchRequested(q);
    reject();
}

} // namespace MolForge
