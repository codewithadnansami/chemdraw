#pragma once

#include "ComputationalEngineBridge.h"

namespace MolForge {

class NwchemBridge : public ComputationalEngineBridge {
    Q_OBJECT
public:
    explicit NwchemBridge(QObject *parent = nullptr);
    ~NwchemBridge() override = default;

    ComputationEngineType engineType() const override { return ComputationEngineType::Nwchem; }
    QString engineName() const override { return "NWChem High-Performance Chemistry"; }
    QString engineVersion() const override { return "7.2.2 (Pacific Northwest National Lab)"; }
    QString licenseInfo() const override { return "ECL 2.0 (Educational Community License)"; }
    QString scientificScope() const override {
        return "Scalable ab initio DFT, MP2, coupled cluster, harmonic vibrational normal modes, "
               "Mulliken/Lowdin population analysis, TD-DFT, and NMR shielding tensors.";
    }
    QList<ComputationTask> supportedTasks() const override {
        return {
            ComputationTask::GeometryOptimization,
            ComputationTask::VibrationalFrequencies,
            ComputationTask::ExcitedStates_UVVis,
            ComputationTask::NmrShielding
        };
    }
    QString defaultBinaryName() const override { return "nwchem"; }

    QString generateInputDeck(const Molecule &mol, const CalculationParameters &params) override;
    CalculationResult runSynchronous(const Molecule &mol, const CalculationParameters &params) override;

private:
    CalculationResult runInSilicoSimulation(const Molecule &mol, const CalculationParameters &params, const QString &deck);
};

} // namespace MolForge
