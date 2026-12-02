#pragma once

#include <QDialog>
#include <QListWidget>
#include <QRadioButton>
#include <QPushButton>
#include <QLabel>
#include "model/Molecule.h"

namespace MolForge {

struct StructureIssue {
    QString category;
    QString description;
    uint64_t atomId{0};
    uint64_t bondId{0};
};

class StructureCheckerDialog : public QDialog {
    Q_OBJECT
public:
    explicit StructureCheckerDialog(Molecule *mol, double standardBondLength = 40.0, QWidget *parent = nullptr);
    int issueCount() const { return m_issues.size(); }

signals:
    void highlightIssueRequested(uint64_t bondId, uint64_t atomId);
    void cleanStructureRequested();

private slots:
    void onSelectionChanged();
    void onFixAll();
    void onFixSelected();

private:
    Molecule *m_molecule{nullptr};
    double m_stdBondLength{40.0};
    QList<StructureIssue> m_issues;

    QListWidget *m_issueList{nullptr};
    QLabel *m_statusLabel{nullptr};
    QRadioButton *m_cleanRadio{nullptr};
    QRadioButton *m_fixSelectedRadio{nullptr};
    QRadioButton *m_partialCleanRadio{nullptr};
    QPushButton *m_fixAllBtn{nullptr};
    QPushButton *m_fixSelBtn{nullptr};

    void scanForIssues();
};

} // namespace MolForge
