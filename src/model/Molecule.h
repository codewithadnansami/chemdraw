#pragma once

#include "Atom.h"
#include "Bond.h"
#include <QMap>
#include <QList>
#include <QRectF>
#include <QString>
#include <QJsonObject>
#include <QtGlobal>

namespace MolForge {

class Molecule {
public:
    explicit Molecule(uint64_t id = 0, const QString &name = "");

    uint64_t id() const { return m_id; }
    void setId(uint64_t id) { m_id = id; }

    QString name() const { return m_name; }
    void setName(const QString &name) { m_name = name; }

    int stoichiometricCoefficient() const { return m_stoichiometricCoefficient; }
    void setStoichiometricCoefficient(int coefficient) {
        m_stoichiometricCoefficient = qBound(1, coefficient, 999);
    }
    bool isVisible() const { return m_visible; }
    void setVisible(bool visible) { m_visible = visible; }

    // Atom management
    uint64_t addAtom(const Atom &atom);
    void removeAtom(uint64_t atomId);
    bool hasAtom(uint64_t atomId) const { return m_atoms.contains(atomId); }
    Atom* atom(uint64_t atomId);
    const Atom* atom(uint64_t atomId) const;
    const QMap<uint64_t, Atom>& atoms() const { return m_atoms; }
    int atomCount() const { return m_atoms.size(); }

    // Bond management
    uint64_t addBond(const Bond &bond);
    void removeBond(uint64_t bondId);
    bool hasBond(uint64_t bondId) const { return m_bonds.contains(bondId); }
    Bond* bond(uint64_t bondId);
    const Bond* bond(uint64_t bondId) const;
    const QMap<uint64_t, Bond>& bonds() const { return m_bonds; }
    int bondCount() const { return m_bonds.size(); }

    // Graph queries
    QList<uint64_t> connectedBonds(uint64_t atomId) const;
    QList<uint64_t> neighborAtoms(uint64_t atomId) const;
    Bond* findBondBetween(uint64_t a1, uint64_t a2);
    const Bond* findBondBetween(uint64_t a1, uint64_t a2) const;

    void clear();
    bool isEmpty() const { return m_atoms.isEmpty(); }

    // Geometry
    QRectF boundingRect() const;
    QPointF center() const;
    void translate(const QPointF &delta);
    void rotate(double angleDegrees, const QPointF &center);
    void scale(double factor, const QPointF &center);
    void flipHorizontal(double axisX);
    void flipVertical(double axisY);

    // Chemistry
    int atomValence(uint64_t atomId) const;
    int implicitHydrogens(uint64_t atomId) const;
    QString formula() const;
    double molecularWeight() const;
    double exactMass() const;
    QMap<QString, double> elementalComposition() const;
    QList<QList<uint64_t>> findRings() const;
    QList<QString> validateValences() const;
    bool hasValenceViolation(uint64_t atomId) const;

    // Connected components (separate molecules if disconnected)
    QList<Molecule> splitConnectedComponents() const;

    // Serialization
    QJsonObject toJson() const;
    static Molecule fromJson(const QJsonObject &json);

private:
    uint64_t m_id{0};
    QString m_name;
    int m_stoichiometricCoefficient{1};
    bool m_visible{true};
    QMap<uint64_t, Atom> m_atoms;
    QMap<uint64_t, Bond> m_bonds;
    uint64_t m_nextAtomId{1};
    uint64_t m_nextBondId{1};
};

} // namespace MolForge
