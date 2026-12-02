#pragma once

#include "ComputationalEngineBridge.h"

namespace MolForge {

class Psi4Bridge : public ComputationalEngineBridge {
    Q_OBJECT
public:
    explicit Psi4Bridge(QObject *parent = nullptr);
    ~Psi4Bridge() override = default;

    ComputationEngineType engineType() const override { return ComputationEngineType::Psi4; }
    QString engineName() const override { return "Psi4 Ab Initio Quantum Chemistry"; }
    QString engineVersion() const override { return "1.9.1 (Sherrill Lab, Georgia Tech)"; }
    QString licenseInfo() const override { return "LGPL v3"; }
    QString scientificScope() const override {
        return "Ab initio Hartree-Fock, Density Functional Theory (B3LYP, PBE0, wB97X-D), MP2, "
               "vibrational normal modes, TD-DFT electronic excitations, and NMR shielding tensors.";
    }
    QList<ComputationTask> supportedTasks() const override {
        return {
            ComputationTask::GeometryOptimization,
            ComputationTask::VibrationalFrequencies,
            ComputationTask::ExcitedStates_UVVis,
            ComputationTask::NmrShielding
        };
    }
    QString defaultBinaryName() const override { return "psi4"; }

    QString generateInputDeck(const Molecule &mol, const CalculationParameters &params) override;
    CalculationResult runSynchronous(const Molecule &mol, const CalculationParameters &params) override;

private:
    CalculationResult runInSilicoSimulation(const Molecule &mol, const CalculationParameters &params, const QString &deck);
};

} // namespace MolForge
