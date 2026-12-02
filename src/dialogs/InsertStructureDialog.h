#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include "model/Molecule.h"

namespace MolForge {

class InsertStructureDialog : public QDialog {
    Q_OBJECT
public:
    explicit InsertStructureDialog(QWidget *parent = nullptr);

    QString enteredName() const;
    bool pasteNameBelowStructure() const;
    Molecule resolvedMolecule() const { return m_molecule; }

signals:
    void openDatabaseSearchRequested(const QString &query);

private slots:
    void onOkClicked();
    void onSearchDatabaseClicked();

private:
    QLineEdit *m_nameEdit{nullptr};
    QCheckBox *m_pasteNameCheck{nullptr};
    QLabel *m_statusLabel{nullptr};
    QPushButton *m_okBtn{nullptr};
    Molecule m_molecule;
};

} // namespace MolForge
