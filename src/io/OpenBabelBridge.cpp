#include "io/OpenBabelBridge.h"
#include <QProcess>
#include <QStandardPaths>
#include <QFileInfo>
#include <QDir>
#include <QTemporaryFile>

namespace MolForge {

OpenBabelBridge& OpenBabelBridge::instance() {
    static OpenBabelBridge s_instance;
    return s_instance;
}

OpenBabelBridge::OpenBabelBridge() {
    detectBinary();
}

void OpenBabelBridge::detectBinary() {
    QStringList candidates = {
        "/opt/homebrew/bin/obabel",
        "/usr/local/bin/obabel",
        QStandardPaths::findExecutable("obabel"),
        QStandardPaths::findExecutable("babel")
    };

    for (const auto &cand : candidates) {
        if (!cand.isEmpty() && QFileInfo::exists(cand)) {
            QProcess proc;
            proc.start(cand, {"-V"});
            if (proc.waitForFinished(3000) && proc.exitCode() == 0) {
                m_obabelPath = cand;
                m_available = true;
                m_version = QString::fromUtf8(proc.readAllStandardOutput()).trimmed();
                return;
            }
        }
    }
}

bool OpenBabelBridge::isAvailable() const {
    return m_available;
}

QString OpenBabelBridge::binaryPath() const {
    return m_obabelPath;
}

QString OpenBabelBridge::version() const {
    return m_version;
}

QStringList OpenBabelBridge::supportedInputFormats() const {
    return { "cdx", "cdxml", "pdb", "g09", "g16", "gal", "log", "xyz", "cml", "mol", "sdf", "smi", "inchi" };
}

QStringList OpenBabelBridge::supportedOutputFormats() const {
    return { "cdxml", "pdb", "xyz", "cml", "mol", "sdf", "smi", "inchi", "inchikey" };
}

bool OpenBabelBridge::convertFormat(const QString &inputData, const QString &inFormat,
                                    const QString &outFormat, QString &outputData, QString &error) const {
    if (!m_available) {
        error = "Open Babel CLI (obabel) is not installed or not found on system path.";
        return false;
    }

    QProcess proc;
    QStringList args;
    args << QString("-i%1").arg(inFormat);
    args << QString("-o%1").arg(outFormat);

    proc.start(m_obabelPath, args);
    if (!proc.waitForStarted(3000)) {
        error = "Failed to launch Open Babel process: " + proc.errorString();
        return false;
    }

    proc.write(inputData.toUtf8());
    proc.closeWriteChannel();

    if (!proc.waitForFinished(10000)) {
        proc.kill();
        error = "Open Babel process timed out.";
        return false;
    }

    if (proc.exitCode() != 0) {
        error = QString::fromUtf8(proc.readAllStandardError()).trimmed();
        if (error.isEmpty()) error = "Open Babel process failed with exit code " + QString::number(proc.exitCode());
        return false;
    }

    outputData = QString::fromUtf8(proc.readAllStandardOutput()).trimmed();
    return true;
}

bool OpenBabelBridge::importFile(const QString &filePath, QString &outMolBlockOrSmiles, QString &error) const {
    if (!m_available) {
        error = "Open Babel CLI (obabel) is not installed.";
        return false;
    }
    if (!QFileInfo::exists(filePath)) {
        error = "Input file does not exist: " + filePath;
        return false;
    }

    QProcess proc;
    QStringList args;
    args << filePath;
    args << "-omol"; // Convert to MDL Molfile for 2D/3D structure loading

    proc.start(m_obabelPath, args);
    if (!proc.waitForFinished(10000) || proc.exitCode() != 0) {
        error = QString::fromUtf8(proc.readAllStandardError()).trimmed();
        return false;
    }

    outMolBlockOrSmiles = QString::fromUtf8(proc.readAllStandardOutput());
    return !outMolBlockOrSmiles.isEmpty();
}

bool OpenBabelBridge::exportFile(const QString &molBlockOrSmiles, const QString &filePath,
                                 const QString &format, QString &error) const {
    if (!m_available) {
        error = "Open Babel CLI (obabel) is not installed.";
        return false;
    }

    QTemporaryFile tempIn;
    if (!tempIn.open()) {
        error = "Failed to create temporary file for export.";
        return false;
    }
    tempIn.write(molBlockOrSmiles.toUtf8());
    tempIn.flush();

    QProcess proc;
    QStringList args;
    args << "-imol" << tempIn.fileName();
    args << QString("-o%1").arg(format);
    args << "-O" << filePath;

    proc.start(m_obabelPath, args);
    if (!proc.waitForFinished(10000) || proc.exitCode() != 0) {
        error = QString::fromUtf8(proc.readAllStandardError()).trimmed();
        return false;
    }

    return true;
}

bool OpenBabelBridge::generate3DConformer(const QString &smiles, QString &outSdf3D, QString &error) const {
    if (!m_available) {
        error = "Open Babel CLI (obabel) is not installed.";
        return false;
    }

    QProcess proc;
    QStringList args;
    args << QString("-:%1").arg(smiles);
    args << "--gen3d";
    args << "-osdf";

    proc.start(m_obabelPath, args);
    if (!proc.waitForFinished(15000) || proc.exitCode() != 0) {
        error = QString::fromUtf8(proc.readAllStandardError()).trimmed();
        return false;
    }

    outSdf3D = QString::fromUtf8(proc.readAllStandardOutput());
    return !outSdf3D.isEmpty();
}

} // namespace MolForge
