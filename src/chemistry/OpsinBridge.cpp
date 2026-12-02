#include "chemistry/OpsinBridge.h"
#include "chemistry/ChemistryEngine.h"
#include <QProcess>
#include <QStandardPaths>
#include <QFileInfo>
#include <QDir>
#include <QCoreApplication>

namespace MolForge {

OpsinBridge& OpsinBridge::instance() {
    static OpsinBridge s_instance;
    return s_instance;
}

OpsinBridge::OpsinBridge() {
    detectEnvironment();
}

void OpsinBridge::detectEnvironment() {
    // 1. Locate Java binary
    QStringList javaCandidates = {
        "/opt/homebrew/opt/openjdk/bin/java",
        "/opt/homebrew/bin/java",
        "/usr/local/bin/java",
        QStandardPaths::findExecutable("java")
    };

    for (const auto &cand : javaCandidates) {
        if (!cand.isEmpty() && QFileInfo::exists(cand)) {
            QProcess proc;
            proc.start(cand, {"-version"});
            if (proc.waitForFinished(3000) && proc.exitCode() == 0) {
                m_javaPath = cand;
                break;
            }
        }
    }

    // 2. Locate OPSIN JAR
    QStringList jarCandidates = {
        QDir::current().filePath("tools/opsin/opsin-cli-2.9.0.jar"),
        QCoreApplication::applicationDirPath() + "/../tools/opsin/opsin-cli-2.9.0.jar",
        "/Users/adnan/Downloads/MolForge/tools/opsin/opsin-cli-2.9.0.jar"
    };

    for (const auto &jcand : jarCandidates) {
        if (QFileInfo::exists(jcand)) {
            m_jarPath = QFileInfo(jcand).absoluteFilePath();
            break;
        }
    }

    m_available = (!m_javaPath.isEmpty() && !m_jarPath.isEmpty());
}

bool OpsinBridge::isAvailable() const {
    return m_available;
}

QString OpsinBridge::javaBinaryPath() const {
    return m_javaPath;
}

QString OpsinBridge::jarPath() const {
    return m_jarPath;
}

bool OpsinBridge::nameToSmiles(const QString &iupacName, QString &outSmiles, QString &error) const {
    if (!m_available) {
        error = "OPSIN engine or Java Runtime not found.";
        return false;
    }

    QString trimmed = iupacName.trimmed();
    if (trimmed.isEmpty()) {
        error = "Chemical name is empty.";
        return false;
    }

    QProcess proc;
    QStringList args;
    args << "-jar" << m_jarPath << "-osmi";

    proc.start(m_javaPath, args);
    if (!proc.waitForStarted(3000)) {
        error = "Failed to launch Java OPSIN process: " + proc.errorString();
        return false;
    }

    proc.write(trimmed.toUtf8() + "\n");
    proc.closeWriteChannel();

    if (!proc.waitForFinished(8000)) {
        proc.kill();
        error = "OPSIN parsing timed out.";
        return false;
    }

    QString rawOut = QString::fromUtf8(proc.readAllStandardOutput()).trimmed();
    QString rawErr = QString::fromUtf8(proc.readAllStandardError()).trimmed();

    // Check output lines
    QStringList lines = rawOut.split('\n');
    QString smi;
    for (const auto &line : lines) {
        QString l = line.trimmed();
        if (l.isEmpty() || l.startsWith("Run the jar") || l.startsWith("Enter a chemical name")) continue;
        if (l.contains("unparsable") || l.contains("uninterpretable")) {
            error = l;
            return false;
        }
        smi = l;
        break;
    }

    if (smi.isEmpty()) {
        error = !rawErr.isEmpty() ? rawErr : "OPSIN could not interpret systematic nomenclature for '" + iupacName + "'.";
        return false;
    }

    outSmiles = smi;
    return true;
}

bool OpsinBridge::nameToInChI(const QString &iupacName, QString &outInChI, QString &error) const {
    if (!m_available) {
        error = "OPSIN engine or Java Runtime not found.";
        return false;
    }

    QProcess proc;
    QStringList args;
    args << "-jar" << m_jarPath << "-oinchi";

    proc.start(m_javaPath, args);
    proc.write(iupacName.trimmed().toUtf8() + "\n");
    proc.closeWriteChannel();

    if (!proc.waitForFinished(8000)) {
        proc.kill();
        error = "OPSIN parsing timed out.";
        return false;
    }

    QString rawOut = QString::fromUtf8(proc.readAllStandardOutput()).trimmed();
    QStringList lines = rawOut.split('\n');
    for (const auto &line : lines) {
        QString l = line.trimmed();
        if (l.startsWith("InChI=")) {
            outInChI = l;
            return true;
        }
    }

    error = "Could not generate InChI from name: " + iupacName;
    return false;
}

std::optional<Molecule> OpsinBridge::nameToMolecule(const QString &iupacName, QString &error) const {
    QString smi;
    if (!nameToSmiles(iupacName, smi, error)) {
        return std::nullopt;
    }
    return ChemistryEngine::instance().fromSMILES(smi);
}

} // namespace MolForge
