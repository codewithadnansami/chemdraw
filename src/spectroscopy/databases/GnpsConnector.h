#pragma once

#include "spectroscopy/databases/SpectralDatabaseConnector.h"

namespace MolForge {

class GnpsConnector : public SpectralDatabaseConnector {
public:
    GnpsConnector();
    ~GnpsConnector() override = default;

    QString name() const override { return "GNPS (Global Natural Products Social Molecular Networking)"; }
    QString id() const override { return "gnps"; }
    QList<SpectrumType> supportedTechniques() const override {
        return { SpectrumType::MassSpec };
    }
    QString licenseInfo() const override {
        return "CC0 1.0 Universal Public Domain Dedication (GNPS Reference Libraries)";
    }
    QString reuseTerms() const override {
        return "Freely available under CC0. Cite: Wang et al., 'Sharing and analyzing mass spectrometry data in GNPS', Nature Biotechnology 34, 828–837 (2016).";
    }

    QList<SpectralRecord> searchByInChIKey(const QString &inchiKey, SpectrumType type) override;
    QList<SpectralRecord> searchByFormula(const QString &formula, SpectrumType type) override;
    QList<SpectralRecord> searchByName(const QString &name, SpectrumType type) override;

    static QString buildGnpsSpectrumUrl(const QString &spectrumId);

private:
    QList<SpectralRecord> m_curatedLibrary;
    void initializeCuratedLibrary();
};

} // namespace MolForge
