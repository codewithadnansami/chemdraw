#pragma once

#include "model/Molecule.h"
#include <QString>
#include <QMap>

namespace MolForge {

class IupacNaming {
public:
    // Structure to systematic IUPAC name
    static bool structureToName(const Molecule &mol, QString &outIupacName, QString &outStatus);

    // Systematic or common name to chemical structure
    static bool nameToStructure(const QString &name, Molecule &outMol, QString &outError);

    // Compute canonical IUPAC atom numbering
    static QMap<uint64_t, int> computeIupacAtomNumbering(const Molecule &mol);

    // Format structure caption with live molecular info
    static QString generateStructureCaption(const Molecule &mol);
};

} // namespace MolForge
