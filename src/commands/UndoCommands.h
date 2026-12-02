#pragma once

#include <QUndoCommand>
#include "model/Document.h"

namespace MolForge {

class AddAtomCommand : public QUndoCommand {
public:
    AddAtomCommand(Document *doc, uint64_t molId, const Atom &atom, QUndoCommand *parent = nullptr);
    void undo() override;
    void redo() override;
    uint64_t atomId() const { return m_atom.id(); }

private:
    Document *m_doc;
    uint64_t m_molId;
    Atom m_atom;
};

class MoveAtomsCommand : public QUndoCommand {
public:
    MoveAtomsCommand(Document *doc, const QMap<uint64_t, QPair<QPointF, QPointF>> &atomMoves,
                     QUndoCommand *parent = nullptr);
    void undo() override;
    void redo() override;

private:
    Document *m_doc;
    QMap<uint64_t, QPair<QPointF, QPointF>> m_atomMoves; // atomId -> (oldPos, newPos)
};

class AddBondCommand : public QUndoCommand {
public:
    AddBondCommand(Document *doc, uint64_t molId, const Bond &bond, QUndoCommand *parent = nullptr);
    void undo() override;
    void redo() override;
    uint64_t bondId() const { return m_bond.id(); }

private:
    Document *m_doc;
    uint64_t m_molId;
    Bond m_bond;
};

class ChangeBondOrderCommand : public QUndoCommand {
public:
    ChangeBondOrderCommand(Document *doc, uint64_t bondId, BondOrder newOrder, BondStyle newStyle,
                           QUndoCommand *parent = nullptr);
    void undo() override;
    void redo() override;

private:
    Document *m_doc;
    uint64_t m_bondId;
    BondOrder m_oldOrder;
    BondOrder m_newOrder;
    BondStyle m_oldStyle;
    BondStyle m_newStyle;
};

class ChangeAtomElementCommand : public QUndoCommand {
public:
    ChangeAtomElementCommand(Document *doc, uint64_t atomId, const QString &newElem, int newCharge = 0,
                             QUndoCommand *parent = nullptr);
    void undo() override;
    void redo() override;

private:
    Document *m_doc;
    uint64_t m_atomId;
    QString m_oldElem;
    QString m_newElem;
    int m_oldAtomicNumber{6};
    QString m_oldCustomLabel;
    AtomLabelType m_oldLabelType{AtomLabelType::Element};
    int m_oldCharge{0};
    int m_newCharge{0};
    bool m_firstRun{true};
};

struct MergeEndpoint {
    uint64_t moleculeId{0};
    uint64_t atomId{0};

    MergeEndpoint() = default;
    MergeEndpoint(uint64_t molId, uint64_t aId) : moleculeId(molId), atomId(aId) {}
    bool isValid() const { return moleculeId != 0 && atomId != 0; }
};

class ConnectAndMergeMoleculesCommand : public QUndoCommand {
public:
    // Explicit endpoint ownership constructor (supports any drag direction)
    ConnectAndMergeMoleculesCommand(Document *doc,
                                   const MergeEndpoint &ep1,
                                   const MergeEndpoint &ep2,
                                   BondOrder order = BondOrder::Single,
                                   BondStyle style = BondStyle::Plain,
                                   const QString &stereoLabel = QString(),
                                   QUndoCommand *parent = nullptr);

    // Explicit target + source molecule constructor with explicit endpoints
    ConnectAndMergeMoleculesCommand(Document *doc,
                                   uint64_t targetMolId,
                                   uint64_t sourceMolId,
                                   const MergeEndpoint &ep1,
                                   const MergeEndpoint &ep2,
                                   BondOrder order = BondOrder::Single,
                                   BondStyle style = BondStyle::Plain,
                                   const QString &stereoLabel = QString(),
                                   QUndoCommand *parent = nullptr);

    // Backward-compatible constructor:
    ConnectAndMergeMoleculesCommand(Document *doc, uint64_t molId1, uint64_t molId2,
                                   const Bond &connectingBond, QUndoCommand *parent = nullptr);
    void undo() override;
    void redo() override;

    uint64_t createdBondId() const { return m_createdBondId; }
    uint64_t mergedMoleculeId() const { return m_molId1; }
    const QMap<uint64_t, uint64_t>& atomTranslationMap() const { return m_atomIdMap; }
    const QMap<uint64_t, uint64_t>& bondTranslationMap() const { return m_bondIdMap; }
    const MergeEndpoint& endpoint1() const { return m_ep1; }
    const MergeEndpoint& endpoint2() const { return m_ep2; }
    const Bond& actualConnectingBond() const { return m_actualConnectingBond; }

private:
    Document *m_doc{nullptr};
    uint64_t m_molId1{0}; // Target molecule (kept in document)
    uint64_t m_molId2{0}; // Source molecule (merged into m_molId1 and removed)
    MergeEndpoint m_ep1;  // Drag start endpoint
    MergeEndpoint m_ep2;  // Drag end endpoint
    BondOrder m_order{BondOrder::Single};
    BondStyle m_style{BondStyle::Plain};
    QString m_stereoLabel;

    Molecule m_savedMol1;
    Molecule m_savedMol2;

    bool m_firstRun{true};
    QMap<uint64_t, uint64_t> m_atomIdMap;
    QMap<uint64_t, uint64_t> m_bondIdMap;
    uint64_t m_createdBondId{0};
    Bond m_actualConnectingBond;
};

class ChangeAtomLabelCommand : public QUndoCommand {
public:
    ChangeAtomLabelCommand(Document *doc, uint64_t atomId, const QString &newLabel, QUndoCommand *parent = nullptr);
    void undo() override;
    void redo() override;

private:
    Document *m_doc;
    uint64_t m_atomId;
    QString m_oldElem;
    int m_oldAtomicNumber{6};
    QString m_oldCustomLabel;
    AtomLabelType m_oldLabelType{AtomLabelType::Element};
    int m_oldCharge{0};
    QString m_newLabel;
    bool m_firstRun{true};
};

class ChangeAtomChargeOrRadicalCommand : public QUndoCommand {
public:
    ChangeAtomChargeOrRadicalCommand(Document *doc, uint64_t atomId, int newCharge, RadicalType newRadical,
                                     QUndoCommand *parent = nullptr);
    void undo() override;
    void redo() override;

private:
    Document *m_doc;
    uint64_t m_atomId;
    int m_oldCharge{0};
    int m_newCharge{0};
    RadicalType m_oldRadical{RadicalType::None};
    RadicalType m_newRadical{RadicalType::None};
    bool m_firstRun{true};
};

class ChangeAtomPropertiesCommand : public QUndoCommand {
public:
    ChangeAtomPropertiesCommand(Document *doc, uint64_t atomId, int isotope, int formalCharge,
                                RadicalType radical, int lonePairs, QUndoCommand *parent = nullptr);
    void undo() override;
    void redo() override;

private:
    Document *m_doc;
    uint64_t m_atomId;
    int m_oldIsotope{0};
    int m_newIsotope{0};
    int m_oldCharge{0};
    int m_newCharge{0};
    RadicalType m_oldRadical{RadicalType::None};
    RadicalType m_newRadical{RadicalType::None};
    int m_oldLonePairs{0};
    int m_newLonePairs{0};
    bool m_firstRun{true};
};

class ChangeAtomMapCommand : public QUndoCommand {
public:
    ChangeAtomMapCommand(Document *doc, uint64_t atomId, int atomMap,
                         QUndoCommand *parent = nullptr);
    void undo() override;
    void redo() override;

private:
    Document *m_doc;
    uint64_t m_atomId;
    int m_oldAtomMap{0};
    int m_newAtomMap{0};
    bool m_firstRun{true};
};

class ChangeMoleculeCoefficientCommand : public QUndoCommand {
public:
    ChangeMoleculeCoefficientCommand(Document *doc, uint64_t moleculeId, int coefficient,
                                     QUndoCommand *parent = nullptr);
    void undo() override;
    void redo() override;

private:
    Document *m_doc;
    uint64_t m_moleculeId;
    int m_oldCoefficient{1};
    int m_newCoefficient{1};
    bool m_firstRun{true};
};

class SetMoleculeVisibilityCommand : public QUndoCommand {
public:
    SetMoleculeVisibilityCommand(Document *doc, uint64_t moleculeId, bool visible,
                                 QUndoCommand *parent = nullptr);
    void undo() override;
    void redo() override;

private:
    Document *m_doc;
    uint64_t m_moleculeId;
    bool m_oldVisible{true};
    bool m_newVisible{true};
    bool m_firstRun{true};
};

class ChangeReactionConditionsCommand : public QUndoCommand {
public:
    ChangeReactionConditionsCommand(Document *doc, uint64_t reactionId,
                                   const QString &above, const QString &below,
                                   QUndoCommand *parent = nullptr);
    void undo() override;
    void redo() override;

private:
    Document *m_doc;
    uint64_t m_reactionId;
    QString m_oldAbove;
    QString m_oldBelow;
    QString m_newAbove;
    QString m_newBelow;
};

class ExpandAbbreviationCommand : public QUndoCommand {
public:
    ExpandAbbreviationCommand(Document *doc, uint64_t atomId, QUndoCommand *parent = nullptr);
    void undo() override;
    void redo() override;

private:
    Document *m_doc;
    uint64_t m_atomId;
    uint64_t m_molId{0};
    Molecule m_savedMol;
    bool m_firstRun{true};
};

class DeleteSelectionCommand : public QUndoCommand {
public:
    DeleteSelectionCommand(Document *doc, const QList<uint64_t> &atomIds, const QList<uint64_t> &bondIds,
                           const QList<uint64_t> &graphicIds, QUndoCommand *parent = nullptr);
    void undo() override;
    void redo() override;

private:
    Document *m_doc;
    QList<uint64_t> m_atomIds;
    QList<uint64_t> m_bondIds;
    QList<uint64_t> m_graphicIds;

    // Stored objects for restoration on undo
    QList<QPair<uint64_t, Atom>> m_savedAtoms;   // molId, Atom
    QList<QPair<uint64_t, Bond>> m_savedBonds;   // molId, Bond
    QList<GraphicObject> m_savedGraphics;
};

class AddMoleculeCommand : public QUndoCommand {
public:
    AddMoleculeCommand(Document *doc, const Molecule &mol, QUndoCommand *parent = nullptr);
    void undo() override;
    void redo() override;
    uint64_t moleculeId() const { return m_mol.id(); }

private:
    Document *m_doc;
    Molecule m_mol;
};

class AddGraphicObjectCommand : public QUndoCommand {
public:
    AddGraphicObjectCommand(Document *doc, const GraphicObject &obj, QUndoCommand *parent = nullptr);
    void undo() override;
    void redo() override;
    uint64_t objectId() const { return m_obj.id(); }

private:
    Document *m_doc;
    GraphicObject m_obj;
};

class ChangeGraphicObjectCommand : public QUndoCommand {
public:
    ChangeGraphicObjectCommand(Document *doc, const GraphicObject &newObject,
                               QUndoCommand *parent = nullptr);
    void undo() override;
    void redo() override;

private:
    Document *m_doc;
    uint64_t m_objectId{0};
    GraphicObject m_oldObject;
    GraphicObject m_newObject;
    bool m_firstRun{true};
};

class TransformSelectionCommand : public QUndoCommand {
public:
    TransformSelectionCommand(Document *doc,
                              const QMap<uint64_t, QPair<QPointF, QPointF>> &atomMoves,
                              const QMap<uint64_t, QPair<GraphicObject, GraphicObject>> &graphicMoves = {},
                              const QMap<uint64_t, QPair<BondStyle, BondStyle>> &bondStyleChanges = {},
                              const QString &actionName = "Transform Selection",
                              QUndoCommand *parent = nullptr);
    void undo() override;
    void redo() override;

private:
    Document *m_doc;
    QMap<uint64_t, QPair<QPointF, QPointF>> m_atomMoves;
    QMap<uint64_t, QPair<GraphicObject, GraphicObject>> m_graphicMoves;
    QMap<uint64_t, QPair<BondStyle, BondStyle>> m_bondStyleChanges;
};

class DuplicateSelectionCommand : public QUndoCommand {
public:
    DuplicateSelectionCommand(Document *doc,
                              const QList<Molecule> &newMolecules,
                              const QList<GraphicObject> &newGraphics,
                              QUndoCommand *parent = nullptr);
    void undo() override;
    void redo() override;
    QList<uint64_t> newMoleculeIds() const { return m_addedMolIds; }
    QList<uint64_t> newGraphicIds() const { return m_addedGraphicIds; }

private:
    Document *m_doc;
    QList<Molecule> m_molecules;
    QList<GraphicObject> m_graphics;
    QList<uint64_t> m_addedMolIds;
    QList<uint64_t> m_addedGraphicIds;
};

} // namespace MolForge
