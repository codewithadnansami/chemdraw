#pragma once

#include <QDialog>
#include <QTableWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QLabel>
#include <QTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include "databases/ChemicalRecord.h"
#include "model/Molecule.h"

namespace MolForge {

class StructurePreviewWidget;

class ChemicalDatabaseDialog : public QDialog {
    Q_OBJECT
public:
    explicit ChemicalDatabaseDialog(QWidget *parent = nullptr,
                                    const QString &provider = "All Chemical Databases");
    ~ChemicalDatabaseDialog() override = default;

    Molecule selectedMolecule() const;
    bool hasSelectedMolecule() const;
    void setInitialQuery(const QString &query);

signals:
    void insertStructureRequested(const Molecule &mol);

private slots:
    void onSearchClicked();
    void onDatabaseSearchCompleted(const QList<ChemicalRecord> &results);
    void onDatabaseSearchError(const QString &error);
    void onSelectionChanged();
    void onInsertClicked();
    void onCopySmilesClicked();
    void onOpenInPubChem();

private:
    QLineEdit *m_queryEdit{nullptr};
    QComboBox *m_dbCombo{nullptr};
    QComboBox *m_typeCombo{nullptr};
    QPushButton *m_searchBtn{nullptr};
    QTableWidget *m_resultsTable{nullptr};

    // Inspector pane
    QLabel *m_recordHeaderLabel{nullptr};
    StructurePreviewWidget *m_previewWidget{nullptr};
    QTableWidget *m_computedPropsTable{nullptr};
    QTextEdit *m_synonymsEdit{nullptr};
    QTextEdit *m_vendorEdit{nullptr};
    QTextEdit *m_annotationsEdit{nullptr};
    QPushButton *m_insertBtn{nullptr};
    QPushButton *m_copySmilesBtn{nullptr};
    QPushButton *m_pubchemWebBtn{nullptr};

    QList<ChemicalRecord> m_currentResults;
    ChemicalRecord m_selectedRecord;
    QString m_initialProvider;

    void setupUi();
    void displayRecordDetails(const ChemicalRecord &rec);
};

} // namespace MolForge
