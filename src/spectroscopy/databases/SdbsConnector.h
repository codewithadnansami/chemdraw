#pragma once

#include "spectroscopy/databases/SpectralDatabaseConnector.h"

namespace MolForge {

class SdbsConnector : public SpectralDatabaseConnector {
public:
    SdbsConnector();
    ~SdbsConnector() override = default;

    QString name() const override { return "SDBS (Spectral Database for Organic Compounds, AIST)"; }
    QString id() const override { return "sdbs"; }
    QList<SpectrumType> supportedTechniques() const override {
        return { SpectrumType::Infrared, SpectrumType::ProtonNMR, SpectrumType::Carbon13NMR, SpectrumType::MassSpec };
    }
    QString licenseInfo() const override {
        return "National Institute of Advanced Industrial Science and Technology (AIST), Japan - Free Web Access Policy";
    }
    QString reuseTerms() const override {
        return "Free for educational and non-commercial academic research. Redistribution or bulk mirroring of raw SDBS datasets is prohibited by AIST terms. Direct links and individual record citations are provided.";
    }

    QList<SpectralRecord> searchByInChIKey(const QString &inchiKey, SpectrumType type) override;
    QList<SpectralRecord> searchByFormula(const QString &formula, SpectrumType type) override;
    QList<SpectralRecord> searchByName(const QString &name, SpectrumType type) override;

    static QString buildSdbsRecordUrl(const QString &sdbsNumber);

private:
    QList<SpectralRecord> m_curatedLibrary;
    void initializeCuratedLibrary();
};

} // namespace MolForge
