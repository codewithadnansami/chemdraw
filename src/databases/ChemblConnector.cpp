#include "databases/ChemblConnector.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrlQuery>
#include <QtGlobal>

namespace MolForge {

ChemblConnector::ChemblConnector(QObject *parent)
    : ChemicalDatabaseConnector(parent),
      m_netManager(new QNetworkAccessManager(this)) {
    connect(m_netManager, &QNetworkAccessManager::finished,
            this, &ChemblConnector::onReplyFinished);
}

bool ChemblConnector::supportsQueryType(DatabaseQueryType type) const {
    switch (type) {
        case DatabaseQueryType::IupacName:
        case DatabaseQueryType::CommonName:
        case DatabaseQueryType::CasNumber:
        case DatabaseQueryType::Smiles:
        case DatabaseQueryType::InChI:
        case DatabaseQueryType::ExactStructure:
            return true;
        default:
            return false;
    }
}

QUrl ChemblConnector::buildSearchUrl(DatabaseQueryType type, const QString &query,
                                     int maxResults) const {
    Q_UNUSED(type);
    QUrl url("https://www.ebi.ac.uk/chembl/api/data/molecule");
    url.setPath(url.path() + "/search.json");
    QUrlQuery params;
    params.addQueryItem("q", query);
    params.addQueryItem("limit", QString::number(qBound(maxResults, 1, 100)));
    url.setQuery(params);
    return url;
}

void ChemblConnector::search(DatabaseQueryType type, const QString &queryString,
                             int maxResults) {
    const QString query = queryString.trimmed();
    if (query.isEmpty()) {
        emit searchCompleted({});
        return;
    }
    QNetworkRequest request(buildSearchUrl(type, query, maxResults));
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      "MolForge-ChemicalStudio/1.0 (ChEMBL Interface)");
    request.setRawHeader("Accept", "application/json");
    request.setAttribute(QNetworkRequest::Attribute(QNetworkRequest::User + 1), query);
    request.setTransferTimeout(8000);
    m_netManager->get(request);
}

void ChemblConnector::fetchDetails(const QString &recordId) {
    search(DatabaseQueryType::CommonName, recordId, 1);
}

void ChemblConnector::onReplyFinished(QNetworkReply *reply) {
    reply->deleteLater();
    if (reply->error() != QNetworkReply::NoError) {
        emit searchError("ChEMBL API error: " + reply->errorString());
        return;
    }

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(reply->readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        emit searchError("ChEMBL returned invalid JSON.");
        return;
    }

    QList<ChemicalRecord> results;
    const QJsonArray molecules = doc.object()["molecules"].toArray();
    for (const QJsonValue &value : molecules) {
        const QJsonObject molecule = value.toObject();
        ChemicalRecord record;
        record.sourceDatabase = "ChEMBL";
        record.recordId = molecule["molecule_chembl_id"].toString();
        record.recordUrl = "https://www.ebi.ac.uk/chembl/compound_report_card/"
                         + record.recordId + "/";

        const QJsonObject structures = molecule["molecule_structures"].toObject();
        record.smiles = structures["canonical_smiles"].toString();
        record.inchi = structures["standard_inchi"].toString();
        record.inchiKey = structures["standard_inchi_key"].toString();

        const QJsonObject properties = molecule["molecule_properties"].toObject();
        record.molecularFormula = properties["full_molformula"].toString();
        record.molecularWeight = properties["full_mwt"].toVariant().toDouble();
        record.exactMass = properties["mw_freebase"].toVariant().toDouble();
        record.logP = properties["alogp"].toVariant().toDouble();
        record.hasLogP = properties.contains("alogp");
        record.tpsa = properties["psa"].toVariant().toDouble();
        record.hasTpsa = properties.contains("psa");
        record.hBondDonors = properties["hbd"].toVariant().toInt();
        record.hBondAcceptors = properties["hba"].toVariant().toInt();
        record.rotatableBonds = properties["rtb"].toVariant().toInt();

        record.commonName = molecule["pref_name"].toString();
        if (record.commonName.isEmpty()) record.commonName = record.recordId;
        record.systematicName = record.commonName;
        if (!record.recordId.isEmpty()) results.append(record);
    }
    emit searchCompleted(results);
}

QList<ChemicalRecord> ChemblConnector::searchSync(DatabaseQueryType type,
                                                  const QString &queryString,
                                                  int maxResults,
                                                  int timeoutMs) {
    Q_UNUSED(type);
    Q_UNUSED(queryString);
    Q_UNUSED(maxResults);
    Q_UNUSED(timeoutMs);
    return {};
}

} // namespace MolForge
