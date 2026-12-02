#include "ComputationEngineManager.h"

namespace MolForge {

ComputationEngineManager& ComputationEngineManager::instance() {
    static ComputationEngineManager s_instance;
    return s_instance;
}

ComputationEngineManager::ComputationEngineManager() {
    m_sirius = std::make_unique<SiriusBridge>(this);
    m_rdkit = std::make_unique<RdkitSpectralCapability>(this);
    m_nmrshiftdb2 = std::make_unique<NmrShiftDb2Engine>(this);
    m_xtb = std::make_unique<XtbBridge>(this);
    m_psi4 = std::make_unique<Psi4Bridge>(this);
    m_nwchem = std::make_unique<NwchemBridge>(this);
}

ComputationalEngineBridge* ComputationEngineManager::engine(ComputationEngineType type) const {
    switch (type) {
    case ComputationEngineType::SIRIUS: return m_sirius.get();
    case ComputationEngineType::RDKit: return m_rdkit.get();
    case ComputationEngineType::NmrShiftDb2: return m_nmrshiftdb2.get();
    case ComputationEngineType::Xtb: return m_xtb.get();
    case ComputationEngineType::Psi4: return m_psi4.get();
    case ComputationEngineType::Nwchem: return m_nwchem.get();
    }
    return m_xtb.get();
}

QList<ComputationEngineType> ComputationEngineManager::allEngineTypes() const {
    return {
        ComputationEngineType::SIRIUS,
        ComputationEngineType::RDKit,
        ComputationEngineType::NmrShiftDb2,
        ComputationEngineType::Xtb,
        ComputationEngineType::Psi4,
        ComputationEngineType::Nwchem
    };
}

QString ComputationEngineManager::engineDisplayName(ComputationEngineType type) const {
    auto *e = engine(type);
    return e ? e->engineName() : "Unknown Engine";
}

QString ComputationEngineManager::engineLicense(ComputationEngineType type) const {
    auto *e = engine(type);
    return e ? e->licenseInfo() : "Unknown License";
}

CalculationResult ComputationEngineManager::runCalculation(const Molecule &mol, const CalculationParameters &params) {
    auto *e = engine(params.engine);
    if (!e) {
        CalculationResult err;
        err.success = false;
        err.executionLog = "Selected computational engine is not available.";
        return err;
    }
    return e->runSynchronous(mol, params);
}

} // namespace MolForge
