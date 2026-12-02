#pragma once

#include "computation/ComputationEngineManager.h"
#include "model/Molecule.h"
#include <QDialog>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QTextEdit>
#include <QTableWidget>
#include <QLabel>
#include <QPushButton>
#include <QProgressBar>
#include <QTabWidget>

namespace MolForge {

class ComputationalChemistryDialog : public QDialog {
    Q_OBJECT
public:
    explicit ComputationalChemistryDialog(const Molecule &mol, QWidget *parent = nullptr);
    ~ComputationalChemistryDialog() override = default;

    const Molecule& currentMolecule() const { return m_mol; }
    const CalculationResult& latestResult() const { return m_latestResult; }

signals:
    void applyOptimizedGeometryRequested(const Molecule &mol);
    void openSpectroscopyStudioRequested(const Molecule &mol);

private slots:
    void onEngineChanged(int index);
    void onTaskChanged(int index);
    void onMethodOrBasisChanged();
    void onRegenerateDeck();
    void onRunCalculation();
    void onExportDeck();
    void onApplyGeometry();
    void onSendToSpectroscopyStudio();

private:
    void setupUi();
    void updateEngineInfoBadge();
    void updateMethodAndBasisCombos();
    void populateResultsUi(const CalculationResult &res);
    void populateValidationUi(const DatasetValidationResult &val);

    Molecule m_mol;
    CalculationResult m_latestResult;
    CalculationParameters m_params;

    // Controls
    QComboBox *m_engineCombo{nullptr};
    QLabel *m_engineBadge{nullptr};
    QLabel *m_engineLicenseLabel{nullptr};
    QComboBox *m_taskCombo{nullptr};
    QComboBox *m_methodCombo{nullptr};
    QComboBox *m_basisCombo{nullptr};
    QComboBox *m_solventCombo{nullptr};
    QSpinBox *m_chargeSpin{nullptr};
    QSpinBox *m_multSpin{nullptr};
    QDoubleSpinBox *m_collisionEnergySpin{nullptr};

    QPushButton *m_runBtn{nullptr};
    QPushButton *m_exportDeckBtn{nullptr};
    QPushButton *m_applyGeomBtn{nullptr};
    QPushButton *m_sendSpecBtn{nullptr};
    QProgressBar *m_progressBar{nullptr};

    // Tabs
    QTabWidget *m_mainTabs{nullptr};
    QTextEdit *m_deckEditor{nullptr};
    QTextEdit *m_consoleLog{nullptr};

    // Results Tab
    QLabel *m_valTotalEnergy{nullptr};
    QLabel *m_valDipole{nullptr};
    QLabel *m_valHomoLumo{nullptr};
    QLabel *m_valZpe{nullptr};
    QTableWidget *m_resultsTable{nullptr};

    // Validation Tab
    QLabel *m_benchmarkDatasetLabel{nullptr};
    QLabel *m_valPearsonR{nullptr};
    QLabel *m_valRmsd{nullptr};
    QLabel *m_valMae{nullptr};
    QLabel *m_valScaleFactor{nullptr};
    QLabel *m_scientificVerdictLabel{nullptr};
    QTableWidget *m_residualsTable{nullptr};
};

} // namespace MolForge
