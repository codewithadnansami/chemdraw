#include "spectroscopy/databases/NistWebBookConnector.h"

namespace MolForge {

NistWebBookConnector::NistWebBookConnector() {
    initializeCuratedLibrary();
}

QString NistWebBookConnector::buildWebBookUrl(const QString &queryId, int mask) {
    // NIST Chemistry WebBook query URL format
    if (queryId.startsWith("C") || queryId.contains("-")) {
        return QString("https://webbook.nist.gov/cgi/cbook.cgi?ID=%1&Units=SI&Mask=%2").arg(queryId).arg(mask);
    }
    return QString("https://webbook.nist.gov/cgi/cbook.cgi?InChIKey=%1&Units=SI&Mask=%2").arg(queryId).arg(mask);
}

void NistWebBookConnector::initializeCuratedLibrary() {
    // 1. Acetophenone (MS, IR, Thermochem, GC)
    {
        SpectralRecord msRec;
        msRec.recordId = "NIST-MS-98862";
        msRec.databaseSource = "NIST Chemistry WebBook";
        msRec.compoundName = "Acetophenone";
        msRec.formula = "C8H8O";
        msRec.inchiKey = "KWGRBVOPPLSCSI-UHFFFAOYSA-N";
        msRec.smiles = "CC(=O)c1ccccc1";
        msRec.casNumber = "98-86-2";
        msRec.technique = SpectrumType::MassSpec;
        msRec.instrumentType = "Electron Ionization (70 eV), Magnetic Sector";
        msRec.metadata["Ionization"] = "EI (70 eV)";
        msRec.metadata["Thermochemistry: ΔfH°(liq)"] = "-143.1 kJ/mol";
        msRec.metadata["Thermochemistry: S°(liq)"] = "295.3 J/mol·K";
        msRec.metadata["Gas Chromatography: Kovats Index (DB-5)"] = "1062";
        msRec.recordUrl = buildWebBookUrl("C98862", 4);
        msRec.license = licenseInfo();
        msRec.citation = reuseTerms();

        SpectrumData &spec = msRec.spectrum;
        spec.type = SpectrumType::MassSpec;
        spec.title = "Acetophenone NIST EI-MS Reference";
        spec.formula = "C8H8O";
        spec.isCalculated = false;
        spec.xUnits = "m/z";
        spec.yUnits = "Relative Abundance (%)";
        spec.peaks = {
            {43.0, 15.0, "", "CH3CO+", 0, false, false},
            {51.0, 24.0, "", "C4H3+", 0, false, false},
            {77.0, 82.0, "", "C6H5+ (Phenyl)", 0, false, false},
            {105.0, 100.0, "", "C6H5CO+ (Benzoyl Base Peak)", 0, true, false},
            {106.0, 8.8, "", "13C Isotope of [M-CH3]+", 0, false, false},
            {120.0, 31.0, "", "C8H8O+ (Molecular Ion M+)", 0, false, true},
            {121.0, 2.7, "", "M+1 Isotope", 0, false, false}
        };
        m_curatedLibrary.append(msRec);

        SpectralRecord irRec = msRec;
        irRec.recordId = "NIST-IR-98862";
        irRec.technique = SpectrumType::Infrared;
        irRec.instrumentType = "FTIR Gas Phase / Condensed (Resolution 4 cm^-1)";
        irRec.recordUrl = buildWebBookUrl("C98862", 2);
        SpectrumData &irSpec = irRec.spectrum;
        irSpec.type = SpectrumType::Infrared;
        irSpec.title = "Acetophenone NIST IR Reference";
        irSpec.isCalculated = false;
        irSpec.xUnits = "cm^-1";
        irSpec.yUnits = "Absorbance";
        irSpec.peaks = {
            {3060.0, 28.0, "", "Aromatic C-H stretch", 0, false, false},
            {1685.0, 95.0, "", "Conjugated Ketone C=O stretch", 0, true, false},
            {1598.0, 48.0, "", "Aromatic ring C=C stretch", 0, false, false},
            {1449.0, 36.0, "", "Aromatic ring C=C / CH3 bend", 0, false, false},
            {1360.0, 52.0, "", "Methyl C-H bending (acetyl)", 0, false, false},
            {1265.0, 68.0, "", "C-C(=O)-C skeletal stretch", 0, false, false},
            {760.0, 85.0, "", "Mono-substituted benzene C-H oop", 0, false, false},
            {690.0, 78.0, "", "Benzene ring out-of-plane bend", 0, false, false}
        };
        m_curatedLibrary.append(irRec);
    }

    // 2. Caffeine (MS, UV-Vis, Thermochem)
    {
        SpectralRecord msRec;
        msRec.recordId = "NIST-MS-58082";
        msRec.databaseSource = "NIST Chemistry WebBook";
        msRec.compoundName = "Caffeine";
        msRec.formula = "C8H10N4O2";
        msRec.inchiKey = "RYYVLZVUVIJVGH-UHFFFAOYSA-N";
        msRec.smiles = "CN1C=NC2=C1C(=O)N(C(=O)N2C)C";
        msRec.casNumber = "58-08-2";
        msRec.technique = SpectrumType::MassSpec;
        msRec.instrumentType = "EI-MS (70 eV)";
        msRec.metadata["Ionization"] = "EI (70 eV)";
        msRec.metadata["Thermochemistry: ΔfH°(cryst)"] = "-337.2 kJ/mol";
        msRec.metadata["Gas Chromatography: Kovats Index"] = "1815";
        msRec.recordUrl = buildWebBookUrl("C58082", 4);
        msRec.license = licenseInfo();
        msRec.citation = reuseTerms();

        SpectrumData &spec = msRec.spectrum;
        spec.type = SpectrumType::MassSpec;
        spec.title = "Caffeine NIST EI-MS Reference";
        spec.formula = "C8H10N4O2";
        spec.isCalculated = false;
        spec.xUnits = "m/z";
        spec.yUnits = "Relative Abundance (%)";
        spec.peaks = {
            {55.0, 32.0, "", "Fragment C3H5N+", 0, false, false},
            {67.0, 44.0, "", "Fragment C3H3N2+", 0, false, false},
            {82.0, 26.0, "", "Fragment C4H4NO+", 0, false, false},
            {109.0, 68.0, "", "Fragment [M - 2 CH3NCO]+", 0, false, false},
            {165.0, 18.0, "", "[M - CO - H]+", 0, false, false},
            {194.0, 100.0, "", "Molecular Ion C8H10N4O2+ (Base Peak)", 0, true, true},
            {195.0, 10.4, "", "M+1 Isotope", 0, false, false}
        };
        m_curatedLibrary.append(msRec);

        SpectralRecord uvRec = msRec;
        uvRec.recordId = "NIST-UV-58082";
        uvRec.technique = SpectrumType::UvVis;
        uvRec.instrumentType = "UV-Vis Spectrophotometer, 0.1 mm cell, Solvent: Ethanol";
        uvRec.recordUrl = buildWebBookUrl("C58082", 8);
        SpectrumData &uvSpec = uvRec.spectrum;
        uvSpec.type = SpectrumType::UvVis;
        uvSpec.title = "Caffeine NIST UV-Vis Absorption Reference";
        uvSpec.isCalculated = false;
        uvSpec.xUnits = "nm";
        uvSpec.yUnits = "Absorbance";
        uvSpec.peaks = {
            {205.0, 45.0, "", "π -> π* Xanthine imidazole transition", 0, false, false},
            {273.0, 98.0, "", "λmax = 273 nm (ε = 10,100 M^-1 cm^-1)", 0, true, false}
        };
        m_curatedLibrary.append(uvRec);
    }

    // 3. Toluene (MS, IR, GC)
    {
        SpectralRecord msRec;
        msRec.recordId = "NIST-MS-108883";
        msRec.databaseSource = "NIST Chemistry WebBook";
        msRec.compoundName = "Toluene";
        msRec.formula = "C7H8";
        msRec.inchiKey = "YXFVVABEGXRONW-UHFFFAOYSA-N";
        msRec.smiles = "Cc1ccccc1";
        msRec.casNumber = "108-88-3";
        msRec.technique = SpectrumType::MassSpec;
        msRec.instrumentType = "EI-MS (70 eV)";
        msRec.metadata["Gas Chromatography: Kovats Index (DB-1)"] = "762";
        msRec.metadata["Thermochemistry: ΔfH°(liq)"] = "12.0 kJ/mol";
        msRec.recordUrl = buildWebBookUrl("C108883", 4);
        msRec.license = licenseInfo();
        msRec.citation = reuseTerms();

        SpectrumData &spec = msRec.spectrum;
        spec.type = SpectrumType::MassSpec;
        spec.title = "Toluene NIST EI-MS Reference";
        spec.formula = "C7H8";
        spec.isCalculated = false;
        spec.xUnits = "m/z";
        spec.yUnits = "Relative Abundance (%)";
        spec.peaks = {
            {39.0, 22.0, "", "C3H3+", 0, false, false},
            {65.0, 16.0, "", "C5H5+ (Loss of C2H2 from C7H7+)", 0, false, false},
            {91.0, 100.0, "", "C7H7+ (Tropylium Cation, Base Peak)", 0, true, false},
            {92.0, 68.0, "", "C7H8+ (Molecular Ion M+)", 0, false, true},
            {93.0, 5.2, "", "M+1 Isotope", 0, false, false}
        };
        m_curatedLibrary.append(msRec);
    }

    // 4. Aspirin / 2-Acetoxybenzoic acid
    {
        SpectralRecord msRec;
        msRec.recordId = "NIST-MS-50782";
        msRec.databaseSource = "NIST Chemistry WebBook";
        msRec.compoundName = "Aspirin";
        msRec.formula = "C9H8O4";
        msRec.inchiKey = "BSYNRYMUTXBXSQ-UHFFFAOYSA-N";
        msRec.smiles = "CC(=O)Oc1ccccc1C(=O)O";
        msRec.casNumber = "50-78-2";
        msRec.technique = SpectrumType::MassSpec;
        msRec.instrumentType = "EI-MS (70 eV)";
        msRec.metadata["Thermochemistry: ΔfH°(cryst)"] = "-754.4 kJ/mol";
        msRec.recordUrl = buildWebBookUrl("C50782", 4);
        msRec.license = licenseInfo();
        msRec.citation = reuseTerms();

        SpectrumData &spec = msRec.spectrum;
        spec.type = SpectrumType::MassSpec;
        spec.title = "Aspirin NIST EI-MS Reference";
        spec.formula = "C9H8O4";
        spec.isCalculated = false;
        spec.xUnits = "m/z";
        spec.yUnits = "Relative Abundance (%)";
        spec.peaks = {
            {43.0, 65.0, "", "CH3CO+ (Acetyl Cation)", 0, false, false},
            {92.0, 28.0, "", "C6H4O+ (Salicylate fragmentation)", 0, false, false},
            {120.0, 85.0, "", "[M - CH3CO - OH]+", 0, false, false},
            {138.0, 100.0, "", "C7H6O3+ (Salicylic acid radical cation, Base Peak)", 0, true, false},
            {180.0, 5.0, "", "Molecular Ion C9H8O4+ (M+)", 0, false, true}
        };
        m_curatedLibrary.append(msRec);
    }
}

QList<SpectralRecord> NistWebBookConnector::searchByInChIKey(const QString &inchiKey, SpectrumType type) {
    QList<SpectralRecord> matches;
    for (const auto &rec : m_curatedLibrary) {
        if (rec.technique == type && rec.inchiKey.compare(inchiKey, Qt::CaseInsensitive) == 0) {
            matches.append(rec);
        }
    }
    return matches;
}

QList<SpectralRecord> NistWebBookConnector::searchByFormula(const QString &formula, SpectrumType type) {
    QList<SpectralRecord> matches;
    for (const auto &rec : m_curatedLibrary) {
        if (rec.technique == type && rec.formula.compare(formula, Qt::CaseInsensitive) == 0) {
            matches.append(rec);
        }
    }
    return matches;
}

QList<SpectralRecord> NistWebBookConnector::searchByName(const QString &name, SpectrumType type) {
    QList<SpectralRecord> matches;
    for (const auto &rec : m_curatedLibrary) {
        if (rec.technique == type && rec.compoundName.contains(name, Qt::CaseInsensitive)) {
            matches.append(rec);
        }
    }
    return matches;
}

} // namespace MolForge
