#include "Molecule.h"
#include <QJsonArray>
#include <QtMath>
#include <cmath>
#include <algorithm>

namespace MolForge {

namespace {

struct ElementData {
    double standardWeight;
    double exactMass;
    int standardValence;
};

const QHash<QString, ElementData>& getElementDataTable() {
    static const QHash<QString, ElementData> table = {
        {"H",  {1.008,    1.007825,  1}},
        {"D",  {2.014,    2.014102,  1}},
        {"He", {4.0026,   4.002602,  0}},
        {"Li", {6.94,     7.016004,  1}},
        {"Be", {9.0122,   9.012182,  2}},
        {"B",  {10.81,    11.009305, 3}},
        {"C",  {12.011,   12.000000, 4}},
        {"N",  {14.007,   14.003074, 3}},
        {"O",  {15.999,   15.994915, 2}},
        {"F",  {18.9984,  18.998403, 1}},
        {"Ne", {20.1797,  19.992440, 0}},
        {"Na", {22.9898,  22.989769, 1}},
        {"Mg", {24.305,   23.985042, 2}},
        {"Al", {26.9815,  26.981538, 3}},
        {"Si", {28.085,   27.976927, 4}},
        {"P",  {30.9738,  30.973762, 3}}, // or 5
        {"S",  {32.06,    31.972071, 2}}, // or 4, 6
        {"Cl", {35.45,    34.968853, 1}},
        {"Ar", {39.948,   39.962383, 0}},
        {"K",  {39.0983,  38.963707, 1}},
        {"Ca", {40.078,   39.962591, 2}},
        {"Br", {79.904,   78.918337, 1}},
        {"I",  {126.9045, 126.904473, 1}}
    };
    return table;
}

ElementData getElementData(const QString &sym) {
    const auto &table = getElementDataTable();
    if (table.contains(sym)) return table.value(sym);
    return {12.011, 12.000, 4}; // default fallback
}

} // namespace

Molecule::Molecule(uint64_t id, const QString &name)
    : m_id(id), m_name(name) {
}

uint64_t Molecule::addAtom(const Atom &atom) {
    uint64_t id = atom.id();
    if (id == 0) {
        while (m_atoms.contains(m_nextAtomId)) m_nextAtomId++;
        id = m_nextAtomId++;
    } else if (id >= m_nextAtomId) {
        m_nextAtomId = id + 1;
    }
    Atom copy = atom;
    copy.setId(id);
    m_atoms.insert(id, copy);
    return id;
}

void Molecule::removeAtom(uint64_t atomId) {
    if (!m_atoms.contains(atomId)) return;
    // Remove all attached bonds
    const auto bIds = connectedBonds(atomId);
    for (uint64_t bId : bIds) {
        m_bonds.remove(bId);
    }
    m_atoms.remove(atomId);
}

Atom* Molecule::atom(uint64_t atomId) {
    auto it = m_atoms.find(atomId);
    return (it != m_atoms.end()) ? &it.value() : nullptr;
}

const Atom* Molecule::atom(uint64_t atomId) const {
    auto it = m_atoms.find(atomId);
    return (it != m_atoms.end()) ? &it.value() : nullptr;
}

uint64_t Molecule::addBond(const Bond &bond) {
    uint64_t id = bond.id();
    if (id == 0) {
        while (m_bonds.contains(m_nextBondId)) m_nextBondId++;
        id = m_nextBondId++;
    } else if (id >= m_nextBondId) {
        m_nextBondId = id + 1;
    }
    Bond copy = bond;
    copy.setId(id);
    m_bonds.insert(id, copy);
    return id;
}

void Molecule::removeBond(uint64_t bondId) {
    m_bonds.remove(bondId);
}

Bond* Molecule::bond(uint64_t bondId) {
    auto it = m_bonds.find(bondId);
    return (it != m_bonds.end()) ? &it.value() : nullptr;
}

const Bond* Molecule::bond(uint64_t bondId) const {
    auto it = m_bonds.find(bondId);
    return (it != m_bonds.end()) ? &it.value() : nullptr;
}

QList<uint64_t> Molecule::connectedBonds(uint64_t atomId) const {
    QList<uint64_t> result;
    for (auto it = m_bonds.begin(); it != m_bonds.end(); ++it) {
        if (it.value().connects(atomId)) {
            result.append(it.key());
        }
    }
    return result;
}

QList<uint64_t> Molecule::neighborAtoms(uint64_t atomId) const {
    QList<uint64_t> result;
    for (auto it = m_bonds.begin(); it != m_bonds.end(); ++it) {
        if (it.value().connects(atomId)) {
            result.append(it.value().otherAtom(atomId));
        }
    }
    return result;
}

Bond* Molecule::findBondBetween(uint64_t a1, uint64_t a2) {
    for (auto it = m_bonds.begin(); it != m_bonds.end(); ++it) {
        if ((it.value().atom1Id() == a1 && it.value().atom2Id() == a2) ||
            (it.value().atom1Id() == a2 && it.value().atom2Id() == a1)) {
            return &it.value();
        }
    }
    return nullptr;
}

const Bond* Molecule::findBondBetween(uint64_t a1, uint64_t a2) const {
    for (auto it = m_bonds.begin(); it != m_bonds.end(); ++it) {
        if ((it.value().atom1Id() == a1 && it.value().atom2Id() == a2) ||
            (it.value().atom1Id() == a2 && it.value().atom2Id() == a1)) {
            return &it.value();
        }
    }
    return nullptr;
}

void Molecule::clear() {
    m_atoms.clear();
    m_bonds.clear();
    m_nextAtomId = 1;
    m_nextBondId = 1;
}

QRectF Molecule::boundingRect() const {
    if (m_atoms.isEmpty()) return QRectF();
    double minX = 1e9, maxX = -1e9, minY = 1e9, maxY = -1e9;
    for (const auto &atom : m_atoms) {
        minX = std::min(minX, atom.position().x());
        maxX = std::max(maxX, atom.position().x());
        minY = std::min(minY, atom.position().y());
        maxY = std::max(maxY, atom.position().y());
    }
    return QRectF(QPointF(minX, minY), QPointF(maxX, maxY));
}

QPointF Molecule::center() const {
    if (m_atoms.isEmpty()) return QPointF(0, 0);
    QPointF sum(0, 0);
    for (const auto &atom : m_atoms) {
        sum += atom.position();
    }
    return sum / static_cast<double>(m_atoms.size());
}

void Molecule::translate(const QPointF &delta) {
    for (auto &atom : m_atoms) {
        atom.setPosition(atom.position() + delta);
    }
}

void Molecule::rotate(double angleDegrees, const QPointF &center) {
    double rad = qDegreesToRadians(angleDegrees);
    double cosA = std::cos(rad);
    double sinA = std::sin(rad);

    for (auto &atom : m_atoms) {
        QPointF p = atom.position() - center;
        QPointF rotated(p.x() * cosA - p.y() * sinA, p.x() * sinA + p.y() * cosA);
        atom.setPosition(rotated + center);
    }
}

void Molecule::scale(double factor, const QPointF &center) {
    for (auto &atom : m_atoms) {
        QPointF p = atom.position() - center;
        atom.setPosition(p * factor + center);
    }
}

void Molecule::flipHorizontal(double axisX) {
    for (auto &atom : m_atoms) {
        QPointF p = atom.position();
        p.setX(2.0 * axisX - p.x());
        atom.setPosition(p);
    }
}

void Molecule::flipVertical(double axisY) {
    for (auto &atom : m_atoms) {
        QPointF p = atom.position();
        p.setY(2.0 * axisY - p.y());
        atom.setPosition(p);
    }
}

int Molecule::atomValence(uint64_t atomId) const {
    double v = 0.0;
    for (auto it = m_bonds.begin(); it != m_bonds.end(); ++it) {
        if (it.value().connects(atomId)) {
            if (it.value().order() == BondOrder::Aromatic) {
                v += 1.5;
            } else if (it.value().order() == BondOrder::Double) {
                v += 2.0;
            } else if (it.value().order() == BondOrder::Triple) {
                v += 3.0;
            } else if (it.value().order() == BondOrder::Quadruple) {
                v += 4.0;
            } else {
                v += 1.0;
            }
        }
    }
    return static_cast<int>(std::round(v));
}

int Molecule::implicitHydrogens(uint64_t atomId) const {
    const Atom *at = atom(atomId);
    if (!at) return 0;
    if (at->element() == "H") return 0;
    if (at->labelType() != AtomLabelType::Element || !at->customLabel().isEmpty()) return 0;

    int explicitVal = atomValence(atomId);
    int charge = at->formalCharge();
    const QString sym = at->element();

    // Standard expected valence rules
    int targetValence = 0;
    if (sym == "C") {
        targetValence = 4 - std::abs(charge);
    } else if (sym == "N") {
        targetValence = (charge > 0) ? 4 : (charge < 0 ? 2 : 3);
    } else if (sym == "O") {
        targetValence = (charge > 0) ? 3 : (charge < 0 ? 1 : 2);
    } else if (sym == "F" || sym == "Cl" || sym == "Br" || sym == "I") {
        targetValence = (charge == 0) ? 1 : 0;
    } else if (sym == "P") {
        targetValence = (explicitVal > 3) ? 5 : 3;
    } else if (sym == "S") {
        if (explicitVal > 4) targetValence = 6;
        else if (explicitVal > 2) targetValence = 4;
        else targetValence = (charge < 0 ? 1 : 2);
    } else if (sym == "B") {
        targetValence = (charge < 0) ? 4 : 3;
    } else {
        auto ed = getElementData(sym);
        targetValence = ed.standardValence;
    }

    int hCount = targetValence - explicitVal;
    return std::max(0, hCount);
}

QString Molecule::formula() const {
    if (m_atoms.isEmpty()) return "";

    QMap<QString, int> counts;
    for (const auto &atom : m_atoms) {
        counts[atom.element()]++;
        int implH = implicitHydrogens(atom.id());
        if (implH > 0) {
            counts["H"] += implH;
        }
    }

    // Hill system: C first, then H, then others alphabetical
    QString res;
    if (counts.contains("C")) {
        res += "C";
        int cCount = counts.take("C");
        if (cCount > 1) res += QString::number(cCount);

        if (counts.contains("H")) {
            res += "H";
            int hCount = counts.take("H");
            if (hCount > 1) res += QString::number(hCount);
        }
    }

    QStringList remaining = counts.keys();
    remaining.sort();
    for (const auto &elem : remaining) {
        res += elem;
        int count = counts[elem];
        if (count > 1) res += QString::number(count);
    }

    return res;
}

double Molecule::molecularWeight() const {
    double total = 0.0;
    for (const auto &atom : m_atoms) {
        total += atom.isotope() > 0 ? atom.isotope() : getElementData(atom.element()).standardWeight;
        int h = implicitHydrogens(atom.id());
        total += h * getElementData("H").standardWeight;
    }
    return total;
}

double Molecule::exactMass() const {
    double total = 0.0;
    for (const auto &atom : m_atoms) {
        total += atom.isotope() > 0 ? atom.isotope() : getElementData(atom.element()).exactMass;
        int h = implicitHydrogens(atom.id());
        total += h * getElementData("H").exactMass;
    }
    return total;
}

QMap<QString, double> Molecule::elementalComposition() const {
    QMap<QString, double> masses;
    double totalWeight = 0.0;

    for (const auto &atom : m_atoms) {
        double w = atom.isotope() > 0 ? atom.isotope() : getElementData(atom.element()).standardWeight;
        masses[atom.element()] += w;
        totalWeight += w;

        int h = implicitHydrogens(atom.id());
        if (h > 0) {
            double hw = h * getElementData("H").standardWeight;
            masses["H"] += hw;
            totalWeight += hw;
        }
    }

    QMap<QString, double> percentages;
    if (totalWeight > 0.0) {
        for (auto it = masses.begin(); it != masses.end(); ++it) {
            percentages[it.key()] = (it.value() / totalWeight) * 100.0;
        }
    }
    return percentages;
}

QList<QList<uint64_t>> Molecule::findRings() const {
    // Basic cycle finder for Smallest Set of Smallest Rings (SSSR)
    QList<QList<uint64_t>> rings;
    QSet<uint64_t> visited;

    std::function<void(uint64_t, uint64_t, QList<uint64_t>&)> dfs =
        [&](uint64_t current, uint64_t parent, QList<uint64_t> &path) {
            path.append(current);
            visited.insert(current);

            for (uint64_t neighbor : neighborAtoms(current)) {
                if (neighbor == parent) continue;

                int idx = path.indexOf(neighbor);
                if (idx != -1) {
                    // Cycle detected!
                    QList<uint64_t> cycle;
                    for (int i = idx; i < path.size(); ++i) {
                        cycle.append(path[i]);
                    }
                    if (cycle.size() >= 3 && cycle.size() <= 8) {
                        // Normalize cycle order to avoid duplicates
                        auto sorted = cycle;
                        std::sort(sorted.begin(), sorted.end());
                        bool alreadyHas = false;
                        for (const auto &r : rings) {
                            auto rSorted = r;
                            std::sort(rSorted.begin(), rSorted.end());
                            if (sorted == rSorted) {
                                alreadyHas = true;
                                break;
                            }
                        }
                        if (!alreadyHas) {
                            rings.append(cycle);
                        }
                    }
                } else if (!visited.contains(neighbor)) {
                    dfs(neighbor, current, path);
                }
            }
            path.removeLast();
        };

    for (auto it = m_atoms.begin(); it != m_atoms.end(); ++it) {
        visited.clear();
        QList<uint64_t> path;
        dfs(it.key(), 0, path);
    }
    return rings;
}

QList<QString> Molecule::validateValences() const {
    QList<QString> warnings;
    for (const auto &atom : m_atoms) {
        int v = atomValence(atom.id());
        int charge = atom.formalCharge();
        const QString sym = atom.element();

        if (sym == "C" && (v + std::abs(charge) > 4)) {
            warnings.append(QString("Carbon atom #%1 has valence %2 (exceeds octet)").arg(atom.id()).arg(v));
        } else if (sym == "O" && (v > 3 || (v > 2 && charge <= 0))) {
            warnings.append(QString("Oxygen atom #%1 has unusual valence %2").arg(atom.id()).arg(v));
        } else if (sym == "N" && (v > 4 || (v > 3 && charge <= 0))) {
            warnings.append(QString("Nitrogen atom #%1 has unusual valence %2").arg(atom.id()).arg(v));
        } else if ((sym == "F" || sym == "Cl" || sym == "Br" || sym == "I") && v > 1) {
            warnings.append(QString("Halogen atom %1 #%2 has unexpected hypervalent bonding (%3)").arg(sym).arg(atom.id()).arg(v));
        }
    }
    return warnings;
}

bool Molecule::hasValenceViolation(uint64_t atomId) const {
    const Atom *at = atom(atomId);
    if (!at) return false;
    int v = atomValence(atomId);
    int charge = at->formalCharge();
    const QString sym = at->element();

    if (sym == "C" && (v + std::abs(charge) > 4)) return true;
    if (sym == "O" && (v > 3 || (v > 2 && charge <= 0))) return true;
    if (sym == "N" && (v > 4 || (v > 3 && charge <= 0))) return true;
    if ((sym == "F" || sym == "Cl" || sym == "Br" || sym == "I") && v > 1) return true;
    if (sym == "H" && v > 1) return true;
    return false;
}

QList<Molecule> Molecule::splitConnectedComponents() const {
    QList<Molecule> components;
    QSet<uint64_t> unvisited;
    for (auto it = m_atoms.begin(); it != m_atoms.end(); ++it) {
        unvisited.insert(it.key());
    }

    uint64_t compId = 1;
    while (!unvisited.isEmpty()) {
        uint64_t start = *unvisited.begin();
        Molecule comp(compId++, m_name);
        comp.setVisible(m_visible);
        comp.setStoichiometricCoefficient(m_stoichiometricCoefficient);

        QList<uint64_t> queue{start};
        unvisited.remove(start);

        while (!queue.isEmpty()) {
            uint64_t current = queue.takeFirst();
            comp.addAtom(*atom(current));

            for (uint64_t bId : connectedBonds(current)) {
                const Bond *b = bond(bId);
                if (b && !comp.hasBond(bId)) {
                    comp.addBond(*b);
                }
            }

            for (uint64_t neighbor : neighborAtoms(current)) {
                if (unvisited.contains(neighbor)) {
                    unvisited.remove(neighbor);
                    queue.append(neighbor);
                }
            }
        }
        components.append(comp);
    }
    return components;
}

QJsonObject Molecule::toJson() const {
    QJsonObject obj;
    obj["id"] = static_cast<qint64>(m_id);
    obj["name"] = m_name;
    if (!m_visible) obj["visible"] = false;
    if (m_stoichiometricCoefficient != 1) {
        obj["stoichiometricCoefficient"] = m_stoichiometricCoefficient;
    }

    QJsonArray atomArr;
    for (const auto &atom : m_atoms) {
        atomArr.append(atom.toJson());
    }
    obj["atoms"] = atomArr;

    QJsonArray bondArr;
    for (const auto &bond : m_bonds) {
        bondArr.append(bond.toJson());
    }
    obj["bonds"] = bondArr;

    return obj;
}

Molecule Molecule::fromJson(const QJsonObject &json) {
    Molecule mol(static_cast<uint64_t>(json["id"].toInteger(0)), json["name"].toString());
    mol.setVisible(json["visible"].toBool(true));
    mol.setStoichiometricCoefficient(json["stoichiometricCoefficient"].toInt(1));
    const QJsonArray atomArr = json["atoms"].toArray();
    for (const auto &v : atomArr) {
        mol.addAtom(Atom::fromJson(v.toObject()));
    }
    const QJsonArray bondArr = json["bonds"].toArray();
    for (const auto &v : bondArr) {
        mol.addBond(Bond::fromJson(v.toObject()));
    }
    return mol;
}

} // namespace MolForge
