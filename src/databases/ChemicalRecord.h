#pragma once

#include <QString>
#include <QStringList>
#include <QJsonObject>
#include <QJsonArray>

namespace MolForge {

struct ChemicalRecord {
    QString recordId;           // e.g. "CID 2244" or "ZINC000000053782"
    QString sourceDatabase;     // "PubChem", "ZINC", etc.
    QString systematicName;     // IUPAC systematic name
    QString commonName;         // Principal common name
    QStringList synonyms;       // Alternative names, trade names
    QString casNumber;          // CAS Registry Number (if known)
    
    // Physical & Chemical Properties
    QString molecularFormula;
    double molecularWeight{0.0};
    double exactMass{0.0};
    QString smiles;             // Canonical SMILES
    QString inchi;              // Standard InChI
    QString inchiKey;           // Standard InChIKey
    
    // Computed Descriptors
    double logP{0.0};
    bool hasLogP{false};
    double tpsa{0.0};
    bool hasTpsa{false};
    int hBondDonors{0};
    int hBondAcceptors{0};
    int rotatableBonds{0};
    
    // Commercial & Literature Data
    QStringList vendorInfo;             // Vendor names, catalogs
    QStringList biologicalAnnotations;  // Bioassay / pharmacology summary
    QStringList literatureRefs;         // PubMed / DOI citations
    
    // Structure Data (SDF / Molfile 2D format if provided)
    QString structure2D;
    QString recordUrl;                  // Direct URL to web record (PubChem / ZINC)

    bool operator==(const ChemicalRecord &other) const {
        return recordId == other.recordId && sourceDatabase == other.sourceDatabase;
    }

    QJsonObject toJson() const {
        QJsonObject obj;
        obj["recordId"] = recordId;
        obj["sourceDatabase"] = sourceDatabase;
        obj["recordUrl"] = recordUrl;
        obj["systematicName"] = systematicName;
        obj["commonName"] = commonName;
        obj["synonyms"] = QJsonArray::fromStringList(synonyms);
        obj["casNumber"] = casNumber;
        obj["molecularFormula"] = molecularFormula;
        obj["molecularWeight"] = molecularWeight;
        obj["exactMass"] = exactMass;
        obj["smiles"] = smiles;
        obj["inchi"] = inchi;
        obj["inchiKey"] = inchiKey;
        if (hasLogP) obj["logP"] = logP;
        if (hasTpsa) obj["tpsa"] = tpsa;
        obj["hBondDonors"] = hBondDonors;
        obj["hBondAcceptors"] = hBondAcceptors;
        obj["rotatableBonds"] = rotatableBonds;
        obj["vendorInfo"] = QJsonArray::fromStringList(vendorInfo);
        obj["biologicalAnnotations"] = QJsonArray::fromStringList(biologicalAnnotations);
        obj["literatureRefs"] = QJsonArray::fromStringList(literatureRefs);
        obj["structure2D"] = structure2D;
        return obj;
    }
};

} // namespace MolForge
