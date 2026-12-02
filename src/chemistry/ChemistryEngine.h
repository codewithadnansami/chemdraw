#pragma once

#include "model/Molecule.h"
#include <QString>
#include <QList>
#include <QMap>

namespace MolForge {

struct ReactionBalanceResult {
    QMap<QString, int> reactantAtoms;
    QMap<QString, int> productAtoms;
    int reactantCharge{0};
    int productCharge{0};

    QMap<QString, int> atomImbalance() const;
    bool isBalanced() const;
};

class ChemistryEngine {
public:
    static ChemistryEngine& instance();

    bool isRDKitEnabled() const;

    // Chemical validation
    QList<QString> checkStructure(const Molecule &mol);

    // SMILES and InChI (Standard IUPAC / InChI Trust)
    QString toSMILES(const Molecule &mol);
    Molecule fromSMILES(const QString &smiles);
    QString toInChI(const Molecule &mol);
    QString toInChIKey(const Molecule &mol);
    Molecule fromInChI(const QString &inchi);
    ReactionBalanceResult analyzeReactionBalance(const QList<Molecule> &reactants,
                                                 const QList<Molecule> &products) const;

    // 2D Structure Cleanup
    bool clean2D(Molecule &mol, double targetBondLength = 35.0);
    bool nativeClean2D(Molecule &mol, double targetBondLength);

    // Returns true only for an RDKit-generated conformer; false leaves approximate
    // coordinates in out3D when RDKit is unavailable or embedding fails.
    bool generate3D(const Molecule &mol, Molecule &out3D);

    // Substructure search
    bool substructureMatch(const Molecule &target, const Molecule &query, QList<uint64_t> &matchedAtomIds);

    // Reference molecules matching ChemDraw documentation
    Molecule createDoxorubicinDemo();
    Molecule createCaffeineDemo();

private:
    ChemistryEngine() = default;

    // Native fallbacks when RDKit is not active
    QString nativeToSMILES(const Molecule &mol);
    Molecule nativeFromSMILES(const QString &smiles);
};

} // namespace MolForge
