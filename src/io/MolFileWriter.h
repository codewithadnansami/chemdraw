#pragma once

#include "model/Molecule.h"
#include <QString>

namespace MolForge {

class MolFileWriter {
public:
    static QString writeMolString(const Molecule &mol);
    static bool writeMolFile(const Molecule &mol, const QString &filePath);

    static Molecule readMolString(const QString &molContent);
    static Molecule readMolFile(const QString &filePath);
};

} // namespace MolForge
