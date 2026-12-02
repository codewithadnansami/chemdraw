#include "dialogs/StructureCheckerDialog.h"
#include "chemistry/ChemistryEngine.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <cmath>

namespace MolForge {

StructureCheckerDialog::StructureCheckerDialog(Molecule *mol, double standardBondLength, QWidget *parent)
    : QDialog(parent), m_molecule(mol), m_stdBondLength(standardBondLength) {
    setWindowTitle("Structure Checker");
    resize(480, 380);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);

    auto *titleLabel = new QLabel("<b>Structure Quality & Validation Checker</b>", this);
    titleLabel->setStyleSheet("font-size: 13px; color: #333;");
    mainLayout->addWidget(titleLabel);

    m_statusLabel = new QLabel(this);
    mainLayout->addWidget(m_statusLabel);

    m_issueList = new QListWidget(this);
    mainLayout->addWidget(m_issueList, 1);
    connect(m_issueList, &QListWidget::currentRowChanged, this, &StructureCheckerDialog::onSelectionChanged);

    // Options Group Box (Image 4)
    auto *optsBox = new QGroupBox("Correction Action", this);
    auto *optsLayout = new QVBoxLayout(optsBox);
    m_cleanRadio = new QRadioButton("Clean Up Structure (2D Geometric Regularization)", this);
    m_cleanRadio->setChecked(true);
    m_fixSelectedRadio = new QRadioButton("Bond Length / Valence Fixer", this);
    m_partialCleanRadio = new QRadioButton("Partial Clean (Adjust selected component)", this);
    optsLayout->addWidget(m_cleanRadio);
    optsLayout->addWidget(m_fixSelectedRadio);
    optsLayout->addWidget(m_partialCleanRadio);
    mainLayout->addWidget(optsBox);

    // Bottom Action Buttons (Image 4: Fix All / Fix Selected)
    auto *btnLayout = new QHBoxLayout();
    m_fixAllBtn = new QPushButton("Fix All", this);
    m_fixAllBtn->setStyleSheet("background-color: #0078d4; color: white; font-weight: bold; padding: 5px 12px;");
    m_fixSelBtn = new QPushButton("Fix Selected", this);
    auto *closeBtn = new QPushButton("Close", this);

    btnLayout->addWidget(m_fixAllBtn);
    btnLayout->addWidget(m_fixSelBtn);
    btnLayout->addStretch();
    btnLayout->addWidget(closeBtn);
    mainLayout->addLayout(btnLayout);

    connect(m_fixAllBtn, &QPushButton::clicked, this, &StructureCheckerDialog::onFixAll);
    connect(m_fixSelBtn, &QPushButton::clicked, this, &StructureCheckerDialog::onFixSelected);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);

    scanForIssues();
}

void StructureCheckerDialog::scanForIssues() {
    m_issues.clear();
    m_issueList->clear();

    if (!m_molecule || m_molecule->isEmpty()) {
        m_statusLabel->setText("No chemical structure present to check.");
        m_fixAllBtn->setEnabled(false);
        m_fixSelBtn->setEnabled(false);
        return;
    }

    // 1. Bond Length Checker (Image 4)
    for (const auto &b : m_molecule->bonds()) {
        const auto *a1 = m_molecule->atom(b.atom1Id());
        const auto *a2 = m_molecule->atom(b.atom2Id());
        if (!a1 || !a2) continue;

        double len = std::hypot(a2->position().x() - a1->position().x(),
                                a2->position().y() - a1->position().y());
        double ratio = len / m_stdBondLength;

        if (ratio > 1.35 || ratio < 0.65) {
            StructureIssue issue;
            issue.category = "Bond Length Checker";
            issue.description = QString("Bond length (%1 pt) deviates from standard (%2 pt)")
                                    .arg(len, 0, 'f', 1).arg(m_stdBondLength, 0, 'f', 1);
            issue.bondId = b.id();
            issue.atomId = b.atom1Id();
            m_issues.append(issue);
        }
    }

    // 2. Valence Checker ("Texas Carbon", overvalent heteroatoms)
    for (const auto &at : m_molecule->atoms()) {
        if (m_molecule->hasValenceViolation(at.id())) {
            StructureIssue issue;
            issue.category = "Valence Checker";
            issue.description = QString("Hypervalent atom violation detected for %1 (ID %2)")
                                    .arg(at.element()).arg(at.id());
            issue.atomId = at.id();
            m_issues.append(issue);
        }
    }

    // 3. Overlapping Atoms Checker
    const auto &atomMap = m_molecule->atoms();
    for (auto it1 = atomMap.begin(); it1 != atomMap.end(); ++it1) {
        auto it2 = it1;
        ++it2;
        for (; it2 != atomMap.end(); ++it2) {
            double d = std::hypot(it1.value().position().x() - it2.value().position().x(),
                                  it1.value().position().y() - it2.value().position().y());
            if (d < 5.0) {
                StructureIssue issue;
                issue.category = "Overlapping Atoms";
                issue.description = QString("Atoms %1 (ID %2) and %3 (ID %4) are spatially overlapping")
                                        .arg(it1.value().element()).arg(it1.value().id())
                                        .arg(it2.value().element()).arg(it2.value().id());
                issue.atomId = it1.value().id();
                m_issues.append(issue);
            }
        }
    }

    // Populate List
    m_statusLabel->setText(QString("<b>%1 structure issue(s) detected</b>").arg(m_issues.size()));
    for (const auto &iss : m_issues) {
        m_issueList->addItem(QString("• [%1] %2").arg(iss.category, iss.description));
    }

    m_fixAllBtn->setEnabled(!m_issues.isEmpty());
    m_fixSelBtn->setEnabled(!m_issues.isEmpty());

    if (!m_issues.isEmpty()) {
        m_issueList->setCurrentRow(0);
    }
}

void StructureCheckerDialog::onSelectionChanged() {
    int row = m_issueList->currentRow();
    if (row >= 0 && row < m_issues.size()) {
        emit highlightIssueRequested(m_issues[row].bondId, m_issues[row].atomId);
    }
}

void StructureCheckerDialog::onFixAll() {
    if (!m_molecule) return;
    ChemistryEngine::instance().clean2D(*m_molecule, m_stdBondLength);
    emit cleanStructureRequested();
    scanForIssues();
}

void StructureCheckerDialog::onFixSelected() {
    int row = m_issueList->currentRow();
    if (row >= 0 && row < m_issues.size()) {
        const auto &iss = m_issues[row];
        if (iss.bondId != 0) {
            // Normalize specific bond length
            Bond *b = m_molecule->bond(iss.bondId);
            if (b) {
                Atom *a1 = m_molecule->atom(b->atom1Id());
                Atom *a2 = m_molecule->atom(b->atom2Id());
                if (a1 && a2) {
                    QPointF v = a2->position() - a1->position();
                    double curLen = std::hypot(v.x(), v.y());
                    if (curLen > 1e-3) {
                        a2->setPosition(a1->position() + (v / curLen) * m_stdBondLength);
                    }
                }
            }
        } else {
            ChemistryEngine::instance().clean2D(*m_molecule, m_stdBondLength);
        }
        emit cleanStructureRequested();
        scanForIssues();
    }
}

} // namespace MolForge
