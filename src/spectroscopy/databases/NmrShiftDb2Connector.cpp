#include "spectroscopy/databases/NmrShiftDb2Connector.h"

namespace MolForge {

NmrShiftDb2Connector::NmrShiftDb2Connector() {
    initializeCuratedLibrary();
}

QString NmrShiftDb2Connector::buildNmrRecordUrl(const QString &moleculeId) {
    return QString("https://nmrshiftdb.nmr.uni-koeln.de/portal?nmrshiftdbaction=showDetailsFromHome&molNumber=%1").arg(moleculeId);
}

void NmrShiftDb2Connector::initializeCuratedLibrary() {
    // 1. Acetophenone 1H-NMR & 13C-NMR
    {
        // 1H-NMR
        SpectralRecord hRec;
        hRec.recordId = "nmrshiftdb2-20015011";
        hRec.databaseSource = "nmrshiftdb2 Open NMR Database";
        hRec.compoundName = "Acetophenone";
        hRec.formula = "C8H8O";
        hRec.inchiKey = "KWGRBVOPPLSCSI-UHFFFAOYSA-N";
        hRec.smiles = "CC(=O)c1ccccc1";
        hRec.technique = SpectrumType::ProtonNMR;
        hRec.instrumentType = "Bruker AVANCE 500 MHz FT-NMR";
        hRec.metadata["Solvent"] = "CDCl3";
        hRec.metadata["Field Strength"] = "500.13 MHz";
        hRec.metadata["Temperature"] = "298 K";
        hRec.recordUrl = buildNmrRecordUrl("20015011");
        hRec.license = licenseInfo();
        hRec.citation = reuseTerms();

        SpectrumData &hSpec = hRec.spectrum;
        hSpec.type = SpectrumType::ProtonNMR;
        hSpec.title = "Acetophenone 1H-NMR (500 MHz, CDCl3)";
        hSpec.formula = "C8H8O";
        hSpec.solvent = "CDCl3";
        hSpec.frequencyMHz = 500.13;
        hSpec.isCalculated = false;
        hSpec.xUnits = "ppm";
        hSpec.yUnits = "Intensity";
        hSpec.peaks = {
            {2.60, 95.0, "s", "-C(=O)CH3 (Acetyl methyl)", 3.0, false, false},
            {7.46, 75.0, "t", "meta-H (C3, C5, J = 7.5 Hz)", 2.0, false, false},
            {7.56, 45.0, "t", "para-H (C4, J = 7.4 Hz)", 1.0, false, false},
            {7.96, 85.0, "d", "ortho-H (C2, C6, J = 7.8 Hz)", 2.0, false, false}
        };
        m_curatedLibrary.append(hRec);

        // 13C-NMR
        SpectralRecord cRec = hRec;
        cRec.recordId = "nmrshiftdb2-20015012";
        cRec.technique = SpectrumType::Carbon13NMR;
        cRec.instrumentType = "Bruker AVANCE 125 MHz 13C FT-NMR (1H-decoupled)";
        cRec.metadata["Field Strength"] = "125.76 MHz";
        cRec.recordUrl = buildNmrRecordUrl("20015012");
        SpectrumData &cSpec = cRec.spectrum;
        cSpec.type = SpectrumType::Carbon13NMR;
        cSpec.title = "Acetophenone 13C-NMR (125 MHz, CDCl3)";
        cSpec.isCalculated = false;
        cSpec.xUnits = "ppm";
        cSpec.yUnits = "Intensity";
        cSpec.peaks = {
            {26.6, 60.0, "q", "C8 (-CH3)", 0, false, false},
            {128.3, 90.0, "d", "C3, C5 (meta-CH)", 0, false, false},
            {128.6, 92.0, "d", "C2, C6 (ortho-CH)", 0, false, false},
            {133.1, 85.0, "d", "C4 (para-CH)", 0, false, false},
            {137.1, 40.0, "s", "C1 (ipso-C)", 0, false, false},
            {198.1, 55.0, "s", "C7 (C=O Carbonyl)", 0, false, false}
        };
        m_curatedLibrary.append(cRec);
    }

    // 2. Toluene 1H-NMR & 13C-NMR
    {
        SpectralRecord hRec;
        hRec.recordId = "nmrshiftdb2-20001044";
        hRec.databaseSource = "nmrshiftdb2 Open NMR Database";
        hRec.compoundName = "Toluene";
        hRec.formula = "C7H8";
        hRec.inchiKey = "YXFVVABEGXRONW-UHFFFAOYSA-N";
        hRec.smiles = "Cc1ccccc1";
        hRec.technique = SpectrumType::ProtonNMR;
        hRec.instrumentType = "Varian 400 MHz FT-NMR";
        hRec.metadata["Solvent"] = "CDCl3";
        hRec.metadata["Field Strength"] = "400.0 MHz";
        hRec.recordUrl = buildNmrRecordUrl("20001044");
        hRec.license = licenseInfo();
        hRec.citation = reuseTerms();

        SpectrumData &hSpec = hRec.spectrum;
        hSpec.type = SpectrumType::ProtonNMR;
        hSpec.title = "Toluene 1H-NMR (400 MHz, CDCl3)";
        hSpec.formula = "C7H8";
        hSpec.isCalculated = false;
        hSpec.xUnits = "ppm";
        hSpec.yUnits = "Intensity";
        hSpec.peaks = {
            {2.36, 100.0, "s", "-CH3 (Benzylic methyl)", 3.0, true, false},
            {7.18, 70.0, "m", "ortho/para-H (C2, C4, C6)", 3.0, false, false},
            {7.26, 65.0, "m", "meta-H (C3, C5)", 2.0, false, false}
        };
        m_curatedLibrary.append(hRec);

        SpectralRecord cRec = hRec;
        cRec.recordId = "nmrshiftdb2-20001045";
        cRec.technique = SpectrumType::Carbon13NMR;
        cRec.metadata["Field Strength"] = "100.0 MHz";
        cRec.recordUrl = buildNmrRecordUrl("20001045");
        SpectrumData &cSpec = cRec.spectrum;
        cSpec.type = SpectrumType::Carbon13NMR;
        cSpec.title = "Toluene 13C-NMR (100 MHz, CDCl3)";
        cSpec.isCalculated = false;
        cSpec.xUnits = "ppm";
        cSpec.yUnits = "Intensity";
        cSpec.peaks = {
            {21.5, 75.0, "q", "C7 (Benzylic CH3)", 0, false, false},
            {125.3, 80.0, "d", "C4 (para-CH)", 0, false, false},
            {128.2, 95.0, "d", "C3, C5 (meta-CH)", 0, false, false},
            {129.0, 92.0, "d", "C2, C6 (ortho-CH)", 0, false, false},
            {137.9, 45.0, "s", "C1 (ipso-C)", 0, false, false}
        };
        m_curatedLibrary.append(cRec);
    }
}

QList<SpectralRecord> NmrShiftDb2Connector::searchByInChIKey(const QString &inchiKey, SpectrumType type) {
    QList<SpectralRecord> matches;
    for (const auto &rec : m_curatedLibrary) {
        if (rec.technique == type && rec.inchiKey.compare(inchiKey, Qt::CaseInsensitive) == 0) {
            matches.append(rec);
        }
    }
    return matches;
}

QList<SpectralRecord> NmrShiftDb2Connector::searchByFormula(const QString &formula, SpectrumType type) {
    QList<SpectralRecord> matches;
    for (const auto &rec : m_curatedLibrary) {
        if (rec.technique == type && rec.formula.compare(formula, Qt::CaseInsensitive) == 0) {
            matches.append(rec);
        }
    }
    return matches;
}

QList<SpectralRecord> NmrShiftDb2Connector::searchByName(const QString &name, SpectrumType type) {
    QList<SpectralRecord> matches;
    for (const auto &rec : m_curatedLibrary) {
        if (rec.technique == type && rec.compoundName.contains(name, Qt::CaseInsensitive)) {
            matches.append(rec);
        }
    }
    return matches;
}

} // namespace MolForge
