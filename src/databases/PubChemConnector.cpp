#include "databases/PubChemConnector.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrlQuery>
#include <QEventLoop>
#include <QTimer>
#include <QDebug>

namespace MolForge {

PubChemConnector::PubChemConnector(QObject *parent)
    : ChemicalDatabaseConnector(parent),
      m_netManager(new QNetworkAccessManager(this)) {
    initCuratedDatabase();
    connect(m_netManager, &QNetworkAccessManager::finished, this, &PubChemConnector::onReplyFinished);
}

bool PubChemConnector::supportsQueryType(DatabaseQueryType type) const {
    switch (type) {
        case DatabaseQueryType::IupacName:
        case DatabaseQueryType::CommonName:
        case DatabaseQueryType::CasNumber:
        case DatabaseQueryType::PubChemCid:
        case DatabaseQueryType::Smiles:
        case DatabaseQueryType::InChI:
        case DatabaseQueryType::ExactStructure:
        case DatabaseQueryType::Substructure:
        case DatabaseQueryType::Similarity:
            return true;
        default:
            return false;
    }
}

void PubChemConnector::initCuratedDatabase() {
    auto addRecord = [this](ChemicalRecord r) {
        if (r.recordUrl.isEmpty() && r.recordId.startsWith("CID", Qt::CaseInsensitive)) {
            QString cleanCid = r.recordId;
            cleanCid.remove("CID", Qt::CaseInsensitive).remove(" ");
            r.recordUrl = "https://pubchem.ncbi.nlm.nih.gov/compound/" + cleanCid;
        }
        m_localCache[r.recordId] = r;
        m_localCache[r.recordId.toLower()] = r;
        m_localCache[r.systematicName.toLower()] = r;
        m_localCache[r.commonName.toLower()] = r;
        if (!r.casNumber.isEmpty()) m_localCache[r.casNumber.toLower()] = r;
        m_localCache[r.smiles] = r;
        m_localCache[r.smiles.toLower()] = r;
        m_localCache[r.inchiKey] = r;
        m_localCache[r.inchiKey.toLower()] = r;
        for (const auto &syn : r.synonyms) {
            m_localCache[syn.toLower()] = r;
        }
    };

    // 1. Aspirin
    ChemicalRecord aspirin;
    aspirin.recordId = "CID 2244";
    aspirin.sourceDatabase = "PubChem";
    aspirin.systematicName = "2-acetyloxybenzoic acid";
    aspirin.commonName = "Aspirin";
    aspirin.synonyms = {"Acetylsalicylic acid", "Ecotrin", "Empirin", "2-Acetoxybenzoic acid"};
    aspirin.casNumber = "50-78-2";
    aspirin.molecularFormula = "C9H8O4";
    aspirin.molecularWeight = 180.16;
    aspirin.exactMass = 180.04226;
    aspirin.smiles = "CC(=O)Oc1ccccc1C(=O)O";
    aspirin.inchi = "InChI=1S/C9H8O4/c1-6(10)13-8-5-3-2-4-7(8)9(11)12/h2-5H,1H3,(H,11,12)";
    aspirin.inchiKey = "BSYNRYMUTXBXSQ-UHFFFAOYSA-N";
    aspirin.logP = 1.19;
    aspirin.hasLogP = true;
    aspirin.tpsa = 63.6;
    aspirin.hasTpsa = true;
    aspirin.hBondDonors = 1;
    aspirin.hBondAcceptors = 4;
    aspirin.rotatableBonds = 3;
    aspirin.biologicalAnnotations = {"Analgesic", "Antipyretic", "Anti-inflammatory", "Cyclooxygenase (COX-1/COX-2) inhibitor"};
    aspirin.literatureRefs = {"PubMed: 11152012", "Merck Index: 885"};
    aspirin.vendorInfo = {"Sigma-Aldrich: A2093", "Acros Organics: 102581000"};
    addRecord(aspirin);

    // 2. Caffeine
    ChemicalRecord caffeine;
    caffeine.recordId = "CID 2519";
    caffeine.sourceDatabase = "PubChem";
    caffeine.systematicName = "1,3,7-trimethylpurine-2,6-dione";
    caffeine.commonName = "Caffeine";
    caffeine.synonyms = {"1,3,7-Trimethylxanthine", "Guaranine", "Theine", "No-Doz"};
    caffeine.casNumber = "58-08-2";
    caffeine.molecularFormula = "C8H10N4O2";
    caffeine.molecularWeight = 194.19;
    caffeine.exactMass = 194.08038;
    caffeine.smiles = "Cn1cnc2c1c(=O)n(c(=O)n2C)C";
    caffeine.inchi = "InChI=1S/C8H10N4O2/c1-10-4-9-6-5(10)7(13)12(3)8(14)11(6)2/h4H,1-3H3";
    caffeine.inchiKey = "RYYVLZVUVIJVGH-UHFFFAOYSA-N";
    caffeine.logP = -0.07;
    caffeine.hasLogP = true;
    caffeine.tpsa = 58.44;
    caffeine.hasTpsa = true;
    caffeine.hBondDonors = 0;
    caffeine.hBondAcceptors = 6;
    caffeine.rotatableBonds = 0;
    caffeine.biologicalAnnotations = {"CNS stimulant", "Adenosine receptor antagonist", "Phosphodiesterase inhibitor"};
    caffeine.literatureRefs = {"PubMed: 18088201", "Merck Index: 1618"};
    caffeine.vendorInfo = {"Sigma-Aldrich: C0750", "TCI: C0001"};
    addRecord(caffeine);

    // 3. Benzene
    ChemicalRecord benzene;
    benzene.recordId = "CID 241";
    benzene.sourceDatabase = "PubChem";
    benzene.systematicName = "benzene";
    benzene.commonName = "Benzene";
    benzene.synonyms = {"[6]annulene", "Benzol", "Cyclohexatriene"};
    benzene.casNumber = "71-43-2";
    benzene.molecularFormula = "C6H6";
    benzene.molecularWeight = 78.11;
    benzene.exactMass = 78.04695;
    benzene.smiles = "c1ccccc1";
    benzene.inchi = "InChI=1S/C6H6/c1-2-4-6-5-3-1/h1-6H";
    benzene.inchiKey = "UHOVQNZJYSORNB-UHFFFAOYSA-N";
    benzene.logP = 2.13;
    benzene.hasLogP = true;
    benzene.tpsa = 0.0;
    benzene.hasTpsa = true;
    benzene.hBondDonors = 0;
    benzene.hBondAcceptors = 0;
    benzene.rotatableBonds = 0;
    benzene.vendorInfo = {"Sigma-Aldrich: 270709", "Fisher Chemical: B/0500/17"};
    addRecord(benzene);

    // 4. Ethanol
    ChemicalRecord ethanol;
    ethanol.recordId = "CID 702";
    ethanol.sourceDatabase = "PubChem";
    ethanol.systematicName = "ethanol";
    ethanol.commonName = "Ethanol";
    ethanol.synonyms = {"Ethyl alcohol", "Grain alcohol", "EtOH", "Hydroxyethane"};
    ethanol.casNumber = "64-17-5";
    ethanol.molecularFormula = "C2H6O";
    ethanol.molecularWeight = 46.07;
    ethanol.exactMass = 46.04186;
    ethanol.smiles = "CCO";
    ethanol.inchi = "InChI=1S/C2H6O/c1-2-3/h3H,2H2,1H3";
    ethanol.inchiKey = "LFQSCWFLJHTTHZ-UHFFFAOYSA-N";
    ethanol.logP = -0.31;
    ethanol.hasLogP = true;
    ethanol.tpsa = 20.23;
    ethanol.hasTpsa = true;
    ethanol.hBondDonors = 1;
    ethanol.hBondAcceptors = 1;
    ethanol.rotatableBonds = 0;
    ethanol.vendorInfo = {"Sigma-Aldrich: 459836"};
    addRecord(ethanol);

    // 5. Water
    ChemicalRecord water;
    water.recordId = "CID 962";
    water.sourceDatabase = "PubChem";
    water.systematicName = "oxidane";
    water.commonName = "Water";
    water.synonyms = {"Dihydrogen monoxide", "Aqua", "H2O"};
    water.casNumber = "7732-18-5";
    water.molecularFormula = "H2O";
    water.molecularWeight = 18.015;
    water.exactMass = 18.01056;
    water.smiles = "O";
    water.inchi = "InChI=1S/H2O/h1H2";
    water.inchiKey = "XLYOFNOQVPJJNP-UHFFFAOYSA-N";
    water.logP = -0.50;
    water.hasLogP = true;
    water.tpsa = 1.0;
    water.hasTpsa = true;
    water.hBondDonors = 2;
    water.hBondAcceptors = 1;
    water.rotatableBonds = 0;
    addRecord(water);

    // 6. Paracetamol
    ChemicalRecord paracetamol;
    paracetamol.recordId = "CID 1983";
    paracetamol.sourceDatabase = "PubChem";
    paracetamol.systematicName = "N-(4-hydroxyphenyl)acetamide";
    paracetamol.commonName = "Acetaminophen";
    paracetamol.synonyms = {"Paracetamol", "Tylenol", "Panadol", "APAP", "4-Acetamidophenol"};
    paracetamol.casNumber = "103-90-2";
    paracetamol.molecularFormula = "C8H9NO2";
    paracetamol.molecularWeight = 151.16;
    paracetamol.exactMass = 151.06333;
    paracetamol.smiles = "CC(=O)Nc1ccc(cc1)O";
    paracetamol.inchi = "InChI=1S/C8H9NO2/c1-6(10)9-7-2-4-8(11)5-3-7/h2-5,11H,1H3,(H,9,10)";
    paracetamol.inchiKey = "RZVAJINKNXQTLJ-UHFFFAOYSA-N";
    paracetamol.logP = 0.46;
    paracetamol.hasLogP = true;
    paracetamol.tpsa = 49.33;
    paracetamol.hasTpsa = true;
    paracetamol.hBondDonors = 2;
    paracetamol.hBondAcceptors = 2;
    paracetamol.rotatableBonds = 1;
    paracetamol.biologicalAnnotations = {"Analgesic", "Antipyretic", "Cannabinoid receptor CB1 agonist metabolite AM404"};
    addRecord(paracetamol);

    // 7. Ibuprofen
    ChemicalRecord ibuprofen;
    ibuprofen.recordId = "CID 3672";
    ibuprofen.sourceDatabase = "PubChem";
    ibuprofen.systematicName = "2-[4-(2-methylpropyl)phenyl]propanoic acid";
    ibuprofen.commonName = "Ibuprofen";
    ibuprofen.synonyms = {"Advil", "Motrin", "Nurofen", "2-(4-isobutylphenyl)propanoic acid"};
    ibuprofen.casNumber = "15687-27-1";
    ibuprofen.molecularFormula = "C13H18O2";
    ibuprofen.molecularWeight = 206.28;
    ibuprofen.exactMass = 206.13068;
    ibuprofen.smiles = "CC(C)Cc1ccc(cc1)C(C)C(=O)O";
    ibuprofen.inchi = "InChI=1S/C13H18O2/c1-9(2)8-11-4-6-12(7-5-11)10(3)13(14)15/h4-7,9-10H,8H2,1-3H3,(H,14,15)";
    ibuprofen.inchiKey = "HEFNNWSXXWATRW-UHFFFAOYSA-N";
    ibuprofen.logP = 3.50;
    ibuprofen.hasLogP = true;
    ibuprofen.tpsa = 37.3;
    ibuprofen.hasTpsa = true;
    ibuprofen.hBondDonors = 1;
    ibuprofen.hBondAcceptors = 2;
    ibuprofen.rotatableBonds = 4;
    ibuprofen.biologicalAnnotations = {"Non-steroidal anti-inflammatory drug (NSAID)", "COX-1 and COX-2 inhibitor"};
    addRecord(ibuprofen);

    // 8. Doxorubicin
    ChemicalRecord doxorubicin;
    doxorubicin.recordId = "CID 31703";
    doxorubicin.sourceDatabase = "PubChem";
    doxorubicin.systematicName = "(7S,9S)-7-[(2R,4S,5S,6S)-4-amino-5-hydroxy-6-methyloxan-2-yl]oxy-6,9,11-trihydroxy-9-(2-hydroxyacetyl)-4-methoxy-8,10-dihydro-7H-tetracene-5,12-dione";
    doxorubicin.commonName = "Doxorubicin";
    doxorubicin.synonyms = {"Adriamycin", "14-Hydroxydaunomycin", "Rubex"};
    doxorubicin.casNumber = "23214-92-8";
    doxorubicin.molecularFormula = "C27H29NO11";
    doxorubicin.molecularWeight = 543.52;
    doxorubicin.exactMass = 543.17406;
    doxorubicin.smiles = "CC1C(C(CC(O1)OC2CC(CC3=C2C(=C4C(=C3O)C(=O)C5=C(C4=O)C(=CC=C5)OC)O)(C(=O)CO)O)N)O";
    doxorubicin.inchi = "InChI=1S/C27H29NO11/c1-10-21(29)13(28)6-17(38-10)39-14-8-27(36,16(31)9-30)7-12-19(14)26(35)24-23(25(12)34)22(33)18-11(4-2-3-15(18)37-2)20(24)32/h2-4,10,13-14,17,21,29-30,34-36H,6-9,28H2,1-2H3";
    doxorubicin.inchiKey = "AOJJSUZBOXZQNB-VTUSCLAZSA-N";
    doxorubicin.logP = 1.27;
    doxorubicin.hasLogP = true;
    doxorubicin.tpsa = 206.1;
    doxorubicin.hasTpsa = true;
    doxorubicin.hBondDonors = 6;
    doxorubicin.hBondAcceptors = 12;
    doxorubicin.rotatableBonds = 5;
    doxorubicin.biologicalAnnotations = {"Anthracycline antineoplastic antibiotic", "DNA topoisomerase II inhibitor", "DNA intercalator"};
    addRecord(doxorubicin);
}

QUrl PubChemConnector::buildSearchUrl(DatabaseQueryType type, const QString &query, int maxResults) const {
    const QString base = "https://pubchem.ncbi.nlm.nih.gov/rest/pug/compound/";
    const QString propList = "IUPACName,MolecularFormula,MolecularWeight,ExactMass,CanonicalSMILES,ConnectivitySMILES,InChI,InChIKey,XLogP,TPSA,HBondDonorCount,HBondAcceptorCount,RotatableBondCount";

    switch (type) {
        case DatabaseQueryType::IupacName:
        case DatabaseQueryType::CommonName:
        case DatabaseQueryType::CasNumber:
            return QUrl(base + "name/" + QUrl::toPercentEncoding(query) + "/property/" + propList + "/JSON");

        case DatabaseQueryType::PubChemCid: {
            QString cleanCid = query;
            cleanCid.remove("CID", Qt::CaseInsensitive).remove(" ");
            return QUrl(base + "cid/" + cleanCid + "/property/" + propList + "/JSON");
        }

        case DatabaseQueryType::Smiles:
            return QUrl(base + "smiles/" + QUrl::toPercentEncoding(query) + "/property/" + propList + "/JSON");

        case DatabaseQueryType::ExactStructure:
            return QUrl(base + "fastidentity/smiles/" + QUrl::toPercentEncoding(query)
                        + "/property/" + propList + "/JSON?identity_type=same_stereo");

        case DatabaseQueryType::InChI:
            if (query.contains("-") && query.length() == 27) {
                return QUrl(base + "inchikey/" + QUrl::toPercentEncoding(query) + "/property/" + propList + "/JSON");
            }
            return QUrl(base + "inchi/property/" + propList + "/JSON?inchi=" + QUrl::toPercentEncoding(query));

        case DatabaseQueryType::Similarity:
            return QUrl(base + "fastsimilarity_2d/smiles/" + QUrl::toPercentEncoding(query) + "/property/" + propList + "/JSON?Threshold=85&MaxRecords=" + QString::number(maxResults));

        case DatabaseQueryType::Substructure:
            return QUrl(base + "fastsubstructure/smiles/" + QUrl::toPercentEncoding(query) + "/property/" + propList + "/JSON?MaxRecords=" + QString::number(maxResults));

        default:
            return QUrl(base + "name/" + QUrl::toPercentEncoding(query) + "/property/" + propList + "/JSON");
    }
}

QList<ChemicalRecord> PubChemConnector::parsePubChemPropertiesJson(const QByteArray &jsonData) {
    QList<ChemicalRecord> records;
    QJsonDocument doc = QJsonDocument::fromJson(jsonData);
    if (!doc.isObject()) return records;

    QJsonObject root = doc.object();
    if (!root.contains("PropertyTable")) return records;

    QJsonObject pt = root["PropertyTable"].toObject();
    QJsonArray propArray = pt["Properties"].toArray();

    for (const auto &itemVal : propArray) {
        QJsonObject p = itemVal.toObject();
        ChemicalRecord rec;
        rec.sourceDatabase = "PubChem";
        qint64 cidVal = p["CID"].toVariant().toLongLong();
        rec.recordId = "CID " + QString::number(cidVal);
        rec.recordUrl = QString("https://pubchem.ncbi.nlm.nih.gov/compound/%1").arg(cidVal);
        rec.systematicName = p["IUPACName"].toString();
        rec.molecularFormula = p["MolecularFormula"].toString();
        rec.molecularWeight = p["MolecularWeight"].toVariant().toDouble();
        rec.exactMass = p["ExactMass"].toVariant().toDouble();
        if (p.contains("CanonicalSMILES") && !p["CanonicalSMILES"].toString().isEmpty()) {
            rec.smiles = p["CanonicalSMILES"].toString();
        } else if (p.contains("ConnectivitySMILES")) {
            rec.smiles = p["ConnectivitySMILES"].toString();
        }
        rec.inchi = p["InChI"].toString();
        rec.inchiKey = p["InChIKey"].toString();
        
        if (p.contains("XLogP")) {
            rec.logP = p["XLogP"].toVariant().toDouble();
            rec.hasLogP = true;
        }
        if (p.contains("TPSA")) {
            rec.tpsa = p["TPSA"].toVariant().toDouble();
            rec.hasTpsa = true;
        }
        rec.hBondDonors = p["HBondDonorCount"].toInt();
        rec.hBondAcceptors = p["HBondAcceptorCount"].toInt();
        rec.rotatableBonds = p["RotatableBondCount"].toInt();

        records.append(rec);
    }
    return records;
}

void PubChemConnector::search(DatabaseQueryType type, const QString &queryString, int maxResults) {
    QString q = queryString.trimmed();
    if (q.isEmpty()) {
        emit searchCompleted({});
        return;
    }

    // Check local cache first
    if (m_localCache.contains(q)) {
        emit searchCompleted({m_localCache[q]});
        return;
    }
    QString lower = q.toLower();
    if (m_localCache.contains(lower)) {
        emit searchCompleted({m_localCache[lower]});
        return;
    }

    QUrl url = buildSearchUrl(type, q, maxResults);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, "MolForge-ChemicalStudio/1.0 (Desktop Scientific Application)");
    request.setAttribute(QNetworkRequest::Attribute(QNetworkRequest::User + 1), q);
    request.setTransferTimeout(8000);

    m_netManager->get(request);
}

void PubChemConnector::fetchDetails(const QString &recordId) {
    QString q = recordId.trimmed().toLower();
    if (m_localCache.contains(q)) {
        emit detailsCompleted(m_localCache[q]);
        return;
    }
    search(DatabaseQueryType::PubChemCid, recordId, 1);
}

void PubChemConnector::onReplyFinished(QNetworkReply *reply) {
    if (reply->request().attribute(QNetworkRequest::Attribute(QNetworkRequest::User + 2)).toBool()) {
        return;
    }

    reply->deleteLater();
    if (reply->error() != QNetworkReply::NoError) {
        // Network error / offline
        QString queryStr = reply->request().attribute(QNetworkRequest::Attribute(QNetworkRequest::User + 1)).toString().toLower();
        if (m_localCache.contains(queryStr)) {
            emit searchCompleted({m_localCache[queryStr]});
        } else {
            emit searchError("PubChem PUG REST service error: " + reply->errorString());
        }
        return;
    }

    QByteArray data = reply->readAll();
    QList<ChemicalRecord> recs = parsePubChemPropertiesJson(data);

    // Cache results
    for (const auto &r : recs) {
        m_localCache[r.recordId.toLower()] = r;
        m_localCache[r.systematicName.toLower()] = r;
        m_localCache[r.smiles] = r;
    }

    emit searchCompleted(recs);
}

QList<ChemicalRecord> PubChemConnector::searchSync(DatabaseQueryType type, const QString &queryString, int maxResults, int timeoutMs) {
    QString q = queryString.trimmed();
    if (q.isEmpty()) return {};

    if (type != DatabaseQueryType::ExactStructure) {
        if (m_localCache.contains(q)) {
            return {m_localCache[q]};
        }
        QString lower = q.toLower();
        if (m_localCache.contains(lower)) {
            return {m_localCache[lower]};
        }
    } else {
        const QString key = q.toLower();
        if (m_localCache.contains(key)) {
            return {m_localCache[key]};
        }
    }

    QUrl url = buildSearchUrl(type, q, maxResults);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, "MolForge-ChemicalStudio/1.0");
    request.setTransferTimeout(timeoutMs);
    request.setAttribute(QNetworkRequest::Attribute(QNetworkRequest::User + 2), true);

    QNetworkReply *reply = m_netManager->get(request);
    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);

    connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);

    timer.start(timeoutMs);
    loop.exec();

    if (!timer.isActive() || reply->error() != QNetworkReply::NoError) {
        qWarning() << "PubChem PUG REST lookup failed for" << url
                   << (timer.isActive() ? reply->errorString() : QStringLiteral("request timed out"));
        reply->abort();
        reply->deleteLater();
        return {};
    }

    QByteArray data = reply->readAll();
    reply->deleteLater();
    return parsePubChemPropertiesJson(data);
}

} // namespace MolForge
