#pragma once

#include "ComputationalEngineBridge.h"

namespace MolForge {

class XtbBridge : public ComputationalEngineBridge {
    Q_OBJECT
public:
    explicit XtbBridge(QObject *parent = nullptr);
    ~XtbBridge() override = default;

    ComputationEngineType engineType() const override { return ComputationEngineType::Xtb; }
    QString engineName() const override { return "xtb Semiempirical Quantum"; }
    QString engineVersion() const override { return "6.6.1 (Grimme Lab, University of Bonn)"; }
    QString licenseInfo() const override { return "LGPL v3"; }
    QString scientificScope() const override {
        return "Extended Tight-Binding semiempirical quantum chemistry (GFN2-xTB, GFN1-xTB, GFN-FF) "
               "for fast, lower-cost geometry optimizations, harmonic vibrational frequencies, and electronic properties.";
    }
    QList<ComputationTask> supportedTasks() const override {
        return {
            ComputationTask::GeometryOptimization,
            ComputationTask::VibrationalFrequencies,
            ComputationTask::ExcitedStates_UVVis
        };
    }
    QString defaultBinaryName() const override { return "xtb"; }

    QString generateInputDeck(const Molecule &mol, const CalculationParameters &params) override;
    CalculationResult runSynchronous(const Molecule &mol, const CalculationParameters &params) override;

private:
    CalculationResult runInSilicoSimulation(const Molecule &mol, const CalculationParameters &params, const QString &deck);
};

} // namespace MolForge
