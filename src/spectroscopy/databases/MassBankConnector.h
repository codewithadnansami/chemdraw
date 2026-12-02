#pragma once

#include "spectroscopy/databases/SpectralDatabaseConnector.h"

namespace MolForge {

class MassBankConnector : public SpectralDatabaseConnector {
public:
    MassBankConnector();
    ~MassBankConnector() override = default;

    QString name() const override { return "MassBank High-Resolution Mass Spectral Database"; }
    QString id() const override { return "massbank"; }
    QList<SpectrumType> supportedTechniques() const override {
        return { SpectrumType::MassSpec };
    }
    QString licenseInfo() const override {
        return "Creative Commons Attribution 4.0 International (CC BY 4.0)";
    }
    QString reuseTerms() const override {
        return "MassBank records are freely accessible under CC BY 4.0. Please cite MassBank (Horai et al., J. Mass Spectrom. 2010) and specific Record Accession IDs.";
    }

    QList<SpectralRecord> searchByInChIKey(const QString &inchiKey, SpectrumType type) override;
    QList<SpectralRecord> searchByFormula(const QString &formula, SpectrumType type) override;
    QList<SpectralRecord> searchByName(const QString &name, SpectrumType type) override;

    static QString buildMassBankRecordUrl(const QString &accession);

private:
    QList<SpectralRecord> m_curatedLibrary;
    void initializeCuratedLibrary();
};

} // namespace MolForge
