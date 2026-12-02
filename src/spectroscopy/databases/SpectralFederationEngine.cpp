#include "spectroscopy/databases/SpectralFederationEngine.h"
#include "spectroscopy/SpectralSimilarityEngine.h"
#include "chemistry/ChemistryEngine.h"
#include <algorithm>

namespace MolForge {

SpectralFederationEngine& SpectralFederationEngine::instance() {
    static SpectralFederationEngine s_instance;
    return s_instance;
}

SpectralFederationEngine::SpectralFederationEngine() {
    m_connectors.push_back(std::make_unique<NistWebBookConnector>());
    m_connectors.push_back(std::make_unique<MassBankConnector>());
    m_connectors.push_back(std::make_unique<GnpsConnector>());
    m_connectors.push_back(std::make_unique<NmrShiftDb2Connector>());
    m_connectors.push_back(std::make_unique<SdbsConnector>());
}

QList<SpectralDatabaseConnector*> SpectralFederationEngine::allConnectors() const {
    QList<SpectralDatabaseConnector*> list;
    for (const auto &c : m_connectors) {
        list.append(c.get());
    }
    return list;
}

SpectralDatabaseConnector* SpectralFederationEngine::connector(const QString &id) const {
    for (const auto &c : m_connectors) {
        if (c->id().compare(id, Qt::CaseInsensitive) == 0) {
            return c.get();
        }
    }
    return nullptr;
}

QList<SpectralRecord> SpectralFederationEngine::federatedSearch(const Molecule &mol, SpectrumType type) {
    QList<SpectralRecord> combined;
    QString inchiKey = ChemistryEngine::instance().toInChIKey(mol);
    QString formula = mol.formula();

    for (const auto &c : m_connectors) {
        if (!c->supportedTechniques().contains(type)) continue;

        QList<SpectralRecord> res;
        if (!inchiKey.isEmpty()) {
            res = c->searchByInChIKey(inchiKey, type);
        }
        if (res.isEmpty() && !formula.isEmpty()) {
            res = c->searchByFormula(formula, type);
        }
        combined.append(res);
    }
    return combined;
}

QList<SpectralRecord> SpectralFederationEngine::federatedSearchByInChIKey(const QString &inchiKey, SpectrumType type) {
    QList<SpectralRecord> combined;
    for (const auto &c : m_connectors) {
        if (c->supportedTechniques().contains(type)) {
            combined.append(c->searchByInChIKey(inchiKey, type));
        }
    }
    return combined;
}

QList<SpectralRecord> SpectralFederationEngine::federatedSearchByName(const QString &name, SpectrumType type) {
    QList<SpectralRecord> combined;
    for (const auto &c : m_connectors) {
        if (c->supportedTechniques().contains(type)) {
            combined.append(c->searchByName(name, type));
        }
    }
    return combined;
}

QList<SpectralRecord> SpectralFederationEngine::federatedSearchByFormula(const QString &formula, SpectrumType type) {
    QList<SpectralRecord> combined;
    for (const auto &c : m_connectors) {
        if (c->supportedTechniques().contains(type)) {
            combined.append(c->searchByFormula(formula, type));
        }
    }
    return combined;
}

QList<SpectralRecord> SpectralFederationEngine::federatedSimilaritySearch(const SpectrumData &querySpec, double minScore) {
    QList<SpectralRecord> matches;
    for (const auto &c : m_connectors) {
        if (!c->supportedTechniques().contains(querySpec.type)) continue;
        auto list = c->searchSimilar(querySpec, minScore);
        matches.append(list);
    }

    // Sort by match score descending
    std::sort(matches.begin(), matches.end(), [](const SpectralRecord &a, const SpectralRecord &b) {
        return a.matchScore > b.matchScore;
    });

    return matches;
}

} // namespace MolForge
