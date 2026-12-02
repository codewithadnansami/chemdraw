#include "spectroscopy/databases/GnpsConnector.h"

namespace MolForge {

GnpsConnector::GnpsConnector() {
    initializeCuratedLibrary();
}

QString GnpsConnector::buildGnpsSpectrumUrl(const QString &spectrumId) {
    return QString("https://gnps.ucsd.edu/ProteoSAFe/gnpslibraryspectrum.jsp?SpectrumID=%1").arg(spectrumId);
}

void GnpsConnector::initializeCuratedLibrary() {
    // 1. Quercetin (Flavonoid natural product)
    {
        SpectralRecord qRec;
        qRec.recordId = "CCMSLIB00000001542";
        qRec.databaseSource = "GNPS (Global Natural Products Social Molecular Networking)";
        qRec.compoundName = "Quercetin";
        qRec.formula = "C15H10O7";
        qRec.inchiKey = "REFJWTPEDVJJIY-UHFFFAOYSA-N";
        qRec.smiles = "O=C1C(O)=C(C2=CC(O)=C(O)C=C2)OC3=CC(O)=CC(O)=C13";
        qRec.technique = SpectrumType::MassSpec;
        qRec.instrumentType = "Orbitrap Elite (FTMS)";
        qRec.metadata["Precursor m/z"] = "303.0499";
        qRec.metadata["Precursor Type"] = "[M+H]+";
        qRec.metadata["Ionization"] = "ESI (Positive)";
        qRec.metadata["Collision Energy"] = "35 eV";
        qRec.metadata["Library Dataset"] = "GNPS-NATURALPRODUCTS-01";
        qRec.recordUrl = buildGnpsSpectrumUrl("CCMSLIB00000001542");
        qRec.license = licenseInfo();
        qRec.citation = reuseTerms();

        SpectrumData &spec = qRec.spectrum;
        spec.type = SpectrumType::MassSpec;
        spec.title = "Quercetin GNPS Reference MS/MS";
        spec.formula = "C15H10O7";
        spec.isCalculated = false;
        spec.xUnits = "m/z";
        spec.yUnits = "Relative Abundance (%)";
        spec.peaks = {
            {137.0233, 24.0, "", "Retro-Diels-Alder fragment 1,3A+", 0, false, false},
            {153.0182, 48.0, "", "Retro-Diels-Alder fragment 1,3B+", 0, false, false},
            {229.0495, 32.0, "", "[M+H - CO - H2O - CO]+", 0, false, false},
            {257.0445, 18.0, "", "[M+H - H2O - CO]+", 0, false, false},
            {285.0394, 25.0, "", "[M+H - H2O]+", 0, false, false},
            {303.0499, 100.0, "", "Protonated Precursor [M+H]+ (Base Peak)", 0, true, true}
        };
        m_curatedLibrary.append(qRec);
    }

    // 2. Resveratrol (Polyphenol natural product)
    {
        SpectralRecord rRec;
        rRec.recordId = "CCMSLIB00000002891";
        rRec.databaseSource = "GNPS (Global Natural Products Social Molecular Networking)";
        rRec.compoundName = "Resveratrol";
        rRec.formula = "C14H12O3";
        rRec.inchiKey = "LUKBXSAWLDOISZ-OWOJBTEDSA-N";
        rRec.smiles = "OC1=CC=C(/C=C/C2=CC(O)=CC(O)=C2)C=C1";
        rRec.technique = SpectrumType::MassSpec;
        rRec.instrumentType = "Q-Exactive Plus Orbitrap";
        rRec.metadata["Precursor m/z"] = "229.0859";
        rRec.metadata["Precursor Type"] = "[M+H]+";
        rRec.metadata["Ionization"] = "ESI (Positive)";
        rRec.metadata["Collision Energy"] = "25 eV";
        rRec.recordUrl = buildGnpsSpectrumUrl("CCMSLIB00000002891");
        rRec.license = licenseInfo();
        rRec.citation = reuseTerms();

        SpectrumData &spec = rRec.spectrum;
        spec.type = SpectrumType::MassSpec;
        spec.title = "Resveratrol GNPS Reference MS/MS";
        spec.formula = "C14H12O3";
        spec.isCalculated = false;
        spec.xUnits = "m/z";
        spec.yUnits = "Relative Abundance (%)";
        spec.peaks = {
            {107.0491, 15.0, "", "Hydroxytropylium fragment", 0, false, false},
            {135.0441, 42.0, "", "Resorcinol fragment", 0, false, false},
            {183.0804, 30.0, "", "[M+H - H2O - CO]+", 0, false, false},
            {211.0754, 22.0, "", "[M+H - H2O]+", 0, false, false},
            {229.0859, 100.0, "", "[M+H]+ Precursor (Base Peak)", 0, true, true}
        };
        m_curatedLibrary.append(rRec);
    }
}

QList<SpectralRecord> GnpsConnector::searchByInChIKey(const QString &inchiKey, SpectrumType type) {
    QList<SpectralRecord> matches;
    if (type != SpectrumType::MassSpec) return matches;
    for (const auto &rec : m_curatedLibrary) {
        if (rec.inchiKey.compare(inchiKey, Qt::CaseInsensitive) == 0) {
            matches.append(rec);
        }
    }
    return matches;
}

QList<SpectralRecord> GnpsConnector::searchByFormula(const QString &formula, SpectrumType type) {
    QList<SpectralRecord> matches;
    if (type != SpectrumType::MassSpec) return matches;
    for (const auto &rec : m_curatedLibrary) {
        if (rec.formula.compare(formula, Qt::CaseInsensitive) == 0) {
            matches.append(rec);
        }
    }
    return matches;
}

QList<SpectralRecord> GnpsConnector::searchByName(const QString &name, SpectrumType type) {
    QList<SpectralRecord> matches;
    if (type != SpectrumType::MassSpec) return matches;
    for (const auto &rec : m_curatedLibrary) {
        if (rec.compoundName.contains(name, Qt::CaseInsensitive)) {
            matches.append(rec);
        }
    }
    return matches;
}

} // namespace MolForge
