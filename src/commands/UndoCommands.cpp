#include "UndoCommands.h"
#include "model/ChemicalAbbreviation.h"
#include "chemistry/PeriodicTable.h"

namespace MolForge {

AddAtomCommand::AddAtomCommand(Document *doc, uint64_t molId, const Atom &atom, QUndoCommand *parent)
    : QUndoCommand("Add Atom", parent), m_doc(doc), m_molId(molId), m_atom(atom) {
}

void AddAtomCommand::redo() {
    Molecule *mol = m_doc->molecule(m_molId);
    if (!mol) {
        Molecule newMol(m_molId);
        m_doc->addMolecule(newMol);
        mol = m_doc->molecule(m_molId);
    }
    if (mol) {
        if (m_atom.id() == 0 || m_doc->hasAtom(m_atom.id())) {
            m_atom.setId(m_doc->nextAtomId());
        }
        uint64_t assignedId = mol->addAtom(m_atom);
        m_atom.setId(assignedId);
        m_doc->setModified(true);
    }
}

void AddAtomCommand::undo() {
    Molecule *mol = m_doc->molecule(m_molId);
    if (mol) {
        mol->removeAtom(m_atom.id());
        m_doc->setModified(true);
    }
}

MoveAtomsCommand::MoveAtomsCommand(Document *doc, const QMap<uint64_t, QPair<QPointF, QPointF>> &atomMoves,
                                   QUndoCommand *parent)
    : QUndoCommand("Move Atoms", parent), m_doc(doc), m_atomMoves(atomMoves) {
}

void MoveAtomsCommand::redo() {
    for (auto it = m_atomMoves.begin(); it != m_atomMoves.end(); ++it) {
        Atom *at = m_doc->findAtom(it.key());
        if (at) {
            at->setPosition(it.value().second);
        }
    }
    m_doc->setModified(true);
}

void MoveAtomsCommand::undo() {
    for (auto it = m_atomMoves.begin(); it != m_atomMoves.end(); ++it) {
        Atom *at = m_doc->findAtom(it.key());
        if (at) {
            at->setPosition(it.value().first);
        }
    }
    m_doc->setModified(true);
}

AddBondCommand::AddBondCommand(Document *doc, uint64_t molId, const Bond &bond, QUndoCommand *parent)
    : QUndoCommand("Add Bond", parent), m_doc(doc), m_molId(molId), m_bond(bond) {
}

void AddBondCommand::redo() {
    Molecule *mol = m_doc->molecule(m_molId);
    if (mol) {
        if (m_bond.id() == 0 || m_doc->hasBond(m_bond.id())) {
            m_bond.setId(m_doc->nextBondId());
        }
        uint64_t assignedId = mol->addBond(m_bond);
        m_bond.setId(assignedId);
        m_doc->setModified(true);
    }
}

void AddBondCommand::undo() {
    Molecule *mol = m_doc->molecule(m_molId);
    if (mol) {
        mol->removeBond(m_bond.id());
        m_doc->setModified(true);
    }
}

ChangeBondOrderCommand::ChangeBondOrderCommand(Document *doc, uint64_t bondId, BondOrder newOrder,
                                               BondStyle newStyle, QUndoCommand *parent)
    : QUndoCommand("Change Bond", parent), m_doc(doc), m_bondId(bondId), m_newOrder(newOrder), m_newStyle(newStyle) {
    Bond *b = m_doc->findBond(bondId);
    if (b) {
        m_oldOrder = b->order();
        m_oldStyle = b->style();
    }
}

void ChangeBondOrderCommand::redo() {
    Bond *b = m_doc->findBond(m_bondId);
    if (b) {
        b->setOrder(m_newOrder);
        b->setStyle(m_newStyle);
        m_doc->setModified(true);
    }
}

void ChangeBondOrderCommand::undo() {
    Bond *b = m_doc->findBond(m_bondId);
    if (b) {
        b->setOrder(m_oldOrder);
        b->setStyle(m_oldStyle);
        m_doc->setModified(true);
    }
}

ChangeAtomElementCommand::ChangeAtomElementCommand(Document *doc, uint64_t atomId, const QString &newElem,
                                                   int newCharge, QUndoCommand *parent)
    : QUndoCommand("Change Atom", parent), m_doc(doc), m_atomId(atomId), m_newElem(newElem), m_newCharge(newCharge) {
    Atom *at = m_doc->findAtom(atomId);
    if (at) {
        m_oldElem = at->element();
        m_oldAtomicNumber = at->atomicNumber();
        m_oldCustomLabel = at->customLabel();
        m_oldLabelType = at->labelType();
        m_oldCharge = at->formalCharge();
    }
}

void ChangeAtomElementCommand::redo() {
    Atom *at = m_doc->findAtom(m_atomId);
    if (at) {
        if (m_firstRun) {
            m_oldElem = at->element();
            m_oldAtomicNumber = at->atomicNumber();
            m_oldCustomLabel = at->customLabel();
            m_oldLabelType = at->labelType();
            m_oldCharge = at->formalCharge();
            m_firstRun = false;
        }
        at->setElement(m_newElem);
        const auto *info = PeriodicTable::instance().get(m_newElem);
        at->setAtomicNumber(info ? info->atomicNumber : 6);
        at->setCustomLabel("");
        at->setLabelType(AtomLabelType::Element);
        at->setFormalCharge(m_newCharge);
        m_doc->setModified(true);
    }
}

void ChangeAtomElementCommand::undo() {
    Atom *at = m_doc->findAtom(m_atomId);
    if (at) {
        at->setElement(m_oldElem);
        at->setAtomicNumber(m_oldAtomicNumber);
        at->setCustomLabel(m_oldCustomLabel);
        at->setLabelType(m_oldLabelType);
        at->setFormalCharge(m_oldCharge);
        m_doc->setModified(true);
    }
}

ConnectAndMergeMoleculesCommand::ConnectAndMergeMoleculesCommand(Document *doc,
                                                               const MergeEndpoint &ep1,
                                                               const MergeEndpoint &ep2,
                                                               BondOrder order,
                                                               BondStyle style,
                                                               const QString &stereoLabel,
                                                               QUndoCommand *parent)
    : ConnectAndMergeMoleculesCommand(doc, ep1.moleculeId, ep2.moleculeId, ep1, ep2, order, style, stereoLabel, parent) {
}

ConnectAndMergeMoleculesCommand::ConnectAndMergeMoleculesCommand(Document *doc,
                                                               uint64_t targetMolId,
                                                               uint64_t sourceMolId,
                                                               const MergeEndpoint &ep1,
                                                               const MergeEndpoint &ep2,
                                                               BondOrder order,
                                                               BondStyle style,
                                                               const QString &stereoLabel,
                                                               QUndoCommand *parent)
    : QUndoCommand("Connect Molecules", parent),
      m_doc(doc),
      m_molId1(targetMolId),
      m_molId2(sourceMolId),
      m_ep1(ep1),
      m_ep2(ep2),
      m_order(order),
      m_style(style),
      m_stereoLabel(stereoLabel) {
    const Molecule *m1 = m_doc ? m_doc->molecule(m_molId1) : nullptr;
    const Molecule *m2 = m_doc ? m_doc->molecule(m_molId2) : nullptr;
    if (m1) m_savedMol1 = *m1;
    if (m2) m_savedMol2 = *m2;
}

ConnectAndMergeMoleculesCommand::ConnectAndMergeMoleculesCommand(Document *doc, uint64_t molId1, uint64_t molId2,
                                                               const Bond &connectingBond, QUndoCommand *parent)
    : ConnectAndMergeMoleculesCommand(doc, molId1, molId2,
                                      MergeEndpoint(molId1, connectingBond.atom1Id()),
                                      MergeEndpoint(molId2, connectingBond.atom2Id()),
                                      connectingBond.order(),
                                      connectingBond.style(),
                                      connectingBond.stereoLabel(),
                                      parent) {
}

void ConnectAndMergeMoleculesCommand::redo() {
    if (!m_doc) return;
    Molecule *m1 = m_doc->molecule(m_molId1);
    Molecule *m2 = m_doc->molecule(m_molId2);
    if (!m1) return;

    if (m_firstRun) {
        if (!m2) return;
        m_savedMol1 = *m1;
        m_savedMol2 = *m2;

        m_atomIdMap.clear();
        m_bondIdMap.clear();

        // Find global maximum atom and bond IDs across the entire document
        uint64_t maxAtomId = 0;
        uint64_t maxBondId = 0;
        QSet<uint64_t> existingAtomIds;
        QSet<uint64_t> existingBondIds;

        for (const auto &mol : m_doc->molecules()) {
            for (const auto &at : mol.atoms()) {
                existingAtomIds.insert(at.id());
                if (at.id() > maxAtomId) maxAtomId = at.id();
            }
            for (const auto &b : mol.bonds()) {
                existingBondIds.insert(b.id());
                if (b.id() > maxBondId) maxBondId = b.id();
            }
        }

        // Remap atoms of m2 if they collide with m1 or another molecule, or are 0
        for (const auto &at : m_savedMol2.atoms()) {
            uint64_t oldId = at.id();
            if (oldId == 0 || existingAtomIds.contains(oldId) || m1->hasAtom(oldId)) {
                maxAtomId++;
                m_atomIdMap[oldId] = maxAtomId;
            } else {
                m_atomIdMap[oldId] = oldId;
            }
        }

        // Remap bonds of m2 if they collide with m1 or another molecule, or are 0
        for (const auto &b : m_savedMol2.bonds()) {
            uint64_t oldBId = b.id();
            if (oldBId == 0 || existingBondIds.contains(oldBId) || m1->hasBond(oldBId)) {
                maxBondId++;
                m_bondIdMap[oldBId] = maxBondId;
            } else {
                m_bondIdMap[oldBId] = oldBId;
            }
        }

        // Translate connecting bond endpoints:
        // Use EXPLICIT endpoint ownership.
        // Atoms belonging to m_molId1 retain their original IDs.
        // Atoms belonging to m_molId2 are translated through m_atomIdMap.
        uint64_t finalA1 = 0;
        uint64_t finalA2 = 0;

        if (m_ep1.moleculeId == m_molId1) {
            finalA1 = m_ep1.atomId;
        } else if (m_ep1.moleculeId == m_molId2) {
            finalA1 = m_atomIdMap.value(m_ep1.atomId, m_ep1.atomId);
        } else {
            // Defensive fallback
            if (m_savedMol1.hasAtom(m_ep1.atomId)) finalA1 = m_ep1.atomId;
            else finalA1 = m_atomIdMap.value(m_ep1.atomId, m_ep1.atomId);
        }

        if (m_ep2.moleculeId == m_molId1) {
            finalA2 = m_ep2.atomId;
        } else if (m_ep2.moleculeId == m_molId2) {
            finalA2 = m_atomIdMap.value(m_ep2.atomId, m_ep2.atomId);
        } else {
            // Defensive fallback
            if (m_savedMol2.hasAtom(m_ep2.atomId)) finalA2 = m_atomIdMap.value(m_ep2.atomId, m_ep2.atomId);
            else finalA2 = m_ep2.atomId;
        }

        maxBondId++;
        m_createdBondId = maxBondId;
        m_actualConnectingBond = Bond(m_createdBondId, finalA1, finalA2, m_order, m_style);
        m_actualConnectingBond.setStereoLabel(m_stereoLabel);

        m_firstRun = false;
    }

    // Insert all atoms from m_savedMol2 using m_atomIdMap into m1
    for (const auto &at : m_savedMol2.atoms()) {
        Atom copy = at;
        copy.setId(m_atomIdMap.value(at.id(), at.id()));
        m1->addAtom(copy);
    }

    // Insert all bonds from m_savedMol2 using m_bondIdMap and translated endpoints into m1
    for (const auto &b : m_savedMol2.bonds()) {
        uint64_t newBId = m_bondIdMap.value(b.id(), b.id());
        uint64_t newA1 = m_atomIdMap.value(b.atom1Id(), b.atom1Id());
        uint64_t newA2 = m_atomIdMap.value(b.atom2Id(), b.atom2Id());
        Bond copy(newBId, newA1, newA2, b.order(), b.style());
        copy.setStereoLabel(b.stereoLabel());
        m1->addBond(copy);
    }

    // Add the connecting bond to m1
    m1->addBond(m_actualConnectingBond);

    // Remove m2 from document
    m_doc->removeMolecule(m_molId2);
    m_doc->setModified(true);
}

void ConnectAndMergeMoleculesCommand::undo() {
    if (!m_doc) return;

    // Restore m1 to its exact pre-merge state
    Molecule *m1 = m_doc->molecule(m_molId1);
    if (m1) {
        *m1 = m_savedMol1;
    } else {
        m_doc->molecules().insert(m_molId1, m_savedMol1);
    }

    // Restore m2 to its exact pre-merge state
    m_doc->molecules().insert(m_molId2, m_savedMol2);

    m_doc->setModified(true);
}

ChangeAtomLabelCommand::ChangeAtomLabelCommand(Document *doc, uint64_t atomId, const QString &newLabel, QUndoCommand *parent)
    : QUndoCommand("Change Atom Label", parent), m_doc(doc), m_atomId(atomId), m_newLabel(newLabel) {
    Atom *at = m_doc->findAtom(atomId);
    if (at) {
        m_oldElem = at->element();
        m_oldAtomicNumber = at->atomicNumber();
        m_oldCustomLabel = at->customLabel();
        m_oldLabelType = at->labelType();
        m_oldCharge = at->formalCharge();
    }
}

void ChangeAtomLabelCommand::redo() {
    Atom *at = m_doc->findAtom(m_atomId);
    if (!at) return;

    if (m_firstRun) {
        m_oldElem = at->element();
        m_oldAtomicNumber = at->atomicNumber();
        m_oldCustomLabel = at->customLabel();
        m_oldLabelType = at->labelType();
        m_oldCharge = at->formalCharge();
        m_firstRun = false;
    }

    const auto &mgr = ChemicalAbbreviationManager::instance();
    AtomLabelType lType = mgr.classifyLabel(m_newLabel);

    if (lType == AtomLabelType::Element) {
        QString elem = m_newLabel.left(1).toUpper();
        if (m_newLabel.length() > 1) elem += m_newLabel.mid(1).toLower();
        at->setElement(elem);
        const auto *info = PeriodicTable::instance().get(elem);
        at->setAtomicNumber(info ? info->atomicNumber : 6);
        at->setCustomLabel("");
        at->setLabelType(AtomLabelType::Element);
    } else {
        at->setElement(m_newLabel);
        at->setAtomicNumber(0);
        at->setCustomLabel(m_newLabel);
        at->setLabelType(lType);
    }
    m_doc->setModified(true);
}

void ChangeAtomLabelCommand::undo() {
    Atom *at = m_doc->findAtom(m_atomId);
    if (!at) return;
    at->setElement(m_oldElem);
    at->setAtomicNumber(m_oldAtomicNumber);
    at->setCustomLabel(m_oldCustomLabel);
    at->setLabelType(m_oldLabelType);
    at->setFormalCharge(m_oldCharge);
    m_doc->setModified(true);
}

ChangeAtomChargeOrRadicalCommand::ChangeAtomChargeOrRadicalCommand(Document *doc, uint64_t atomId, int newCharge, RadicalType newRadical, QUndoCommand *parent)
    : QUndoCommand("Change Charge / Radical", parent), m_doc(doc), m_atomId(atomId), m_newCharge(newCharge), m_newRadical(newRadical) {
    Atom *at = m_doc->findAtom(atomId);
    if (at) {
        m_oldCharge = at->formalCharge();
        m_oldRadical = at->radical();
    }
}

void ChangeAtomChargeOrRadicalCommand::redo() {
    Atom *at = m_doc->findAtom(m_atomId);
    if (!at) return;
    if (m_firstRun) {
        m_oldCharge = at->formalCharge();
        m_oldRadical = at->radical();
        m_firstRun = false;
    }
    at->setFormalCharge(m_newCharge);
    at->setRadical(m_newRadical);
    m_doc->setModified(true);
}

void ChangeAtomChargeOrRadicalCommand::undo() {
    Atom *at = m_doc->findAtom(m_atomId);
    if (!at) return;
    at->setFormalCharge(m_oldCharge);
    at->setRadical(m_oldRadical);
    m_doc->setModified(true);
}

ChangeAtomPropertiesCommand::ChangeAtomPropertiesCommand(Document *doc, uint64_t atomId, int isotope,
                                                         int formalCharge, RadicalType radical, int lonePairs,
                                                         QUndoCommand *parent)
    : QUndoCommand("Change Atom Properties", parent), m_doc(doc), m_atomId(atomId),
      m_newIsotope(isotope), m_newCharge(formalCharge), m_newRadical(radical), m_newLonePairs(lonePairs) {
    if (const Atom *atom = m_doc->findAtom(atomId)) {
        m_oldIsotope = atom->isotope();
        m_oldCharge = atom->formalCharge();
        m_oldRadical = atom->radical();
        m_oldLonePairs = atom->lonePairs();
        m_firstRun = false;
    }
}

void ChangeAtomPropertiesCommand::redo() {
    Atom *atom = m_doc->findAtom(m_atomId);
    if (!atom) return;
    if (m_firstRun) {
        m_oldIsotope = atom->isotope();
        m_oldCharge = atom->formalCharge();
        m_oldRadical = atom->radical();
        m_oldLonePairs = atom->lonePairs();
        m_firstRun = false;
    }
    atom->setIsotope(m_newIsotope);
    atom->setFormalCharge(m_newCharge);
    atom->setRadical(m_newRadical);
    atom->setLonePairs(m_newLonePairs);
    m_doc->setModified(true);
}

void ChangeAtomPropertiesCommand::undo() {
    Atom *atom = m_doc->findAtom(m_atomId);
    if (!atom) return;
    atom->setIsotope(m_oldIsotope);
    atom->setFormalCharge(m_oldCharge);
    atom->setRadical(m_oldRadical);
    atom->setLonePairs(m_oldLonePairs);
    m_doc->setModified(true);
}

ChangeAtomMapCommand::ChangeAtomMapCommand(Document *doc, uint64_t atomId, int atomMap,
                                           QUndoCommand *parent)
    : QUndoCommand("Change Atom Map Number", parent), m_doc(doc), m_atomId(atomId),
      m_newAtomMap(atomMap) {
    if (const Atom *atom = m_doc->findAtom(atomId)) {
        m_oldAtomMap = atom->atomMap();
        m_firstRun = false;
    }
}

void ChangeAtomMapCommand::redo() {
    Atom *atom = m_doc->findAtom(m_atomId);
    if (!atom) return;
    if (m_firstRun) {
        m_oldAtomMap = atom->atomMap();
        m_firstRun = false;
    }
    atom->setAtomMap(m_newAtomMap);
    m_doc->setModified(true);
}

void ChangeAtomMapCommand::undo() {
    Atom *atom = m_doc->findAtom(m_atomId);
    if (!atom) return;
    atom->setAtomMap(m_oldAtomMap);
    m_doc->setModified(true);
}

ChangeMoleculeCoefficientCommand::ChangeMoleculeCoefficientCommand(Document *doc, uint64_t moleculeId,
                                                                   int coefficient, QUndoCommand *parent)
    : QUndoCommand("Change Stoichiometric Coefficient", parent), m_doc(doc),
      m_moleculeId(moleculeId), m_newCoefficient(qBound(1, coefficient, 999)) {
    if (const Molecule *molecule = m_doc->molecule(moleculeId)) {
        m_oldCoefficient = molecule->stoichiometricCoefficient();
        m_firstRun = false;
    }
}

void ChangeMoleculeCoefficientCommand::redo() {
    Molecule *molecule = m_doc->molecule(m_moleculeId);
    if (!molecule) return;
    if (m_firstRun) {
        m_oldCoefficient = molecule->stoichiometricCoefficient();
        m_firstRun = false;
    }
    molecule->setStoichiometricCoefficient(m_newCoefficient);
    m_doc->setModified(true);
}

void ChangeMoleculeCoefficientCommand::undo() {
    Molecule *molecule = m_doc->molecule(m_moleculeId);
    if (!molecule) return;
    molecule->setStoichiometricCoefficient(m_oldCoefficient);
    m_doc->setModified(true);
}

SetMoleculeVisibilityCommand::SetMoleculeVisibilityCommand(Document *doc, uint64_t moleculeId,
                                                           bool visible, QUndoCommand *parent)
    : QUndoCommand(visible ? "Show Structure" : "Hide Structure", parent),
      m_doc(doc), m_moleculeId(moleculeId), m_newVisible(visible) {
    if (const Molecule *molecule = m_doc ? m_doc->molecule(moleculeId) : nullptr) {
        m_oldVisible = molecule->isVisible();
    }
}

void SetMoleculeVisibilityCommand::redo() {
    Molecule *molecule = m_doc ? m_doc->molecule(m_moleculeId) : nullptr;
    if (!molecule) return;
    if (m_firstRun) {
        m_oldVisible = molecule->isVisible();
        m_firstRun = false;
    }
    molecule->setVisible(m_newVisible);
    m_doc->setModified(true);
}

void SetMoleculeVisibilityCommand::undo() {
    Molecule *molecule = m_doc ? m_doc->molecule(m_moleculeId) : nullptr;
    if (!molecule) return;
    molecule->setVisible(m_oldVisible);
    m_doc->setModified(true);
}

ChangeReactionConditionsCommand::ChangeReactionConditionsCommand(Document *doc, uint64_t reactionId,
                                                                 const QString &above, const QString &below,
                                                                 QUndoCommand *parent)
    : QUndoCommand("Edit Reaction Conditions", parent), m_doc(doc), m_reactionId(reactionId),
      m_newAbove(above), m_newBelow(below) {
    if (const Reaction *reaction = m_doc->reaction(reactionId)) {
        const ReactionArrow arrow = reaction->arrow();
        m_oldAbove = arrow.conditionsAbove();
        m_oldBelow = arrow.conditionsBelow();
    }
}

void ChangeReactionConditionsCommand::redo() {
    Reaction *reaction = m_doc->reaction(m_reactionId);
    if (!reaction) return;
    ReactionArrow arrow = reaction->arrow();
    arrow.setConditionsAbove(m_newAbove);
    arrow.setConditionsBelow(m_newBelow);
    reaction->setArrow(arrow);
    m_doc->setModified(true);
}

void ChangeReactionConditionsCommand::undo() {
    Reaction *reaction = m_doc->reaction(m_reactionId);
    if (!reaction) return;
    ReactionArrow arrow = reaction->arrow();
    arrow.setConditionsAbove(m_oldAbove);
    arrow.setConditionsBelow(m_oldBelow);
    reaction->setArrow(arrow);
    m_doc->setModified(true);
}

ExpandAbbreviationCommand::ExpandAbbreviationCommand(Document *doc, uint64_t atomId, QUndoCommand *parent)
    : QUndoCommand("Expand Abbreviation", parent), m_doc(doc), m_atomId(atomId) {
    if (m_doc->findAtom(atomId, &m_molId)) {
        Molecule *mol = m_doc->molecule(m_molId);
        if (mol) {
            m_savedMol = *mol;
        }
    }
}

void ExpandAbbreviationCommand::redo() {
    Molecule *mol = m_doc->molecule(m_molId);
    if (!mol) return;
    if (m_firstRun) {
        m_savedMol = *mol;
        m_firstRun = false;
    }
    ChemicalAbbreviationManager::instance().expandAbbreviation(*mol, m_atomId);
    m_doc->setModified(true);
}

void ExpandAbbreviationCommand::undo() {
    Molecule *mol = m_doc->molecule(m_molId);
    if (!mol) return;
    *mol = m_savedMol;
    m_doc->setModified(true);
}

DeleteSelectionCommand::DeleteSelectionCommand(Document *doc, const QList<uint64_t> &atomIds,
                                               const QList<uint64_t> &bondIds,
                                               const QList<uint64_t> &graphicIds,
                                               QUndoCommand *parent)
    : QUndoCommand("Delete Selection", parent), m_doc(doc), m_atomIds(atomIds), m_bondIds(bondIds), m_graphicIds(graphicIds) {
    // Cache items before deleting
    for (uint64_t aId : atomIds) {
        uint64_t molId = 0;
        Atom *at = m_doc->findAtom(aId, &molId);
        if (at) {
            m_savedAtoms.append({molId, *at});
            // Also store any connected bonds if not already included
            Molecule *m = m_doc->molecule(molId);
            if (m) {
                for (uint64_t bId : m->connectedBonds(aId)) {
                    if (!m_bondIds.contains(bId)) {
                        m_savedBonds.append({molId, *m->bond(bId)});
                    }
                }
            }
        }
    }

    for (uint64_t bId : bondIds) {
        uint64_t molId = 0;
        Bond *b = m_doc->findBond(bId, &molId);
        if (b) {
            m_savedBonds.append({molId, *b});
        }
    }

    for (uint64_t gId : graphicIds) {
        GraphicObject *g = m_doc->graphicObject(gId);
        if (g) {
            m_savedGraphics.append(*g);
        }
    }
}

void DeleteSelectionCommand::redo() {
    for (uint64_t aId : m_atomIds) {
        uint64_t molId = 0;
        if (m_doc->findAtom(aId, &molId)) {
            Molecule *m = m_doc->molecule(molId);
            if (m) m->removeAtom(aId);
        }
    }
    for (uint64_t bId : m_bondIds) {
        uint64_t molId = 0;
        if (m_doc->findBond(bId, &molId)) {
            Molecule *m = m_doc->molecule(molId);
            if (m) m->removeBond(bId);
        }
    }
    for (uint64_t gId : m_graphicIds) {
        m_doc->removeGraphicObject(gId);
    }
    m_doc->setModified(true);
}

void DeleteSelectionCommand::undo() {
    for (const auto &pair : m_savedAtoms) {
        Molecule *m = m_doc->molecule(pair.first);
        if (!m) {
            Molecule newM(pair.first);
            m_doc->addMolecule(newM);
            m = m_doc->molecule(pair.first);
        }
        if (m) m->addAtom(pair.second);
    }

    for (const auto &pair : m_savedBonds) {
        Molecule *m = m_doc->molecule(pair.first);
        if (m) m->addBond(pair.second);
    }

    for (const auto &g : m_savedGraphics) {
        m_doc->addGraphicObject(g);
    }
    m_doc->setModified(true);
}

AddMoleculeCommand::AddMoleculeCommand(Document *doc, const Molecule &mol, QUndoCommand *parent)
    : QUndoCommand("Add Molecule", parent), m_doc(doc), m_mol(mol) {
}

void AddMoleculeCommand::redo() {
    uint64_t assignedId = m_doc->addMolecule(m_mol);
    m_mol.setId(assignedId);
    const Molecule *stored = m_doc->molecule(assignedId);
    if (stored) {
        m_mol = *stored;
    }
    m_doc->setModified(true);
}

void AddMoleculeCommand::undo() {
    m_doc->removeMolecule(m_mol.id());
    m_doc->setModified(true);
}

AddGraphicObjectCommand::AddGraphicObjectCommand(Document *doc, const GraphicObject &obj, QUndoCommand *parent)
    : QUndoCommand("Add Object", parent), m_doc(doc), m_obj(obj) {
}

void AddGraphicObjectCommand::redo() {
    uint64_t assignedId = m_doc->addGraphicObject(m_obj);
    m_obj.setId(assignedId);
    m_doc->setModified(true);
}

void AddGraphicObjectCommand::undo() {
    m_doc->removeGraphicObject(m_obj.id());
    m_doc->setModified(true);
}

ChangeGraphicObjectCommand::ChangeGraphicObjectCommand(Document *doc,
                                                       const GraphicObject &newObject,
                                                       QUndoCommand *parent)
    : QUndoCommand("Change Graphic Object", parent),
      m_doc(doc),
      m_objectId(newObject.id()),
      m_newObject(newObject) {
    if (const GraphicObject *oldObject = m_doc ? m_doc->graphicObject(m_objectId) : nullptr) {
        m_oldObject = *oldObject;
    }
}

void ChangeGraphicObjectCommand::redo() {
    if (!m_doc) return;
    GraphicObject *object = m_doc->graphicObject(m_objectId);
    if (!object) return;
    if (m_firstRun) {
        m_oldObject = *object;
        m_firstRun = false;
    }
    *object = m_newObject;
    m_doc->setModified(true);
}

void ChangeGraphicObjectCommand::undo() {
    if (!m_doc) return;
    GraphicObject *object = m_doc->graphicObject(m_objectId);
    if (!object) return;
    *object = m_oldObject;
    m_doc->setModified(true);
}

TransformSelectionCommand::TransformSelectionCommand(Document *doc,
                                                     const QMap<uint64_t, QPair<QPointF, QPointF>> &atomMoves,
                                                     const QMap<uint64_t, QPair<GraphicObject, GraphicObject>> &graphicMoves,
                                                     const QMap<uint64_t, QPair<BondStyle, BondStyle>> &bondStyleChanges,
                                                     const QString &actionName,
                                                     QUndoCommand *parent)
    : QUndoCommand(actionName, parent), m_doc(doc), m_atomMoves(atomMoves),
      m_graphicMoves(graphicMoves), m_bondStyleChanges(bondStyleChanges) {
}

void TransformSelectionCommand::redo() {
    for (auto it = m_atomMoves.begin(); it != m_atomMoves.end(); ++it) {
        Atom *at = m_doc->findAtom(it.key());
        if (at) at->setPosition(it.value().second);
    }
    for (auto it = m_graphicMoves.begin(); it != m_graphicMoves.end(); ++it) {
        GraphicObject *g = m_doc->graphicObject(it.key());
        if (g) *g = it.value().second;
    }
    for (auto it = m_bondStyleChanges.begin(); it != m_bondStyleChanges.end(); ++it) {
        Bond *b = m_doc->findBond(it.key());
        if (b) b->setStyle(it.value().second);
    }
    m_doc->setModified(true);
}

void TransformSelectionCommand::undo() {
    for (auto it = m_atomMoves.begin(); it != m_atomMoves.end(); ++it) {
        Atom *at = m_doc->findAtom(it.key());
        if (at) at->setPosition(it.value().first);
    }
    for (auto it = m_graphicMoves.begin(); it != m_graphicMoves.end(); ++it) {
        GraphicObject *g = m_doc->graphicObject(it.key());
        if (g) *g = it.value().first;
    }
    for (auto it = m_bondStyleChanges.begin(); it != m_bondStyleChanges.end(); ++it) {
        Bond *b = m_doc->findBond(it.key());
        if (b) b->setStyle(it.value().first);
    }
    m_doc->setModified(true);
}

DuplicateSelectionCommand::DuplicateSelectionCommand(Document *doc,
                                                     const QList<Molecule> &newMolecules,
                                                     const QList<GraphicObject> &newGraphics,
                                                     QUndoCommand *parent)
    : QUndoCommand("Duplicate Selection", parent), m_doc(doc), m_molecules(newMolecules), m_graphics(newGraphics) {
}

void DuplicateSelectionCommand::redo() {
    m_addedMolIds.clear();
    for (int i = 0; i < m_molecules.size(); ++i) {
        uint64_t id = m_doc->addMolecule(m_molecules[i]);
        m_addedMolIds.append(id);
        const Molecule *stored = m_doc->molecule(id);
        if (stored) {
            m_molecules[i] = *stored;
        }
    }
    m_addedGraphicIds.clear();
    for (int i = 0; i < m_graphics.size(); ++i) {
        uint64_t id = m_doc->addGraphicObject(m_graphics[i]);
        m_addedGraphicIds.append(id);
        const GraphicObject *stored = m_doc->graphicObject(id);
        if (stored) {
            m_graphics[i] = *stored;
        }
    }
    m_doc->setModified(true);
}

void DuplicateSelectionCommand::undo() {
    for (uint64_t mId : m_addedMolIds) {
        m_doc->removeMolecule(mId);
    }
    m_addedMolIds.clear();
    for (uint64_t gId : m_addedGraphicIds) {
        m_doc->removeGraphicObject(gId);
    }
    m_addedGraphicIds.clear();
    m_doc->setModified(true);
}

} // namespace MolForge
