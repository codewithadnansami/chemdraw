#pragma once

#include <QString>
#include <optional>
#include "model/Molecule.h"

namespace MolForge {

/**
 * @brief OpsinBridge provides offline parsing of systematic chemical nomenclature
 * (IUPAC names) into molecular structures (SMILES, InChI, MolForge Molecule).
 *
 * It uses the Open Parser for Systematic IUPAC Nomenclature (OPSIN), developed by
 * the University of Cambridge (Daniel Lowe et al.), licensed under the Artistic License.
 */
class OpsinBridge {
public:
    static OpsinBridge& instance();

    bool isAvailable() const;
    QString javaBinaryPath() const;
    QString jarPath() const;

    // Systematic IUPAC Name to Structure conversions
    bool nameToSmiles(const QString &iupacName, QString &outSmiles, QString &error) const;
    bool nameToInChI(const QString &iupacName, QString &outInChI, QString &error) const;
    std::optional<Molecule> nameToMolecule(const QString &iupacName, QString &error) const;

private:
    OpsinBridge();
    QString m_javaPath;
    QString m_jarPath;
    bool m_available{false};
    void detectEnvironment();
};

} // namespace MolForge
