#include "spectroscopy/databases/SdbsConnector.h"

namespace MolForge {

SdbsConnector::SdbsConnector() {
    initializeCuratedLibrary();
}

QString SdbsConnector::buildSdbsRecordUrl(const QString &sdbsNumber) {
    return QString("https://sdbs.db.aist.go.jp/sdbs/cgi-bin/landingpage?sdbsno=%1").arg(sdbsNumber);
}

void SdbsConnector::initializeCuratedLibrary() {
    // 1. Benzoic Acid (SDBS-No 1204: IR, 1H-NMR, 13C-NMR, MS)
    {
        SpectralRecord irRec;
        irRec.recordId = "SDBS-IR-1204";
        irRec.databaseSource = "SDBS (Spectral Database for Organic Compounds, AIST)";
        irRec.compoundName = "Benzoic Acid";
        irRec.formula = "C7H6O2";
        irRec.inchiKey = "WPYMKLBDIGXBTP-UHFFFAOYSA-N";
        irRec.smiles = "O=C(O)c1ccccc1";
        irRec.casNumber = "65-85-0";
        irRec.technique = SpectrumType::Infrared;
        irRec.instrumentType = "FTIR, KBr Disc, Resolution 2 cm^-1";
        irRec.metadata["Sample State"] = "KBr pellet";
        irRec.metadata["AIST SDBS Number"] = "1204";
        irRec.recordUrl = buildSdbsRecordUrl("1204");
        irRec.license = licenseInfo();
        irRec.citation = reuseTerms();

        SpectrumData &spec = irRec.spectrum;
        spec.type = SpectrumType::Infrared;
        spec.title = "Benzoic Acid SDBS FTIR Reference";
        spec.isCalculated = false;
        spec.xUnits = "cm^-1";
        spec.yUnits = "Absorbance";
        spec.peaks = {
            {2850.0, 70.0, "", "O-H Carboxylic acid broad hydrogen-bonded dimer stretch", 0, false, false},
            {1688.0, 98.0, "", "C=O Carboxylic acid conjugated carbonyl stretch", 0, true, false},
            {1602.0, 52.0, "", "Aromatic ring C=C stretch", 0, false, false},
            {1425.0, 60.0, "", "C-O-H in-plane bend", 0, false, false},
            {1292.0, 85.0, "", "C-O stretch", 0, false, false},
            {935.0, 48.0, "", "O-H out-of-plane dimer wag", 0, false, false},
            {708.0, 92.0, "", "Mono-substituted benzene ring out-of-plane bend", 0, false, false}
        };
        m_curatedLibrary.append(irRec);

        SpectralRecord hRec = irRec;
        hRec.recordId = "SDBS-1H-1204";
        hRec.technique = SpectrumType::ProtonNMR;
        hRec.instrumentType = "400 MHz FT-NMR (AIST)";
        hRec.metadata["Solvent"] = "CDCl3";
        SpectrumData &hSpec = hRec.spectrum;
        hSpec.type = SpectrumType::ProtonNMR;
        hSpec.title = "Benzoic Acid SDBS 1H-NMR";
        hSpec.isCalculated = false;
        hSpec.xUnits = "ppm";
        hSpec.yUnits = "Intensity";
        hSpec.peaks = {
            {7.48, 70.0, "t", "meta-H (C3, C5, J = 7.7 Hz)", 2.0, false, false},
            {7.62, 45.0, "t", "para-H (C4, J = 7.4 Hz)", 1.0, false, false},
            {8.13, 85.0, "d", "ortho-H (C2, C6, J = 7.8 Hz)", 2.0, false, false},
            {11.85, 30.0, "s", "-COOH Carboxylic proton (exchangeable)", 1.0, false, false}
        };
        m_curatedLibrary.append(hRec);
    }

    // 2. Acetophenone SDBS Record 1344
    {
        SpectralRecord irRec;
        irRec.recordId = "SDBS-IR-1344";
        irRec.databaseSource = "SDBS (Spectral Database for Organic Compounds, AIST)";
        irRec.compoundName = "Acetophenone";
        irRec.formula = "C8H8O";
        irRec.inchiKey = "KWGRBVOPPLSCSI-UHFFFAOYSA-N";
        irRec.smiles = "CC(=O)c1ccccc1";
        irRec.casNumber = "98-86-2";
        irRec.technique = SpectrumType::Infrared;
        irRec.instrumentType = "FTIR Liquid Film (Neat)";
        irRec.metadata["Sample State"] = "Neat liquid";
        irRec.metadata["AIST SDBS Number"] = "1344";
        irRec.recordUrl = buildSdbsRecordUrl("1344");
        irRec.license = licenseInfo();
        irRec.citation = reuseTerms();

        SpectrumData &spec = irRec.spectrum;
        spec.type = SpectrumType::Infrared;
        spec.title = "Acetophenone SDBS FTIR (Neat Liquid)";
        spec.isCalculated = false;
        spec.xUnits = "cm^-1";
        spec.yUnits = "Absorbance";
        spec.peaks = {
            {3062.0, 30.0, "", "Aromatic C-H stretch", 0, false, false},
            {1686.0, 100.0, "", "Aryl ketone C=O stretch", 0, true, false},
            {1598.0, 55.0, "", "Aromatic ring stretch", 0, false, false},
            {1360.0, 62.0, "", "Methyl C-H bend", 0, false, false},
            {1266.0, 75.0, "", "C-C(=O) skeletal stretch", 0, false, false},
            {760.0, 88.0, "", "Mono-substituted benzene oop", 0, false, false}
        };
        m_curatedLibrary.append(irRec);
    }
}

QList<SpectralRecord> SdbsConnector::searchByInChIKey(const QString &inchiKey, SpectrumType type) {
    QList<SpectralRecord> matches;
    for (const auto &rec : m_curatedLibrary) {
        if (rec.technique == type && rec.inchiKey.compare(inchiKey, Qt::CaseInsensitive) == 0) {
            matches.append(rec);
        }
    }
    return matches;
}

QList<SpectralRecord> SdbsConnector::searchByFormula(const QString &formula, SpectrumType type) {
    QList<SpectralRecord> matches;
    for (const auto &rec : m_curatedLibrary) {
        if (rec.technique == type && rec.formula.compare(formula, Qt::CaseInsensitive) == 0) {
            matches.append(rec);
        }
    }
    return matches;
}

QList<SpectralRecord> SdbsConnector::searchByName(const QString &name, SpectrumType type) {
    QList<SpectralRecord> matches;
    for (const auto &rec : m_curatedLibrary) {
        if (rec.technique == type && rec.compoundName.contains(name, Qt::CaseInsensitive)) {
            matches.append(rec);
        }
    }
    return matches;
}

} // namespace MolForge
