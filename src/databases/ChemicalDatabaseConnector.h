#pragma once

#include <QObject>
#include <QString>
#include <QList>
#include "databases/ChemicalRecord.h"

namespace MolForge {

enum class DatabaseQueryType {
    IupacName,
    CommonName,
    CasNumber,
    PubChemCid,
    ZincId,
    Smiles,
    InChI,
    ExactStructure,
    Substructure,
    Similarity
};

class ChemicalDatabaseConnector : public QObject {
    Q_OBJECT
public:
    explicit ChemicalDatabaseConnector(QObject *parent = nullptr) : QObject(parent) {}
    virtual ~ChemicalDatabaseConnector() = default;

    virtual QString databaseName() const = 0;
    virtual QString databaseDescription() const = 0;
    virtual bool supportsQueryType(DatabaseQueryType type) const = 0;

    // Asynchronous search API
    virtual void search(DatabaseQueryType type, const QString &queryString, int maxResults = 25) = 0;
    virtual void fetchDetails(const QString &recordId) = 0;

    // Synchronous helper for offline tests / scripting
    virtual QList<ChemicalRecord> searchSync(DatabaseQueryType type, const QString &queryString, int maxResults = 10, int timeoutMs = 5000) = 0;

signals:
    void searchCompleted(const QList<ChemicalRecord> &results);
    void searchError(const QString &error);
    void detailsCompleted(const ChemicalRecord &record);
};

} // namespace MolForge
