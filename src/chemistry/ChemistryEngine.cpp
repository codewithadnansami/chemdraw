#include "ChemistryEngine.h"
#include <QtMath>
#include <cmath>
#include <QQueue>
#include <QSet>
#include <QDebug>
#include <random>
#include <exception>

#ifdef MOLFORGE_WITH_RDKIT
#include <GraphMol/GraphMol.h>
#include <GraphMol/RWMol.h>
#include <GraphMol/Atom.h>
#include <GraphMol/Bond.h>
#include <GraphMol/MolOps.h>
#include <GraphMol/SmilesParse/SmilesParse.h>
#include <GraphMol/SmilesParse/SmilesWrite.h>
#include <GraphMol/Depictor/RDDepictor.h>
#include <GraphMol/DistGeomHelpers/Embedder.h>
#include <GraphMol/Substruct/SubstructMatch.h>
#include <GraphMol/inchi.h>
#endif

namespace MolForge {

ChemistryEngine& ChemistryEngine::instance() {
    static ChemistryEngine eng;
    return eng;
}

QMap<QString, int> ReactionBalanceResult::atomImbalance() const {
    QMap<QString, int> imbalance = productAtoms;
    for (auto it = reactantAtoms.cbegin(); it != reactantAtoms.cend(); ++it) {
        imbalance[it.key()] -= it.value();
    }
    for (auto it = imbalance.begin(); it != imbalance.end();) {
        if (it.value() == 0) it = imbalance.erase(it);
        else ++it;
    }
    return imbalance;
}

bool ReactionBalanceResult::isBalanced() const {
    return atomImbalance().isEmpty() && reactantCharge == productCharge;
}

bool ChemistryEngine::isRDKitEnabled() const {
#ifdef MOLFORGE_WITH_RDKIT
    return true;
#else
    return false;
#endif
}

ReactionBalanceResult ChemistryEngine::analyzeReactionBalance(
    const QList<Molecule> &reactants, const QList<Molecule> &products) const {
    ReactionBalanceResult result;
    const auto accumulate = [](const QList<Molecule> &molecules,
                               QMap<QString, int> &atomCounts, int &charge) {
        for (const Molecule &molecule : molecules) {
            const int coefficient = molecule.stoichiometricCoefficient();
            for (const Atom &atom : molecule.atoms()) {
                if (atom.labelType() != AtomLabelType::Element || atom.atomicNumber() <= 0) continue;
                atomCounts[atom.element()] += coefficient;
                atomCounts["H"] += coefficient * molecule.implicitHydrogens(atom.id());
                charge += coefficient * atom.formalCharge();
            }
        }
    };
    accumulate(reactants, result.reactantAtoms, result.reactantCharge);
    accumulate(products, result.productAtoms, result.productCharge);
    return result;
}

QList<QString> ChemistryEngine::checkStructure(const Molecule &mol) {
    QList<QString> diagnostics = mol.validateValences();

#ifdef MOLFORGE_WITH_RDKIT
    try {
        RDKit::RWMol rdMol;
        QHash<uint64_t, unsigned int> idToIdx;

        for (const auto &at : mol.atoms()) {
            auto *rdAtom = new RDKit::Atom(at.atomicNumber());
            rdAtom->setFormalCharge(at.formalCharge());
            unsigned int idx = rdMol.addAtom(rdAtom, true, true);
            idToIdx[at.id()] = idx;
        }

        for (const auto &b : mol.bonds()) {
            if (!idToIdx.contains(b.atom1Id()) || !idToIdx.contains(b.atom2Id())) continue;
            unsigned int i1 = idToIdx[b.atom1Id()];
            unsigned int i2 = idToIdx[b.atom2Id()];
            RDKit::Bond::BondType bt = RDKit::Bond::SINGLE;
            if (b.order() == BondOrder::Double) bt = RDKit::Bond::DOUBLE;
            else if (b.order() == BondOrder::Triple) bt = RDKit::Bond::TRIPLE;
            else if (b.order() == BondOrder::Aromatic) bt = RDKit::Bond::AROMATIC;
            rdMol.addBond(i1, i2, bt);
        }

        RDKit::MolOps::sanitizeMol(rdMol);
    } catch (const std::exception &e) {
        diagnostics.append(QString("RDKit validation note: %1").arg(e.what()));
    }
#endif

    return diagnostics;
}

QString ChemistryEngine::toSMILES(const Molecule &mol) {
    if (mol.isEmpty()) return "";

#ifdef MOLFORGE_WITH_RDKIT
    try {
        RDKit::RWMol rdMol;
        QHash<uint64_t, unsigned int> idToIdx;

        for (const auto &at : mol.atoms()) {
            auto *rdAtom = new RDKit::Atom(at.atomicNumber());
            rdAtom->setFormalCharge(at.formalCharge());
            if (at.atomMap() > 0) rdAtom->setAtomMapNum(static_cast<unsigned int>(at.atomMap()));
            unsigned int idx = rdMol.addAtom(rdAtom, true, true);
            idToIdx[at.id()] = idx;
        }

        for (const auto &b : mol.bonds()) {
            if (!idToIdx.contains(b.atom1Id()) || !idToIdx.contains(b.atom2Id())) continue;
            unsigned int i1 = idToIdx[b.atom1Id()];
            unsigned int i2 = idToIdx[b.atom2Id()];
            RDKit::Bond::BondType bt = RDKit::Bond::SINGLE;
            if (b.order() == BondOrder::Double) bt = RDKit::Bond::DOUBLE;
            else if (b.order() == BondOrder::Triple) bt = RDKit::Bond::TRIPLE;
            else if (b.order() == BondOrder::Aromatic) bt = RDKit::Bond::AROMATIC;
            rdMol.addBond(i1, i2, bt);
        }

        try {
            RDKit::MolOps::sanitizeMol(rdMol);
        } catch (...) {
            // Unsanitized structures can still generate partial SMILES
        }

        std::string smi = RDKit::MolToSmiles(rdMol);
        if (!smi.empty()) return QString::fromStdString(smi);
    } catch (...) {
    }
#endif

    return nativeToSMILES(mol);
}

Molecule ChemistryEngine::fromSMILES(const QString &smiles) {
    if (smiles.trimmed().isEmpty()) return Molecule();

#ifdef MOLFORGE_WITH_RDKIT
    try {
        std::unique_ptr<RDKit::RWMol> rdMol(RDKit::SmilesToMol(smiles.toStdString()));
        if (rdMol) {
            RDKit::MolOps::assignStereochemistry(*rdMol, true, true, true);
            RDDepict::compute2DCoords(*rdMol);
            try {
                RDKit::MolOps::Kekulize(*rdMol, true);
            } catch (...) {}
            Molecule outMol(0, smiles);
            const auto &conf = rdMol->getConformer();

            for (unsigned int i = 0; i < rdMol->getNumAtoms(); ++i) {
                const auto *at = rdMol->getAtomWithIdx(i);
                const auto &pos = conf.getAtomPos(i);
                Atom forgeAtom(i + 1, QString::fromStdString(at->getSymbol()),
                               QPointF(pos.x * 40.0, -pos.y * 40.0));
                forgeAtom.setFormalCharge(at->getFormalCharge());
                if (at->getAtomMapNum() > 0) {
                    forgeAtom.setAtomMap(static_cast<int>(at->getAtomMapNum()));
                }
                std::string cipCode;
                if (at->getPropIfPresent(RDKit::common_properties::_CIPCode, cipCode)) {
                    forgeAtom.setStereoConfiguration(QString::fromStdString(cipCode));
                }
                outMol.addAtom(forgeAtom);
            }

            uint64_t bId = 1;
            for (unsigned int i = 0; i < rdMol->getNumBonds(); ++i) {
                const auto *b = rdMol->getBondWithIdx(i);
                BondOrder order = BondOrder::Single;
                if (b->getBondType() == RDKit::Bond::DOUBLE) order = BondOrder::Double;
                else if (b->getBondType() == RDKit::Bond::TRIPLE) order = BondOrder::Triple;
                else if (b->getBondType() == RDKit::Bond::AROMATIC) order = BondOrder::Aromatic;

                Bond forgeBond(bId++, b->getBeginAtomIdx() + 1, b->getEndAtomIdx() + 1, order);
                if (b->getStereo() == RDKit::Bond::STEREOE || b->getStereo() == RDKit::Bond::STEREOTRANS) {
                    forgeBond.setStereo(BondStereo::E);
                } else if (b->getStereo() == RDKit::Bond::STEREOZ || b->getStereo() == RDKit::Bond::STEREOCIS) {
                    forgeBond.setStereo(BondStereo::Z);
                } else if (b->getStereo() == RDKit::Bond::STEREOANY) {
                    forgeBond.setStereo(BondStereo::Either);
                }

                if (b->getBondDir() == RDKit::Bond::BEGINWEDGE) {
                    forgeBond.setStyle(BondStyle::Wedge);
                } else if (b->getBondDir() == RDKit::Bond::BEGINDASH) {
                    forgeBond.setStyle(BondStyle::HashedWedge);
                }
                outMol.addBond(forgeBond);
            }
            return outMol;
        }
    } catch (...) {
    }
#endif

    return nativeFromSMILES(smiles);
}

QString ChemistryEngine::toInChI(const Molecule &mol) {
    if (mol.isEmpty()) return "";
#ifdef MOLFORGE_WITH_RDKIT
    try {
        QString smi = toSMILES(mol);
        if (!smi.isEmpty()) {
            std::unique_ptr<RDKit::ROMol> rdmol(RDKit::SmilesToMol(smi.toStdString()));
            if (rdmol) {
                RDKit::ExtraInchiReturnValues rv;
                std::string inchi = RDKit::MolToInchi(*rdmol, rv);
                if (!inchi.empty()) return QString::fromStdString(inchi);
            }
        }
    } catch (...) {}
#endif
    return {};
}

QString ChemistryEngine::toInChIKey(const Molecule &mol) {
    if (mol.isEmpty()) return "";
#ifdef MOLFORGE_WITH_RDKIT
    try {
        QString smi = toSMILES(mol);
        if (!smi.isEmpty()) {
            std::unique_ptr<RDKit::ROMol> rdmol(RDKit::SmilesToMol(smi.toStdString()));
            if (rdmol) {
                std::string key = RDKit::MolToInchiKey(*rdmol);
                if (!key.empty()) return QString::fromStdString(key);
            }
        }
    } catch (...) {}
#endif
    return "";
}

Molecule ChemistryEngine::fromInChI(const QString &inchi) {
    if (inchi.isEmpty()) return Molecule();
#ifdef MOLFORGE_WITH_RDKIT
    try {
        RDKit::ExtraInchiReturnValues rv;
        std::unique_ptr<RDKit::ROMol> rdmol(RDKit::InchiToMol(inchi.toStdString(), rv));
        if (rdmol) {
            std::string smi = RDKit::MolToSmiles(*rdmol);
            return fromSMILES(QString::fromStdString(smi));
        }
    } catch (...) {}
#endif
    return Molecule();
}

bool ChemistryEngine::clean2D(Molecule &mol, double targetBondLength) {
    if (mol.atomCount() < 2) return true;

#ifdef MOLFORGE_WITH_RDKIT
    try {
        RDKit::RWMol rdMol;
        QHash<uint64_t, unsigned int> idToIdx;
        QHash<unsigned int, uint64_t> idxToId;

        for (const auto &at : mol.atoms()) {
            auto *rdAtom = new RDKit::Atom(at.atomicNumber());
            rdAtom->setFormalCharge(at.formalCharge());
            unsigned int idx = rdMol.addAtom(rdAtom, true, true);
            idToIdx[at.id()] = idx;
            idxToId[idx] = at.id();
        }

        for (const auto &b : mol.bonds()) {
            if (!idToIdx.contains(b.atom1Id()) || !idToIdx.contains(b.atom2Id())) continue;
            unsigned int i1 = idToIdx[b.atom1Id()];
            unsigned int i2 = idToIdx[b.atom2Id()];
            RDKit::Bond::BondType bt = RDKit::Bond::SINGLE;
            if (b.order() == BondOrder::Double) bt = RDKit::Bond::DOUBLE;
            else if (b.order() == BondOrder::Triple) bt = RDKit::Bond::TRIPLE;
            else if (b.order() == BondOrder::Aromatic) bt = RDKit::Bond::AROMATIC;
            rdMol.addBond(i1, i2, bt);
        }

        RDDepict::compute2DCoords(rdMol);
        const auto &conf = rdMol.getConformer();

        QPointF centerOrig = mol.center();
        for (unsigned int i = 0; i < rdMol.getNumAtoms(); ++i) {
            const auto &pt = conf.getAtomPos(i);
            uint64_t atomId = idxToId[i];
            Atom *at = mol.atom(atomId);
            if (at) {
                at->setPosition(QPointF(pt.x * targetBondLength * 0.7, -pt.y * targetBondLength * 0.7));
            }
        }
        QPointF newCenter = mol.center();
        mol.translate(centerOrig - newCenter);
        return true;
    } catch (...) {
    }
#endif

    return nativeClean2D(mol, targetBondLength);
}

bool ChemistryEngine::generate3D(const Molecule &mol, Molecule &out3D) {
    out3D = mol;
    if (mol.atomCount() == 0) return false;

#ifdef MOLFORGE_WITH_RDKIT
    try {
        RDKit::RWMol rdMol;
        QHash<uint64_t, unsigned int> idToIdx;
        QHash<unsigned int, uint64_t> idxToId;

        for (const auto &at : mol.atoms()) {
            auto *rdAtom = new RDKit::Atom(at.atomicNumber());
            rdAtom->setFormalCharge(at.formalCharge());
            unsigned int idx = rdMol.addAtom(rdAtom, true, true);
            idToIdx[at.id()] = idx;
            idxToId[idx] = at.id();
        }

        for (const auto &b : mol.bonds()) {
            if (!idToIdx.contains(b.atom1Id()) || !idToIdx.contains(b.atom2Id())) continue;
            unsigned int i1 = idToIdx[b.atom1Id()];
            unsigned int i2 = idToIdx[b.atom2Id()];
            RDKit::Bond::BondType bt = RDKit::Bond::SINGLE;
            if (b.order() == BondOrder::Double) bt = RDKit::Bond::DOUBLE;
            else if (b.order() == BondOrder::Triple) bt = RDKit::Bond::TRIPLE;
            else if (b.order() == BondOrder::Aromatic) bt = RDKit::Bond::AROMATIC;
            rdMol.addBond(i1, i2, bt);
        }

        RDKit::MolOps::sanitizeMol(rdMol);
        RDKit::MolOps::addHs(rdMol);
        if (RDKit::DGeomHelpers::EmbedMolecule(rdMol) >= 0) {
            const auto &conf = rdMol.getConformer();
            for (unsigned int i = 0; i < rdMol.getNumAtoms(); ++i) {
                const auto &pt = conf.getAtomPos(i);
                if (!idxToId.contains(i)) continue;
                uint64_t atomId = idxToId[i];
                Atom *at = out3D.atom(atomId);
                if (at) {
                    at->setPosition(QPointF(pt.x * 25.0, pt.y * 25.0));
                    at->setZ(pt.z * 25.0);
                }
            }
            return true;
        }
    } catch (const std::exception &error) {
        qWarning() << "RDKit could not generate a 3D conformer:" << error.what();
    }
#endif

    // Keep an approximate view available, but report that no conformer was generated.
    for (auto &at : out3D.atoms()) {
        Atom *a = out3D.atom(at.id());
        if (a) {
            double dist = std::hypot(a->position().x(), a->position().y());
            a->setZ(std::sin(dist * 0.1) * 15.0);
        }
    }
    return false;
}

bool ChemistryEngine::substructureMatch(const Molecule &target, const Molecule &query, QList<uint64_t> &matchedAtomIds) {
    matchedAtomIds.clear();
    if (query.isEmpty() || target.isEmpty()) return false;

#ifdef MOLFORGE_WITH_RDKIT
    try {
        std::string qSmi = toSMILES(query).toStdString();
        std::string tSmi = toSMILES(target).toStdString();
        std::unique_ptr<RDKit::ROMol> qMol(RDKit::SmartsToMol(qSmi));
        std::unique_ptr<RDKit::ROMol> tMol(RDKit::SmilesToMol(tSmi));
        if (qMol && tMol) {
            RDKit::MatchVectType match;
            if (RDKit::SubstructMatch(*tMol, *qMol, match)) {
                for (const auto &pair : match) {
                    matchedAtomIds.append(pair.second + 1);
                }
                return true;
            }
        }
    } catch (...) {
    }
#endif

    // Simple elemental match fallback
    for (const auto &qa : query.atoms()) {
        for (const auto &ta : target.atoms()) {
            if (ta.element() == qa.element() && !matchedAtomIds.contains(ta.id())) {
                matchedAtomIds.append(ta.id());
                break;
            }
        }
    }
    return !matchedAtomIds.isEmpty();
}

QString ChemistryEngine::nativeToSMILES(const Molecule &mol) {
    if (mol.isEmpty()) return "";
    // Simplified DFS SMILES generator for organic structures
    QSet<uint64_t> visitedAtoms;
    QSet<uint64_t> visitedBonds;
    QString result;

    uint64_t startAtom = mol.atoms().first().id();

    std::function<void(uint64_t)> dfs = [&](uint64_t curr) {
        visitedAtoms.insert(curr);
        const Atom *at = mol.atom(curr);
        if (!at) return;

        QString sym = at->element();
        if (sym == "C") result += "C";
        else result += QString("[%1]").arg(sym);

        auto bonds = mol.connectedBonds(curr);
        for (uint64_t bId : bonds) {
            if (visitedBonds.contains(bId)) continue;
            visitedBonds.insert(bId);

            const Bond *b = mol.bond(bId);
            uint64_t nxt = b->otherAtom(curr);

            if (b->order() == BondOrder::Double) result += "=";
            else if (b->order() == BondOrder::Triple) result += "#";

            if (!visitedAtoms.contains(nxt)) {
                dfs(nxt);
            } else {
                result += "1"; // simple ring closure indicator
            }
        }
    };

    dfs(startAtom);
    return result;
}

Molecule ChemistryEngine::nativeFromSMILES(const QString &smiles) {
    Molecule mol(1, smiles);
    QPointF curPos(0, 0);
    uint64_t lastAtomId = 0;
    uint64_t atomId = 1;

    for (int i = 0; i < smiles.length(); ++i) {
        QChar c = smiles[i];
        if (c.isLetter()) {
            QString elem = QString(c).toUpper();
            Atom at(atomId++, elem, curPos);
            mol.addAtom(at);
            if (lastAtomId != 0) {
                mol.addBond(Bond(mol.bondCount() + 1, lastAtomId, at.id(), BondOrder::Single));
            }
            lastAtomId = at.id();
            curPos += QPointF(35.0, (atomId % 2 == 0) ? -20.0 : 20.0);
        }
    }
    return mol;
}

bool ChemistryEngine::nativeClean2D(Molecule &mol, double targetBondLength) {
    // Spring-embedder force-directed layout algorithm
    const int iterations = 100;
    const double k = targetBondLength;
    const double dt = 0.1;

    QPointF origCenter = mol.center();

    for (int iter = 0; iter < iterations; ++iter) {
        QMap<uint64_t, QPointF> forces;

        // Repulsion between all atom pairs
        for (auto it1 = mol.atoms().begin(); it1 != mol.atoms().end(); ++it1) {
            for (auto it2 = std::next(it1); it2 != mol.atoms().end(); ++it2) {
                QPointF delta = it1->position() - it2->position();
                double dist = std::hypot(delta.x(), delta.y());
                if (dist < 1.0) dist = 1.0;
                double force = (k * k) / dist;
                QPointF f = (delta / dist) * force;
                forces[it1.key()] += f;
                forces[it2.key()] -= f;
            }
        }

        // Attraction along bonds (Hooke's law)
        for (const auto &b : mol.bonds()) {
            Atom *a1 = mol.atom(b.atom1Id());
            Atom *a2 = mol.atom(b.atom2Id());
            if (!a1 || !a2) continue;

            QPointF delta = a2->position() - a1->position();
            double dist = std::hypot(delta.x(), delta.y());
            if (dist < 0.1) dist = 0.1;
            double force = (dist - k) * 0.5;
            QPointF f = (delta / dist) * force;
            forces[b.atom1Id()] += f;
            forces[b.atom2Id()] -= f;
        }

        // Apply forces
        for (auto &at : mol.atoms()) {
            QPointF f = forces.value(at.id(), QPointF(0, 0));
            double fMag = std::hypot(f.x(), f.y());
            if (fMag > 20.0) f = (f / fMag) * 20.0;
            Atom *a = mol.atom(at.id());
            if (a) {
                a->setPosition(a->position() + f * dt);
            }
        }
    }

    QPointF newCenter = mol.center();
    mol.translate(origCenter - newCenter);
    return true;
}

Molecule ChemistryEngine::createDoxorubicinDemo() {
    Molecule mol(1, "Doxorubicin");

    // Ring A (leftmost aromatic ring)
    mol.addAtom(Atom(1, "C", QPointF(260, 360)));
    mol.addAtom(Atom(2, "C", QPointF(260, 412)));
    mol.addAtom(Atom(3, "C", QPointF(305, 438)));
    mol.addAtom(Atom(4, "C", QPointF(350, 412)));
    mol.addAtom(Atom(5, "C", QPointF(350, 360)));
    mol.addAtom(Atom(6, "C", QPointF(305, 334)));

    // Substituent on C4: methoxy group
    mol.addAtom(Atom(7, "O", QPointF(305, 460)));
    mol.addAtom(Atom(8, "C", QPointF(265, 495)));

    // Ring B (quinone ring)
    mol.addAtom(Atom(9, "C", QPointF(395, 334)));
    mol.addAtom(Atom(10, "O", QPointF(395, 275)));
    mol.addAtom(Atom(11, "C", QPointF(440, 360)));
    mol.addAtom(Atom(12, "C", QPointF(440, 412)));
    mol.addAtom(Atom(13, "C", QPointF(395, 438)));
    mol.addAtom(Atom(14, "O", QPointF(395, 495)));

    // Ring C (1,4-dihydroxy aromatic ring)
    mol.addAtom(Atom(15, "C", QPointF(485, 334)));
    mol.addAtom(Atom(16, "O", QPointF(485, 275))); // OH
    mol.addAtom(Atom(17, "C", QPointF(530, 360)));
    mol.addAtom(Atom(18, "C", QPointF(530, 412)));
    mol.addAtom(Atom(19, "C", QPointF(485, 438)));
    mol.addAtom(Atom(20, "O", QPointF(485, 495))); // OH

    // Ring D (alicyclic ring)
    mol.addAtom(Atom(21, "C", QPointF(575, 334)));
    mol.addAtom(Atom(22, "C", QPointF(620, 360)));
    // C8 substituents: tertiary OH & hydroxyacetyl
    mol.addAtom(Atom(23, "O", QPointF(655, 385))); // OH (hashed wedge)
    mol.addAtom(Atom(24, "C", QPointF(665, 334)));
    mol.addAtom(Atom(25, "O", QPointF(665, 275))); // =O
    mol.addAtom(Atom(26, "C", QPointF(710, 360))); // CH2
    mol.addAtom(Atom(27, "O", QPointF(755, 334))); // OH

    mol.addAtom(Atom(28, "C", QPointF(620, 412)));
    mol.addAtom(Atom(29, "C", QPointF(575, 438)));
    // C7b substituents: H and glycosidic O
    mol.addAtom(Atom(30, "H", QPointF(610, 465))); // H (wedged)
    mol.addAtom(Atom(31, "O", QPointF(575, 495))); // O (hashed)

    // Daunosamine sugar ring
    mol.addAtom(Atom(32, "C", QPointF(620, 530)));
    mol.addAtom(Atom(33, "O", QPointF(665, 504)));
    mol.addAtom(Atom(34, "C", QPointF(710, 530)));
    mol.addAtom(Atom(35, "C", QPointF(755, 504))); // CH3 (wedged)
    mol.addAtom(Atom(36, "C", QPointF(710, 582)));
    mol.addAtom(Atom(37, "O", QPointF(755, 608))); // OH (wedged)
    mol.addAtom(Atom(38, "C", QPointF(665, 608)));
    mol.addAtom(Atom(39, "N", QPointF(665, 665))); // NH2 (wedged)
    mol.addAtom(Atom(40, "C", QPointF(620, 582)));

    // Bonds
    uint64_t bId = 1;
    // Ring A bonds
    mol.addBond(Bond(bId++, 1, 2, BondOrder::Single));
    mol.addBond(Bond(bId++, 2, 3, BondOrder::Double));
    mol.addBond(Bond(bId++, 3, 4, BondOrder::Single));
    mol.addBond(Bond(bId++, 4, 5, BondOrder::Double));
    mol.addBond(Bond(bId++, 5, 6, BondOrder::Single));
    mol.addBond(Bond(bId++, 6, 1, BondOrder::Double));
    mol.addBond(Bond(bId++, 4, 7, BondOrder::Single));
    mol.addBond(Bond(bId++, 7, 8, BondOrder::Single));

    // Ring B bonds
    mol.addBond(Bond(bId++, 5, 9, BondOrder::Single));
    mol.addBond(Bond(bId++, 9, 10, BondOrder::Double));
    mol.addBond(Bond(bId++, 9, 11, BondOrder::Single));
    mol.addBond(Bond(bId++, 11, 12, BondOrder::Double));
    mol.addBond(Bond(bId++, 12, 13, BondOrder::Single));
    mol.addBond(Bond(bId++, 13, 14, BondOrder::Double));
    mol.addBond(Bond(bId++, 13, 4, BondOrder::Single));

    // Ring C bonds
    mol.addBond(Bond(bId++, 11, 15, BondOrder::Single));
    mol.addBond(Bond(bId++, 15, 16, BondOrder::Single));
    mol.addBond(Bond(bId++, 15, 17, BondOrder::Double));
    mol.addBond(Bond(bId++, 17, 18, BondOrder::Single));
    mol.addBond(Bond(bId++, 18, 19, BondOrder::Double));
    mol.addBond(Bond(bId++, 19, 20, BondOrder::Single));
    mol.addBond(Bond(bId++, 19, 12, BondOrder::Single));

    // Ring D bonds
    mol.addBond(Bond(bId++, 17, 21, BondOrder::Single));
    mol.addBond(Bond(bId++, 21, 22, BondOrder::Single));
    mol.addBond(Bond(bId++, 22, 23, BondOrder::Single, BondStyle::HashedWedge));
    mol.addBond(Bond(bId++, 22, 24, BondOrder::Single));
    mol.addBond(Bond(bId++, 24, 25, BondOrder::Double));
    mol.addBond(Bond(bId++, 24, 26, BondOrder::Single));
    mol.addBond(Bond(bId++, 26, 27, BondOrder::Single));
    mol.addBond(Bond(bId++, 22, 28, BondOrder::Single));
    mol.addBond(Bond(bId++, 28, 29, BondOrder::Single));
    mol.addBond(Bond(bId++, 29, 30, BondOrder::Single, BondStyle::Wedge));
    mol.addBond(Bond(bId++, 29, 31, BondOrder::Single, BondStyle::Hashed));
    mol.addBond(Bond(bId++, 29, 18, BondOrder::Single));

    // Daunosamine bonds
    mol.addBond(Bond(bId++, 31, 32, BondOrder::Single, BondStyle::Hashed));
    mol.addBond(Bond(bId++, 32, 33, BondOrder::Single));
    mol.addBond(Bond(bId++, 33, 34, BondOrder::Single));
    mol.addBond(Bond(bId++, 34, 35, BondOrder::Single, BondStyle::Wedge));
    mol.addBond(Bond(bId++, 34, 36, BondOrder::Single));
    mol.addBond(Bond(bId++, 36, 37, BondOrder::Single, BondStyle::Wedge));
    mol.addBond(Bond(bId++, 36, 38, BondOrder::Single));
    mol.addBond(Bond(bId++, 38, 39, BondOrder::Single, BondStyle::Wedge));
    mol.addBond(Bond(bId++, 38, 40, BondOrder::Single));
    mol.addBond(Bond(bId++, 40, 32, BondOrder::Single));

    return mol;
}

Molecule ChemistryEngine::createCaffeineDemo() {
    Molecule mol(2, "Caffeine");
    // Pyrimidinedione ring
    mol.addAtom(Atom(1, "N", QPointF(350, 300))); // N1
    mol.addAtom(Atom(2, "C", QPointF(350, 240))); // Me on N1
    mol.addAtom(Atom(3, "C", QPointF(405, 332))); // C2
    mol.addAtom(Atom(4, "O", QPointF(460, 300))); // =O on C2
    mol.addAtom(Atom(5, "N", QPointF(405, 395))); // N3
    mol.addAtom(Atom(6, "C", QPointF(460, 427))); // Me on N3
    mol.addAtom(Atom(7, "C", QPointF(350, 427))); // C4
    mol.addAtom(Atom(8, "O", QPointF(350, 490))); // =O on C4
    mol.addAtom(Atom(9, "C", QPointF(295, 395))); // C5
    mol.addAtom(Atom(10, "C", QPointF(295, 332))); // C6

    // Imidazole ring fused at C5, C6
    mol.addAtom(Atom(11, "N", QPointF(240, 350))); // N7
    mol.addAtom(Atom(12, "C", QPointF(190, 400))); // Me on N7
    mol.addAtom(Atom(13, "C", QPointF(205, 310))); // C8
    mol.addAtom(Atom(14, "N", QPointF(240, 270))); // N9

    uint64_t bId = 1;
    mol.addBond(Bond(bId++, 1, 2, BondOrder::Single));
    mol.addBond(Bond(bId++, 1, 3, BondOrder::Single));
    mol.addBond(Bond(bId++, 3, 4, BondOrder::Double));
    mol.addBond(Bond(bId++, 3, 5, BondOrder::Single));
    mol.addBond(Bond(bId++, 5, 6, BondOrder::Single));
    mol.addBond(Bond(bId++, 5, 7, BondOrder::Single));
    mol.addBond(Bond(bId++, 7, 8, BondOrder::Double));
    mol.addBond(Bond(bId++, 7, 9, BondOrder::Single));
    mol.addBond(Bond(bId++, 9, 10, BondOrder::Double));
    mol.addBond(Bond(bId++, 10, 1, BondOrder::Single));

    mol.addBond(Bond(bId++, 10, 11, BondOrder::Single));
    mol.addBond(Bond(bId++, 11, 12, BondOrder::Single));
    mol.addBond(Bond(bId++, 11, 13, BondOrder::Single));
    mol.addBond(Bond(bId++, 13, 14, BondOrder::Double));
    mol.addBond(Bond(bId++, 14, 9, BondOrder::Single));

    return mol;
}

} // namespace MolForge
