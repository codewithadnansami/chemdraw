#pragma once

#include <memory>
#include <QMap>
#include <QStringList>
#include "databases/ChemicalDatabaseConnector.h"

namespace MolForge {

class DatabaseRegistry {
public:
    static DatabaseRegistry& instance();

    void registerConnector(const std::shared_ptr<ChemicalDatabaseConnector> &connector);
    std::shared_ptr<ChemicalDatabaseConnector> connector(const QString &name) const;
    QStringList availableDatabases() const;

    // Search across all registered databases
    QList<ChemicalRecord> searchAllSync(DatabaseQueryType type, const QString &queryString, int maxPerDb = 10);

private:
    DatabaseRegistry();
    QMap<QString, std::shared_ptr<ChemicalDatabaseConnector>> m_connectors;
};

} // namespace MolForge
