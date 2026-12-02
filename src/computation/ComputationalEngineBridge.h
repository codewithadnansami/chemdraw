#pragma once

#include "ComputationalTypes.h"
#include <QObject>
#include <QProcess>
#include <QStringList>
#include <memory>

namespace MolForge {

class ComputationalEngineBridge : public QObject {
    Q_OBJECT
public:
    explicit ComputationalEngineBridge(QObject *parent = nullptr);
    ~ComputationalEngineBridge() override;

    virtual ComputationEngineType engineType() const = 0;
    virtual QString engineName() const = 0;
    virtual QString engineVersion() const = 0;
    virtual QString licenseInfo() const = 0;
    virtual QString scientificScope() const = 0;
    virtual QList<ComputationTask> supportedTasks() const = 0;
    virtual QString defaultBinaryName() const = 0;

    // CLI Discovery & Custom Paths
    virtual bool isBinaryAvailable() const;
    virtual QString binaryPath() const;
    void setCustomBinaryPath(const QString &path);

    // Deck Generation & Execution
    virtual QString generateInputDeck(const Molecule &mol, const CalculationParameters &params) = 0;
    virtual CalculationResult runSynchronous(const Molecule &mol, const CalculationParameters &params) = 0;
    virtual void executeAsync(const Molecule &mol, const CalculationParameters &params);
    virtual void cancel();

    // Dataset Validation Engine: Benchmarking against experimental reference records
    virtual DatasetValidationResult validatePredictionAgainstKnownDataset(const CalculationResult &calc, const Molecule &mol);

    // Common Mathematical Evaluation Utilities
    static double computePearsonR(const QList<double> &pred, const QList<double> &exp);
    static double computeRmsd(const QList<double> &pred, const QList<double> &exp);
    static double computeMae(const QList<double> &pred, const QList<double> &exp);

    // Molecule Geometry Formatting Utilities
    static QString toXyzBlock(const Molecule &mol);
    static QString toPsi4GeometryBlock(const Molecule &mol, int charge = 0, int multiplicity = 1);
    static QString toNwchemGeometryBlock(const Molecule &mol);

signals:
    void logAppended(const QString &text);
    void progressChanged(int percent, const QString &status);
    void finished(const CalculationResult &result);

protected:
    QString findBinary(const QString &binaryName) const;
    bool runProcessWithTimeout(const QString &program, const QStringList &args,
                               const QString &workingDir, const QString &inputData,
                               QString &stdOut, QString &stdErr, int timeoutMs = 60000);

    QString m_customBinaryPath;
    std::unique_ptr<QProcess> m_activeProcess;
    bool m_cancelled{false};
};

} // namespace MolForge
