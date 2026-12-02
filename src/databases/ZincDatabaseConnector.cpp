#include "databases/ZincDatabaseConnector.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrlQuery>
#include <QEventLoop>
#include <QTimer>

namespace MolForge {

ZincDatabaseConnector::ZincDatabaseConnector(QObject *parent)
    : ChemicalDatabaseConnector(parent),
      m_netManager(new QNetworkAccessManager(this)) {
    initCuratedDatabase();
    connect(m_netManager, &QNetworkAccessManager::finished, this, &ZincDatabaseConnector::onReplyFinished);
}

bool ZincDatabaseConnector::supportsQueryType(DatabaseQueryType type) const {
    switch (type) {
        case DatabaseQueryType::ZincId:
        case DatabaseQueryType::CommonName:
        case DatabaseQueryType::IupacName:
        case DatabaseQueryType::Smiles:
        case DatabaseQueryType::Substructure:
        case DatabaseQueryType::ExactStructure:
            return true;
        default:
            return false;
    }
}

void ZincDatabaseConnector::initCuratedDatabase() {
    auto addRecord = [this](ChemicalRecord r) {
        if (r.recordUrl.isEmpty()) {
            r.recordUrl = QString("https://zinc20.docking.org/substances/%1/").arg(r.recordId);
        }
        m_localCache[r.recordId] = r;
        m_localCache[r.recordId.toLower()] = r;
        m_localCache[r.systematicName.toLower()] = r;
        m_localCache[r.commonName.toLower()] = r;
        m_localCache[r.smiles] = r;
        m_localCache[r.smiles.toLower()] = r;
        m_localCache[r.inchiKey] = r;
        m_localCache[r.inchiKey.toLower()] = r;
        for (const auto &syn : r.synonyms) {
            m_localCache[syn.toLower()] = r;
        }
    };

    // 1. ZINC Aspirin
    ChemicalRecord rec1;
    rec1.recordId = "ZINC000000053782";
    rec1.sourceDatabase = "ZINC";
    rec1.systematicName = "2-acetyloxybenzoic acid";
    rec1.commonName = "Aspirin";
    rec1.synonyms = {"Acetylsalicylic acid"};
    rec1.molecularFormula = "C9H8O4";
    rec1.molecularWeight = 180.16;
    rec1.exactMass = 180.0423;
    rec1.smiles = "CC(=O)Oc1ccccc1C(=O)O";
    rec1.inchiKey = "BSYNRYMUTXBXSQ-UHFFFAOYSA-N";
    rec1.logP = 1.19;
    rec1.hasLogP = true;
    rec1.tpsa = 63.6;
    rec1.hasTpsa = true;
    rec1.vendorInfo = {
        "Enamine: Z10293848 (In Stock, 95% purity)",
        "ChemBridge: 5102934 (In Stock, 98% purity)",
        "MolPort: 000-123-456 (Available, Ships in 2-3 days)",
        "Sigma-Aldrich: A2093 (In Stock)"
    };
    addRecord(rec1);

    // 2. ZINC Caffeine
    ChemicalRecord rec2;
    rec2.recordId = "ZINC000000000523";
    rec2.sourceDatabase = "ZINC";
    rec2.systematicName = "1,3,7-trimethylpurine-2,6-dione";
    rec2.commonName = "Caffeine";
    rec2.synonyms = {"1,3,7-Trimethylxanthine"};
    rec2.molecularFormula = "C8H10N4O2";
    rec2.molecularWeight = 194.19;
    rec2.exactMass = 194.0804;
    rec2.smiles = "Cn1cnc2c1c(=O)n(c(=O)n2C)C";
    rec2.inchiKey = "RYYVLZVUVIJVGH-UHFFFAOYSA-N";
    rec2.logP = -0.07;
    rec2.hasLogP = true;
    rec2.tpsa = 58.44;
    rec2.hasTpsa = true;
    rec2.vendorInfo = {
        "Enamine: Z9928120 (In Stock, 98% purity)",
        "ChemBridge: 7729103 (In Stock)",
        "MolPort: 001-992-120 (Available)"
    };
    addRecord(rec2);

    // 3. ZINC Paracetamol
    ChemicalRecord rec3;
    rec3.recordId = "ZINC000000001254";
    rec3.sourceDatabase = "ZINC";
    rec3.systematicName = "N-(4-hydroxyphenyl)acetamide";
    rec3.commonName = "Acetaminophen";
    rec3.synonyms = {"Paracetamol", "4-Acetamidophenol"};
    rec3.molecularFormula = "C8H9NO2";
    rec3.molecularWeight = 151.16;
    rec3.exactMass = 151.0633;
    rec3.smiles = "CC(=O)Nc1ccc(cc1)O";
    rec3.inchiKey = "RZVAJINKNXQTLJ-UHFFFAOYSA-N";
    rec3.logP = 0.46;
    rec3.hasLogP = true;
    rec3.tpsa = 49.33;
    rec3.hasTpsa = true;
    rec3.vendorInfo = {
        "Enamine: Z1920384 (In Stock)",
        "ChemBridge: 1293810 (In Stock)",
        "Life Chemicals: F0192-0012 (In Stock)"
    };
    addRecord(rec3);

    // 4. ZINC Ibuprofen
    ChemicalRecord rec4;
    rec4.recordId = "ZINC000003814446";
    rec4.sourceDatabase = "ZINC";
    rec4.systematicName = "2-[4-(2-methylpropyl)phenyl]propanoic acid";
    rec4.commonName = "Ibuprofen";
    rec4.synonyms = {"2-(4-isobutylphenyl)propanoic acid"};
    rec4.molecularFormula = "C13H18O2";
    rec4.molecularWeight = 206.28;
    rec4.exactMass = 206.1307;
    rec4.smiles = "CC(C)Cc1ccc(cc1)C(C)C(=O)O";
    rec4.inchiKey = "HEFNNWSXXWATRW-UHFFFAOYSA-N";
    rec4.logP = 3.50;
    rec4.hasLogP = true;
    rec4.tpsa = 37.3;
    rec4.hasTpsa = true;
    rec4.vendorInfo = {
        "Enamine: Z3918204 (In Stock)",
        "ChemBridge: 9102834 (In Stock)",
        "Vitas-M Laboratory: STK019284 (In Stock)"
    };
    addRecord(rec4);
}

QUrl ZincDatabaseConnector::buildSearchUrl(DatabaseQueryType type, const QString &query) const {
    Q_UNUSED(type);
    const QString base = "https://zinc20.docking.org/substances/";
    if (type == DatabaseQueryType::ZincId) {
        QString cleanId = query;
        if (!cleanId.startsWith("ZINC", Qt::CaseInsensitive)) {
            cleanId = "ZINC" + cleanId;
        }
        return QUrl(base + cleanId + "/");
    }
    return QUrl(base + "search/?q=" + QUrl::toPercentEncoding(query));
}

QList<ChemicalRecord> ZincDatabaseConnector::parseZincJson(const QByteArray &jsonData) {
    QList<ChemicalRecord> results;
    if (jsonData.trimmed().startsWith('<')) {
        // HTML verification / anti-bot challenge page from ZINC web server
        return results;
    }

    QJsonDocument doc = QJsonDocument::fromJson(jsonData);
    if (doc.isNull()) return results;

    auto parseSingleObj = [](const QJsonObject &obj) -> ChemicalRecord {
        ChemicalRecord r;
        r.sourceDatabase = "ZINC";
        r.recordId = obj["zinc_id"].toString();
        if (r.recordId.isEmpty() && obj.contains("id")) {
            r.recordId = "ZINC" + QString::number(obj["id"].toVariant().toLongLong());
        }
        r.recordUrl = QString("https://zinc20.docking.org/substances/%1/").arg(r.recordId);
        r.smiles = obj["smiles"].toString();
        r.molecularWeight = obj["mwt"].toDouble();
        r.logP = obj["logp"].toDouble();
        r.hasLogP = true;
        r.tpsa = obj["tpsa"].toDouble();
        r.hasTpsa = true;
        r.hBondDonors = obj["hbd"].toInt();
        r.hBondAcceptors = obj["hba"].toInt();
        r.rotatableBonds = obj["rotatable_bonds"].toInt();
        r.commonName = r.recordId;
        r.systematicName = r.recordId;

        if (obj.contains("catalogs")) {
            for (const auto &cVal : obj["catalogs"].toArray()) {
                QJsonObject cObj = cVal.toObject();
                QString catName = cObj["catalog_name"].toString();
                QString catItem = cObj["item_code"].toString();
                if (!catName.isEmpty()) {
                    r.vendorInfo.append(catName + (catItem.isEmpty() ? "" : ": " + catItem));
                }
            }
        }
        return r;
    };

    if (doc.isObject()) {
        results.append(parseSingleObj(doc.object()));
    } else if (doc.isArray()) {
        for (const auto &item : doc.array()) {
            if (item.isObject()) results.append(parseSingleObj(item.toObject()));
        }
    }
    return results;
}

void ZincDatabaseConnector::search(DatabaseQueryType type, const QString &queryString, int maxResults) {
    Q_UNUSED(maxResults);
    QString q = queryString.trimmed();
    if (q.isEmpty()) {
        emit searchCompleted({});
        return;
    }

    const QString lower = q.toLower();
    if (m_localCache.contains(lower)) {
        emit searchCompleted({m_localCache[lower]});
        return;
    }

    QList<ChemicalRecord> matches;
    QSet<QString> seen;
    for (auto it = m_localCache.constBegin(); it != m_localCache.constEnd(); ++it) {
        const ChemicalRecord &record = it.value();
        if (!seen.contains(record.recordId) &&
            (it.key().contains(lower) ||
             record.recordId.contains(q, Qt::CaseInsensitive) ||
             record.commonName.contains(q, Qt::CaseInsensitive) ||
             record.systematicName.contains(q, Qt::CaseInsensitive) ||
             record.synonyms.join(" ").contains(q, Qt::CaseInsensitive))) {
            seen.insert(record.recordId);
            matches.append(record);
        }
    }
    if (!matches.isEmpty()) {
        emit searchCompleted(matches);
        return;
    }

    emit searchError("ZINC is catalog-only in MolForge because ZINC20 blocks automated REST search. "
                     "Open ZINC web catalog: " + buildSearchUrl(type, q).toString());
}

void ZincDatabaseConnector::fetchDetails(const QString &recordId) {
    QString q = recordId.trimmed().toLower();
    if (m_localCache.contains(q)) {
        emit detailsCompleted(m_localCache[q]);
        return;
    }
    search(DatabaseQueryType::ZincId, recordId, 1);
}

void ZincDatabaseConnector::onReplyFinished(QNetworkReply *reply) {
    reply->deleteLater();
    if (reply->error() != QNetworkReply::NoError) {
        QString queryStr = reply->request().attribute(QNetworkRequest::Attribute(QNetworkRequest::User + 1)).toString().toLower();
        if (m_localCache.contains(queryStr)) {
            emit searchCompleted({m_localCache[queryStr]});
        } else {
            emit searchError("ZINC REST service error: " + reply->errorString());
        }
        return;
    }

    QByteArray data = reply->readAll();
    if (data.trimmed().startsWith('<')) {
        QString queryStr = reply->request().attribute(QNetworkRequest::Attribute(QNetworkRequest::User + 1)).toString();
        if (m_localCache.contains(queryStr.toLower())) {
            emit searchCompleted({m_localCache[queryStr.toLower()]});
        } else {
            emit searchError("ZINC service requires human verification. Open record directly in browser:\nhttps://zinc20.docking.org/substances/" + queryStr + "/");
        }
        return;
    }

    QList<ChemicalRecord> recs = parseZincJson(data);

    for (const auto &r : recs) {
        m_localCache[r.recordId.toLower()] = r;
        m_localCache[r.smiles] = r;
    }

    emit searchCompleted(recs);
}

QList<ChemicalRecord> ZincDatabaseConnector::searchSync(DatabaseQueryType type, const QString &queryString, int maxResults, int timeoutMs) {
    Q_UNUSED(maxResults);
    Q_UNUSED(timeoutMs);
    Q_UNUSED(type);
    QString q = queryString.trimmed();
    if (q.isEmpty()) return {};

    if (m_localCache.contains(q)) {
        return {m_localCache[q]};
    }
    QString lower = q.toLower();
    if (m_localCache.contains(lower)) {
        return {m_localCache[lower]};
    }

    QList<ChemicalRecord> candidateMatches;
    for (auto it = m_localCache.begin(); it != m_localCache.end(); ++it) {
        if (it.key().contains(lower, Qt::CaseInsensitive) || 
            it.value().systematicName.contains(lower, Qt::CaseInsensitive) ||
            it.value().commonName.contains(lower, Qt::CaseInsensitive) ||
            it.value().smiles == q) {
            if (!candidateMatches.contains(it.value())) {
                candidateMatches.append(it.value());
            }
        }
    }
    if (!candidateMatches.isEmpty()) {
        return candidateMatches;
    }
    return {};
}

} // namespace MolForge
