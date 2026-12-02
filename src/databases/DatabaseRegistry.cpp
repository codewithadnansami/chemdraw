#include "databases/DatabaseRegistry.h"
#include "databases/PubChemConnector.h"
#include "databases/ZincDatabaseConnector.h"
#include "databases/ChemblConnector.h"

namespace MolForge {

DatabaseRegistry& DatabaseRegistry::instance() {
    static DatabaseRegistry registry;
    return registry;
}

DatabaseRegistry::DatabaseRegistry() {
    // Default built-in scientific databases
    registerConnector(std::make_shared<PubChemConnector>());
    registerConnector(std::make_shared<ZincDatabaseConnector>());
    registerConnector(std::make_shared<ChemblConnector>());
}

void DatabaseRegistry::registerConnector(const std::shared_ptr<ChemicalDatabaseConnector> &connector) {
    if (connector) {
        m_connectors[connector->databaseName()] = connector;
    }
}

std::shared_ptr<ChemicalDatabaseConnector> DatabaseRegistry::connector(const QString &name) const {
    if (m_connectors.contains(name)) {
        return m_connectors[name];
    }
    return nullptr;
}

QStringList DatabaseRegistry::availableDatabases() const {
    return m_connectors.keys();
}

QList<ChemicalRecord> DatabaseRegistry::searchAllSync(DatabaseQueryType type, const QString &queryString, int maxPerDb) {
    QList<ChemicalRecord> combined;
    for (const auto &conn : m_connectors) {
        if (conn->supportsQueryType(type)) {
            QList<ChemicalRecord> recs = conn->searchSync(type, queryString, maxPerDb);
            for (const auto &r : recs) {
                if (!combined.contains(r)) {
                    combined.append(r);
                }
            }
        }
    }
    return combined;
}

} // namespace MolForge
