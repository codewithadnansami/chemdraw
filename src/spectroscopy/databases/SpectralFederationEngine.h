#pragma once

#include <memory>
#include <vector>
#include <QList>
#include <QString>
#include "spectroscopy/databases/SpectralDatabaseConnector.h"
#include "spectroscopy/databases/NistWebBookConnector.h"
#include "spectroscopy/databases/MassBankConnector.h"
#include "spectroscopy/databases/GnpsConnector.h"
#include "spectroscopy/databases/NmrShiftDb2Connector.h"
#include "spectroscopy/databases/SdbsConnector.h"

namespace MolForge {

class SpectralFederationEngine {
public:
    static SpectralFederationEngine& instance();

    QList<SpectralDatabaseConnector*> allConnectors() const;
    SpectralDatabaseConnector* connector(const QString &id) const;

    // Federated Multi-Database Searches
    QList<SpectralRecord> federatedSearch(const Molecule &mol, SpectrumType type);
    QList<SpectralRecord> federatedSearchByInChIKey(const QString &inchiKey, SpectrumType type);
    QList<SpectralRecord> federatedSearchByName(const QString &name, SpectrumType type);
    QList<SpectralRecord> federatedSearchByFormula(const QString &formula, SpectrumType type);

    // Spectral Library Similarity Search across all databases
    QList<SpectralRecord> federatedSimilaritySearch(const SpectrumData &querySpec, double minScore = 30.0);

private:
    SpectralFederationEngine();
    std::vector<std::unique_ptr<SpectralDatabaseConnector>> m_connectors;
};

} // namespace MolForge
