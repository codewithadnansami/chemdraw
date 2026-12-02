#pragma once

#include <QDialog>
#include <QListWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include "model/Molecule.h"

namespace MolForge {

struct PatentMarkushCompound {
    QString name;
    QString patentNumber;
    QString smiles;
    QString description;
    QMap<QString, QStringList> rGroupCandidates;
};

class MarkushStructureDialog : public QDialog {
    Q_OBJECT
public:
    explicit MarkushStructureDialog(QWidget *parent = nullptr);
    ~MarkushStructureDialog() override = default;

signals:
    void insertMoleculeRequested(const Molecule &mol);

private slots:
    void onCompoundSelected(int row);
    void onInsertClicked();

private:
    QList<PatentMarkushCompound> m_compounds;
    int m_currentIdx{0};

    QListWidget *m_compoundList{nullptr};
    QLabel *m_nameLabel{nullptr};
    QLabel *m_patentLabel{nullptr};
    QLabel *m_descLabel{nullptr};
    QTableWidget *m_rTable{nullptr};
    QPushButton *m_insertBtn{nullptr};

    void setupUi();
    void updateView();
};

} // namespace MolForge
