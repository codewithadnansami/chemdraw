#pragma once

#include <QString>
#include <QList>
#include <QMap>
#include "spectroscopy/SpectrumData.h"
#include "model/Molecule.h"

namespace MolForge {

struct SpectralRecord {
    QString recordId;
    QString databaseSource;
    QString compoundName;
    QString formula;
    QString inchiKey;
    QString smiles;
    QString casNumber;
    SpectrumType technique{SpectrumType::MassSpec};
    QString instrumentType;
    QMap<QString, QString> metadata;
    SpectrumData spectrum;
    double matchScore{0.0};       // 0.0 - 100.0%
    QString recordUrl;
    QString license;
    QString citation;
};

class SpectralDatabaseConnector {
public:
    virtual ~SpectralDatabaseConnector() = default;

    virtual QString name() const = 0;
    virtual QString id() const = 0;
    virtual QList<SpectrumType> supportedTechniques() const = 0;
    virtual QString licenseInfo() const = 0;
    virtual QString reuseTerms() const = 0;
    virtual bool isPublicAccess() const { return true; }

    virtual QList<SpectralRecord> searchByInChIKey(const QString &inchiKey, SpectrumType type) = 0;
    virtual QList<SpectralRecord> searchByFormula(const QString &formula, SpectrumType type) = 0;
    virtual QList<SpectralRecord> searchByName(const QString &name, SpectrumType type) = 0;
    virtual QList<SpectralRecord> searchByStructure(const Molecule &mol, SpectrumType type);
    virtual QList<SpectralRecord> searchSimilar(const SpectrumData &querySpec, double minScore = 50.0);
};

} // namespace MolForge
