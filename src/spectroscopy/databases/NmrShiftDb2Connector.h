#pragma once

#include "spectroscopy/databases/SpectralDatabaseConnector.h"

namespace MolForge {

class NmrShiftDb2Connector : public SpectralDatabaseConnector {
public:
    NmrShiftDb2Connector();
    ~NmrShiftDb2Connector() override = default;

    QString name() const override { return "nmrshiftdb2 Open NMR Database"; }
    QString id() const override { return "nmrshiftdb2"; }
    QList<SpectrumType> supportedTechniques() const override {
        return { SpectrumType::ProtonNMR, SpectrumType::Carbon13NMR };
    }
    QString licenseInfo() const override {
        return "Creative Commons Attribution-ShareAlike 3.0 (CC BY-SA 3.0)";
    }
    QString reuseTerms() const override {
        return "nmrshiftdb2 software and data are open access under CC BY-SA 3.0. Cite Kuhn et al., BMC Bioinformatics 2008.";
    }

    QList<SpectralRecord> searchByInChIKey(const QString &inchiKey, SpectrumType type) override;
    QList<SpectralRecord> searchByFormula(const QString &formula, SpectrumType type) override;
    QList<SpectralRecord> searchByName(const QString &name, SpectrumType type) override;

    static QString buildNmrRecordUrl(const QString &moleculeId);

private:
    QList<SpectralRecord> m_curatedLibrary;
    void initializeCuratedLibrary();
};

} // namespace MolForge
