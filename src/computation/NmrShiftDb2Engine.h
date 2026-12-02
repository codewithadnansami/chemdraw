#pragma once

#include "ComputationalEngineBridge.h"
#include "spectroscopy/databases/NmrShiftDb2Connector.h"

namespace MolForge {

class NmrShiftDb2Engine : public ComputationalEngineBridge {
    Q_OBJECT
public:
    explicit NmrShiftDb2Engine(QObject *parent = nullptr);
    ~NmrShiftDb2Engine() override = default;

    ComputationEngineType engineType() const override { return ComputationEngineType::NmrShiftDb2; }
    QString engineName() const override { return "nmrshiftdb2 Open NMR Engine"; }
    QString engineVersion() const override { return "2.2.0 (Open Database & HOSE Code Predictor)"; }
    QString licenseInfo() const override { return "CC BY-SA 3.0 / Open Source"; }
    QString scientificScope() const override {
        return "HOSE (Hierarchical Organization of Spherical Environments) code chemical shift prediction, "
               "empirical topological environment matching, and validation against the open nmrshiftdb2 benchmark repository.";
    }
    QList<ComputationTask> supportedTasks() const override {
        return { ComputationTask::NmrShielding };
    }
    QString defaultBinaryName() const override { return "java"; }

    QString generateInputDeck(const Molecule &mol, const CalculationParameters &params) override;
    CalculationResult runSynchronous(const Molecule &mol, const CalculationParameters &params) override;

    // HOSE Code generation up to sphere 4
    static QString generateHoseCode(const Molecule &mol, uint64_t rootAtomId, int maxSphere = 4);

private:
    NmrShiftDb2Connector m_connector;
};

} // namespace MolForge
