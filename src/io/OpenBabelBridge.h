#pragma once

#include <QString>
#include <QStringList>
#include "model/Molecule.h"

namespace MolForge {

/**
 * @brief OpenBabelBridge provides a strictly process-isolated connector to the Open Babel
 * chemical toolbox CLI (`obabel`).
 *
 * ARCHITECTURAL & LEGAL BOUNDARY:
 * Open Babel is licensed under GPL-2.0. To prevent copyleft license contamination of
 * MolForge's core proprietary and commercial codebase, this bridge never links directly
 * against `libopenbabel.dylib` or any GPL header files. Instead, all format translations
 * (CDX, CDXML, PDB, Gaussian log, CML, XYZ) and 3D coordinate generation occur via IPC
 * through child processes (`QProcess`).
 */
class OpenBabelBridge {
public:
    static OpenBabelBridge& instance();

    bool isAvailable() const;
    QString binaryPath() const;
    QString version() const;

    // Supported formats
    QStringList supportedInputFormats() const;
    QStringList supportedOutputFormats() const;

    // Format Conversion IPC
    bool convertFormat(const QString &inputData, const QString &inFormat,
                       const QString &outFormat, QString &outputData, QString &error) const;

    // File Import / Export
    bool importFile(const QString &filePath, QString &outMolBlockOrSmiles, QString &error) const;
    bool exportFile(const QString &molBlockOrSmiles, const QString &filePath,
                    const QString &format, QString &error) const;

    // 3D Conformation generation via Open Babel MMFF94/UFF
    bool generate3DConformer(const QString &smiles, QString &outSdf3D, QString &error) const;

private:
    OpenBabelBridge();
    QString m_obabelPath;
    bool m_available{false};
    QString m_version;
    void detectBinary();
};

} // namespace MolForge
