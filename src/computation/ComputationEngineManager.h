#pragma once

#include "ComputationalTypes.h"
#include "ComputationalEngineBridge.h"
#include "SiriusBridge.h"
#include "RdkitSpectralCapability.h"
#include "NmrShiftDb2Engine.h"
#include "XtbBridge.h"
#include "Psi4Bridge.h"
#include "NwchemBridge.h"
#include <QObject>
#include <QMap>
#include <memory>

namespace MolForge {

class ComputationEngineManager : public QObject {
    Q_OBJECT
public:
    static ComputationEngineManager& instance();

    ComputationalEngineBridge* engine(ComputationEngineType type) const;
    QList<ComputationEngineType> allEngineTypes() const;
    QString engineDisplayName(ComputationEngineType type) const;
    QString engineLicense(ComputationEngineType type) const;

    // Run unified calculation
    CalculationResult runCalculation(const Molecule &mol, const CalculationParameters &params);

private:
    ComputationEngineManager();
    ~ComputationEngineManager() override = default;

    std::unique_ptr<SiriusBridge> m_sirius;
    std::unique_ptr<RdkitSpectralCapability> m_rdkit;
    std::unique_ptr<NmrShiftDb2Engine> m_nmrshiftdb2;
    std::unique_ptr<XtbBridge> m_xtb;
    std::unique_ptr<Psi4Bridge> m_psi4;
    std::unique_ptr<NwchemBridge> m_nwchem;
};

} // namespace MolForge
