#pragma once

#include "databases/ChemicalDatabaseConnector.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QMap>

namespace MolForge {

class ChemblConnector : public ChemicalDatabaseConnector {
    Q_OBJECT
public:
    explicit ChemblConnector(QObject *parent = nullptr);
    ~ChemblConnector() override = default;

    QString databaseName() const override { return "ChEMBL"; }
    QString databaseDescription() const override { return "EMBL-EBI ChEMBL bioactive molecules API"; }
    bool supportsQueryType(DatabaseQueryType type) const override;
    void search(DatabaseQueryType type, const QString &queryString, int maxResults = 25) override;
    void fetchDetails(const QString &recordId) override;
    QList<ChemicalRecord> searchSync(DatabaseQueryType type, const QString &queryString,
                                     int maxResults = 10, int timeoutMs = 5000) override;

private slots:
    void onReplyFinished(QNetworkReply *reply);

private:
    QNetworkAccessManager *m_netManager{nullptr};
    QMap<QString, QString> m_pendingQueries;
    QUrl buildSearchUrl(DatabaseQueryType type, const QString &query, int maxResults) const;
};

} // namespace MolForge
