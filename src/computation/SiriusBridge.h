#pragma once

#include "ComputationalEngineBridge.h"

namespace MolForge {

class SiriusBridge : public ComputationalEngineBridge {
    Q_OBJECT
public:
    explicit SiriusBridge(QObject *parent = nullptr);
    ~SiriusBridge() override = default;

    ComputationEngineType engineType() const override { return ComputationEngineType::SIRIUS; }
    QString engineName() const override { return "SIRIUS MS/MS"; }
    QString engineVersion() const override { return "5.8.6 (Böcker Lab, Jena)"; }
    QString licenseInfo() const override { return "GPL v3 / AGPL v3"; }
    QString scientificScope() const override {
        return "High-resolution MS/MS fragmentation trees, isotope pattern evaluation, molecular formula identification, and CSI:FingerID.";
    }
    QList<ComputationTask> supportedTasks() const override {
        return { ComputationTask::MsMsFragmentation };
    }
    QString defaultBinaryName() const override { return "sirius"; }

    QString generateInputDeck(const Molecule &mol, const CalculationParameters &params) override;
    CalculationResult runSynchronous(const Molecule &mol, const CalculationParameters &params) override;

private:
    CalculationResult runInSilicoSimulation(const Molecule &mol, const CalculationParameters &params, const QString &deck);
};

} // namespace MolForge
