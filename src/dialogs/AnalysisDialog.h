#pragma once

#include <QDialog>
#include "model/Molecule.h"

class QLabel;
class QTableWidget;

namespace MolForge {

class AnalysisDialog : public QDialog {
    Q_OBJECT
public:
    explicit AnalysisDialog(const Molecule &mol, QWidget *parent = nullptr);
    QString analysisSummaryText() const;

private:
    Molecule m_mol;
    QLabel *m_formulaLabel{nullptr};
    QLabel *m_mwLabel{nullptr};
    QLabel *m_exactMassLabel{nullptr};
    QLabel *m_mzLabel{nullptr};
    QTableWidget *m_compTable{nullptr};

    void setupUi();
    void populateData();
};

} // namespace MolForge
