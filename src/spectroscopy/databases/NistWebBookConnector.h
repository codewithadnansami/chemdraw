#pragma once

#include "spectroscopy/databases/SpectralDatabaseConnector.h"

namespace MolForge {

class NistWebBookConnector : public SpectralDatabaseConnector {
public:
    NistWebBookConnector();
    ~NistWebBookConnector() override = default;

    QString name() const override { return "NIST Chemistry WebBook"; }
    QString id() const override { return "nist"; }
    QList<SpectrumType> supportedTechniques() const override {
        return { SpectrumType::MassSpec, SpectrumType::Infrared, SpectrumType::UvVis };
    }
    QString licenseInfo() const override {
        return "Public Domain / U.S. Government Work (17 U.S.C. § 105); NIST Standard Reference Database 69";
    }
    QString reuseTerms() const override {
        return "Free open public access; standard citation: 'NIST Chemistry WebBook, NIST Standard Reference Database Number 69, P.J. Linstrom and W.G. Mallard, Eds.'";
    }

    QList<SpectralRecord> searchByInChIKey(const QString &inchiKey, SpectrumType type) override;
    QList<SpectralRecord> searchByFormula(const QString &formula, SpectrumType type) override;
    QList<SpectralRecord> searchByName(const QString &name, SpectrumType type) override;

    // Direct NIST URL construction
    static QString buildWebBookUrl(const QString &queryId, int mask = 7);

private:
    QList<SpectralRecord> m_curatedLibrary;
    void initializeCuratedLibrary();
};

} // namespace MolForge
