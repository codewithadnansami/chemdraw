#pragma once

#include <QString>
#include <QStringList>
#include <QList>
#include <QColor>
#include <QPointF>
#include <QRectF>
#include <QPainter>
#include "model/GraphicObject.h"

namespace MolForge {

enum class OrbitalSymmetry {
    SigmaG,
    SigmaU_Star,
    PiU,
    PiG_Star,
    Delta,
    NonBonding
};

struct MolecularOrbitalLevel {
    QString label;              // e.g. "pi_2p*", "sigma_2p", "1s"
    QString symmetryName;       // e.g. "pi_g*", "sigma_g"
    double energyEv{0.0};       // Energy in electron-volts
    int electronCount{0};       // 0, 1, or 2 electrons
    bool isHOMO{false};
    bool isLUMO{false};
    bool isDegenerate{false};   // Pair of degenerate orbitals (e.g. pi_x, pi_y)
    double degenerateEnergy{0.0};
};

struct MolecularOrbitalDiagram {
    QString moleculeName;
    QString formula;
    int totalValenceElectrons{0};
    double bondOrder{0.0};
    bool isParamagnetic{false};
    QString magnetismDescription;
    QList<MolecularOrbitalLevel> leftAtomicOrbitals;   // Atom A (left)
    QList<MolecularOrbitalLevel> rightAtomicOrbitals;  // Atom B (right)
    QList<MolecularOrbitalLevel> molecularOrbitals;    // Molecule (center)
};

struct BondingCombination {
    QString name;               // e.g. "py - py => pi_p*"
    QString label;              // e.g. "pi_p*"
    QString mathFormula;        // e.g. "py - py = pi_p*"
    OrbitalType type;
    bool isAntibonding{false};
    bool hasVerticalNodalPlane{false};
    bool hasHorizontalNodalPlane{false};
    QColor positivePhaseColor{QColor(0x34, 0x98, 0xdb)}; // Blue (+)
    QColor negativePhaseColor{QColor(0xf3, 0x9c, 0x12)}; // Yellow/Orange (-)
    QString description;
};

class OrbitalEngine {
public:
    // 1. Predefined Atomic & Hybrid Orbital Definitions
    static QString orbitalTypeName(OrbitalType type);
    static QString orbitalTypeDescription(OrbitalType type);

    // 2. Bonding Combinations matching Reference Image 2
    static QList<BondingCombination> getBondingCombinations();

    // 3. Molecular Orbital Diagrams (H2, He2, N2, O2, CO, NO, Allyl, Butadiene)
    static QList<MolecularOrbitalDiagram> getPredefinedMODiagrams();
    static MolecularOrbitalDiagram getMODiagramForMolecule(const QString &moleculeKey);

    // 4. Vector 2D Rendering of Orbitals onto QPainter
    static void renderOrbital2D(QPainter *painter, const QPointF &center, OrbitalType type,
                                double size, double angleDeg,
                                const QColor &posColor = QColor(0x34, 0x98, 0xdb),
                                const QColor &negColor = QColor(0xf3, 0x9c, 0x12),
                                bool drawNodalPlane = false,
                                bool glossy3D = true);

    // 5. Render Bonding Combination (AO + AO => MO) matching Reference Image 2
    static void renderCombinationScheme(QPainter *painter, const QRectF &rect, const BondingCombination &combo);

    // 6. Render Molecular Orbital Energy Level Diagram
    static void renderMODiagram(QPainter *painter, const QRectF &rect, const MolecularOrbitalDiagram &diag);
};

} // namespace MolForge
