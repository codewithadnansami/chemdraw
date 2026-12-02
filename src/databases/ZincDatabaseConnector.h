#pragma once

#include "databases/ChemicalDatabaseConnector.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QMap>

namespace MolForge {

class ZincDatabaseConnector : public ChemicalDatabaseConnector {
    Q_OBJECT
public:
    explicit ZincDatabaseConnector(QObject *parent = nullptr);
    ~ZincDatabaseConnector() override = default;

    QString databaseName() const override { return "ZINC"; }
    QString databaseDescription() const override { return "ZINC20 Database of Commercially-Available Compounds (UCSF)"; }
    bool supportsQueryType(DatabaseQueryType type) const override;

    void search(DatabaseQueryType type, const QString &queryString, int maxResults = 25) override;
    void fetchDetails(const QString &recordId) override;

    QList<ChemicalRecord> searchSync(DatabaseQueryType type, const QString &queryString, int maxResults = 10, int timeoutMs = 4000) override;

    static QList<ChemicalRecord> parseZincJson(const QByteArray &jsonData);

private slots:
    void onReplyFinished(QNetworkReply *reply);

private:
    QNetworkAccessManager *m_netManager{nullptr};
    QMap<QString, ChemicalRecord> m_localCache;

    void initCuratedDatabase();
    QUrl buildSearchUrl(DatabaseQueryType type, const QString &query) const;
};

} // namespace MolForge
