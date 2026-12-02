#include "chemistry/StereoEngine.h"
#include <cmath>
#include <algorithm>

namespace MolForge {

StereoEngine& StereoEngine::instance() {
    static StereoEngine eng;
    return eng;
}

void StereoEngine::clearStereoLabels(Molecule &mol) {
    for (uint64_t aId : mol.atoms().keys()) {
        Atom *at = mol.atom(aId);
        if (at) at->setStereoLabel("");
    }
    for (uint64_t bId : mol.bonds().keys()) {
        Bond *b = mol.bond(bId);
        if (b) b->setStereoLabel("");
    }
}

void StereoEngine::assignStereoLabels(Molecule &mol) {
    auto res = analyzeStereochemistry(mol);
    clearStereoLabels(mol);

    for (const auto &c : res.chiralCenters) {
        Atom *at = mol.atom(c.atomId);
        if (at) {
            at->setStereoLabel(QString("(%1)").arg(c.cipCode));
        }
    }

    for (const auto &sb : res.stereogenicBonds) {
        Bond *b = mol.bond(sb.bondId);
        if (b) {
            b->setStereoLabel(QString("(%1)").arg(sb.cipCode));
        }
    }
}

StereoAnalysisResult StereoEngine::analyzeStereochemistry(const Molecule &mol) {
    StereoAnalysisResult res;
    analyzeNative(mol, res);

    res.chiralCenterCount = res.chiralCenters.size();
    res.stereogenicBondCount = res.stereogenicBonds.size();
    res.summaryText = QString("Found %1 chiral center(s) and %2 stereogenic bond(s)")
                          .arg(res.chiralCenterCount).arg(res.stereogenicBondCount);
    return res;
}

int StereoEngine::compareCipPriority(const Molecule &mol, uint64_t centerId, uint64_t atomA, uint64_t atomB) {
    const Atom *atA = mol.atom(atomA);
    const Atom *atB = mol.atom(atomB);
    if (!atA || !atB) return 0;

    // Rule 1: Higher atomic number precedes lower
    if (atA->atomicNumber() != atB->atomicNumber()) {
        return atA->atomicNumber() > atB->atomicNumber() ? 1 : -1;
    }

    // Rule 2: Higher isotope mass precedes lower
    if (atA->isotope() != atB->isotope()) {
        return atA->isotope() > atB->isotope() ? 1 : -1;
    }

    // Rule 3: Compare atoms attached to atomA and atomB (sphere 1)
    auto bondsA = mol.connectedBonds(atomA);
    auto bondsB = mol.connectedBonds(atomB);

    QList<int> neighborsA, neighborsB;
    for (uint64_t bId : bondsA) {
        const Bond *b = mol.bond(bId);
        if (!b) continue;
        uint64_t other = b->otherAtom(atomA);
        if (other == centerId) continue;
        const Atom *nbr = mol.atom(other);
        if (nbr) {
            int mult = (b->order() == BondOrder::Double) ? 2 : (b->order() == BondOrder::Triple ? 3 : 1);
            for (int k = 0; k < mult; ++k) neighborsA.append(nbr->atomicNumber());
        }
    }
    for (uint64_t bId : bondsB) {
        const Bond *b = mol.bond(bId);
        if (!b) continue;
        uint64_t other = b->otherAtom(atomB);
        if (other == centerId) continue;
        const Atom *nbr = mol.atom(other);
        if (nbr) {
            int mult = (b->order() == BondOrder::Double) ? 2 : (b->order() == BondOrder::Triple ? 3 : 1);
            for (int k = 0; k < mult; ++k) neighborsB.append(nbr->atomicNumber());
        }
    }

    std::sort(neighborsA.begin(), neighborsA.end(), std::greater<int>());
    std::sort(neighborsB.begin(), neighborsB.end(), std::greater<int>());

    int count = std::min(neighborsA.size(), neighborsB.size());
    for (int i = 0; i < count; ++i) {
        if (neighborsA[i] != neighborsB[i]) {
            return neighborsA[i] > neighborsB[i] ? 1 : -1;
        }
    }

    return neighborsA.size() > neighborsB.size() ? 1 : (neighborsA.size() < neighborsB.size() ? -1 : 0);
}

void StereoEngine::analyzeNative(const Molecule &mol, StereoAnalysisResult &res) {
    // 1. Analyze chiral centers (tetrahedral carbons with 4 substituents or 3 + 1 implicit H)
    for (const auto &at : mol.atoms()) {
        if (at.element() != "C" && at.element() != "Si" && at.element() != "N" && at.element() != "P") continue;

        auto connectedBonds = mol.connectedBonds(at.id());
        if (connectedBonds.size() < 3 || connectedBonds.size() > 4) continue;

        // Check if there is any stereochemical bond (Wedge or HashedWedge)
        bool hasStereoBond = false;
        uint64_t wedgeOrHashedAtom = 0;
        bool isWedge = false;

        QList<uint64_t> neighborIds;
        for (uint64_t bId : connectedBonds) {
            const Bond *b = mol.bond(bId);
            if (!b) continue;
            uint64_t nId = b->otherAtom(at.id());
            neighborIds.append(nId);
            if (b->style() == BondStyle::Wedge) {
                hasStereoBond = true;
                isWedge = true;
                wedgeOrHashedAtom = nId;
            } else if (b->style() == BondStyle::HashedWedge || b->style() == BondStyle::Hashed) {
                hasStereoBond = true;
                isWedge = false;
                wedgeOrHashedAtom = nId;
            }
        }

        const QString storedConfiguration = at.stereoConfiguration().toUpper();
        if (storedConfiguration == "R" || storedConfiguration == "S") {
            StereoCenter sc;
            sc.atomId = at.id();
            sc.cipCode = storedConfiguration;
            sc.description = QString("CIP configuration from stereochemical input: (%1)").arg(storedConfiguration);
            sc.neighborPriorities = mol.neighborAtoms(at.id());
            res.chiralCenters.append(sc);
            continue;
        }
        if (!hasStereoBond) {
            continue;
        }

        // Sort neighbors by CIP priority (highest priority = 1st)
        std::sort(neighborIds.begin(), neighborIds.end(), [this, &mol, at](uint64_t a, uint64_t b) {
            return compareCipPriority(mol, at.id(), a, b) > 0;
        });
        bool distinctSubstituents = true;
        for (int i = 1; i < neighborIds.size(); ++i) {
            if (compareCipPriority(mol, at.id(), neighborIds[i - 1], neighborIds[i]) == 0) {
                distinctSubstituents = false;
                break;
            }
        }
        if (!distinctSubstituents) continue;

        // Determine 2D orientation: 1 -> 2 -> 3
        if (neighborIds.size() >= 3) {
            const Atom *n1 = mol.atom(neighborIds[0]);
            const Atom *n2 = mol.atom(neighborIds[1]);
            const Atom *n3 = mol.atom(neighborIds[2]);

            if (n1 && n2 && n3) {
                QPointF v1 = n1->position() - at.position();
                QPointF v2 = n2->position() - at.position();
                QPointF v3 = n3->position() - at.position();

                // 2D cross product to determine clockwise vs counter-clockwise
                double cross = (v2.x() - v1.x()) * (v3.y() - v1.y()) - (v2.y() - v1.y()) * (v3.x() - v1.x());
                bool isClockwise = (cross < 0.0);

                QString cip = isClockwise ? "R" : "S";

                // If lowest priority group is coming forward (Wedge), invert configuration
                if (hasStereoBond && isWedge && wedgeOrHashedAtom == neighborIds.last()) {
                    cip = (cip == "R") ? "S" : "R";
                }

                StereoCenter sc;
                sc.atomId = at.id();
                sc.cipCode = cip;
                sc.description = QString("CIP chiral center: %1 configuration").arg(cip);
                sc.neighborPriorities = neighborIds;
                res.chiralCenters.append(sc);
            }
        }
    }

    // 2. Analyze stereogenic double bonds (E/Z)
    // Small and medium rings (<= 7 atoms) cannot form E/Z diastereomers
    auto rings = mol.findRings();
    QSet<uint64_t> smallRingBondIds;
    for (const auto &ring : rings) {
        if (ring.size() <= 7) {
            for (int i = 0; i < ring.size(); ++i) {
                uint64_t a1 = ring[i];
                uint64_t a2 = ring[(i + 1) % ring.size()];
                for (auto it = mol.bonds().begin(); it != mol.bonds().end(); ++it) {
                    if (it.value().connects(a1) && it.value().connects(a2)) {
                        smallRingBondIds.insert(it.key());
                    }
                }
            }
        }
    }

    for (const auto &b : mol.bonds()) {
        if (b.order() != BondOrder::Double) continue;
        if (smallRingBondIds.contains(b.id())) continue; // Exclude ring double bonds

        if (b.stereo() == BondStereo::E) {
            StereoBond sb;
            sb.bondId = b.id();
            sb.cipCode = "E";
            sb.description = "Alkene stereochemistry: (E) - Entgegen (trans)";
            res.stereogenicBonds.append(sb);
            continue;
        } else if (b.stereo() == BondStereo::Z) {
            StereoBond sb;
            sb.bondId = b.id();
            sb.cipCode = "Z";
            sb.description = "Alkene stereochemistry: (Z) - Zusammen (cis)";
            res.stereogenicBonds.append(sb);
            continue;
        }

        const Atom *a1 = mol.atom(b.atom1Id());
        const Atom *a2 = mol.atom(b.atom2Id());
        if (!a1 || !a2) continue;

        auto bonds1 = mol.connectedBonds(a1->id());
        auto bonds2 = mol.connectedBonds(a2->id());

        QList<uint64_t> nbrs1, nbrs2;
        for (uint64_t bid : bonds1) {
            if (bid != b.id()) {
                const Bond *b1 = mol.bond(bid);
                if (b1) nbrs1.append(b1->otherAtom(a1->id()));
            }
        }
        for (uint64_t bid : bonds2) {
            if (bid != b.id()) {
                const Bond *b2 = mol.bond(bid);
                if (b2) nbrs2.append(b2->otherAtom(a2->id()));
            }
        }

        if (nbrs1.isEmpty() || nbrs2.isEmpty()) continue;
        if ((nbrs1.size() == 2 &&
             compareCipPriority(mol, a1->id(), nbrs1[0], nbrs1[1]) == 0) ||
            (nbrs2.size() == 2 &&
             compareCipPriority(mol, a2->id(), nbrs2[0], nbrs2[1]) == 0)) {
            continue;
        }

        // Pick highest priority neighbor on each end
        std::sort(nbrs1.begin(), nbrs1.end(), [this, &mol, a1](uint64_t x, uint64_t y) {
            return compareCipPriority(mol, a1->id(), x, y) > 0;
        });
        std::sort(nbrs2.begin(), nbrs2.end(), [this, &mol, a2](uint64_t x, uint64_t y) {
            return compareCipPriority(mol, a2->id(), x, y) > 0;
        });

        const Atom *top1 = mol.atom(nbrs1.first());
        const Atom *top2 = mol.atom(nbrs2.first());

        if (top1 && top2) {
            QPointF bondVec = a2->position() - a1->position();
            QPointF v1 = top1->position() - a1->position();
            QPointF v2 = top2->position() - a2->position();

            // Normal to bond line
            QPointF n(-bondVec.y(), bondVec.x());
            double dot1 = v1.x() * n.x() + v1.y() * n.y();
            double dot2 = v2.x() * n.x() + v2.y() * n.y();

            bool sameSide = (dot1 * dot2 > 0);
            QString cip = sameSide ? "Z" : "E";

            StereoBond sb;
            sb.bondId = b.id();
            sb.cipCode = cip;
            sb.description = QString("Double bond stereochemistry: (%1) - %2")
                                 .arg(cip).arg(cip == "E" ? "Entgegen (opposite)" : "Zusammen (together)");
            res.stereogenicBonds.append(sb);
        }
    }
}

} // namespace MolForge
