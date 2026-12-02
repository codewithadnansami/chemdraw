#pragma once

#include "databases/ChemicalDatabaseConnector.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QMap>

namespace MolForge {

class PubChemConnector : public ChemicalDatabaseConnector {
    Q_OBJECT
public:
    explicit PubChemConnector(QObject *parent = nullptr);
    ~PubChemConnector() override = default;

    QString databaseName() const override { return "PubChem"; }
    QString databaseDescription() const override { return "NCBI PubChem PUG REST Chemical Database"; }
    bool supportsQueryType(DatabaseQueryType type) const override;

    void search(DatabaseQueryType type, const QString &queryString, int maxResults = 25) override;
    void fetchDetails(const QString &recordId) override;

    QList<ChemicalRecord> searchSync(DatabaseQueryType type, const QString &queryString, int maxResults = 10, int timeoutMs = 4000) override;

    // Helper to parse PubChem PUG REST JSON property tables
    static QList<ChemicalRecord> parsePubChemPropertiesJson(const QByteArray &jsonData);

private slots:
    void onReplyFinished(QNetworkReply *reply);

private:
    QNetworkAccessManager *m_netManager{nullptr};
    QMap<QString, ChemicalRecord> m_localCache;

    void initCuratedDatabase();
    QUrl buildSearchUrl(DatabaseQueryType type, const QString &query, int maxResults) const;
};

} // namespace MolForge
