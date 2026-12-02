#include "orbitals/OrbitalEngine.h"
#include <QFont>
#include <QPen>
#include <QBrush>
#include <QPainterPath>
#include <QRadialGradient>
#include <QLinearGradient>
#include <cmath>
#include <algorithm>

namespace MolForge {

QString OrbitalEngine::orbitalTypeName(OrbitalType type) {
    switch (type) {
        case OrbitalType::S: return "s Orbital (Spherical)";
        case OrbitalType::Px: return "px Orbital (Dumbbell x-axis)";
        case OrbitalType::Py: return "py Orbital (Dumbbell y-axis)";
        case OrbitalType::Pz: return "pz Orbital (Dumbbell z-axis)";
        case OrbitalType::HybridSp: return "sp Hybrid Orbital (Linear 180°)";
        case OrbitalType::HybridSp2: return "sp² Hybrid Orbital (Trigonal 120°)";
        case OrbitalType::HybridSp3: return "sp³ Hybrid Orbital (Tetrahedral 109.5°)";
        case OrbitalType::Dxy: return "dxy Orbital (4-Lobe Cloverleaf xy)";
        case OrbitalType::Dxz: return "dxz Orbital (4-Lobe Cloverleaf xz)";
        case OrbitalType::Dyz: return "dyz Orbital (4-Lobe Cloverleaf yz)";
        case OrbitalType::Dx2y2: return "dx²-y² Orbital (Cloverleaf on Axes)";
        case OrbitalType::Dz2: return "dz² Orbital (Dumbbell with Toroid Ring)";
        case OrbitalType::SigmaBonding: return "σ Bonding MO (Constructive Overlap)";
        case OrbitalType::SigmaAntibonding: return "σ* Antibonding MO (Nodal Plane)";
        case OrbitalType::PiBonding: return "π Bonding MO (Parallel Constructive)";
        case OrbitalType::PiAntibonding: return "π* Antibonding MO (Parallel Destructive)";
        case OrbitalType::MolecularDiagram: return "Molecular Orbital Energy Diagram";
    }
    return "Orbital";
}

QString OrbitalEngine::orbitalTypeDescription(OrbitalType type) {
    switch (type) {
        case OrbitalType::S: return "Spherically symmetric atomic orbital with zero angular nodes (l=0).";
        case OrbitalType::Px:
        case OrbitalType::Py:
        case OrbitalType::Pz: return "Dumbbell-shaped orbital with 1 angular nodal plane (l=1) and two opposite phase lobes (+/-).";
        case OrbitalType::HybridSp: return "Linear combination of one s and one p orbital giving 50% s-character.";
        case OrbitalType::HybridSp2: return "Trigonal planar combination of one s and two p orbitals with 33.3% s-character.";
        case OrbitalType::HybridSp3: return "Tetrahedral combination of one s and three p orbitals with 25% s-character.";
        case OrbitalType::Dxy:
        case OrbitalType::Dxz:
        case OrbitalType::Dyz:
        case OrbitalType::Dx2y2: return "Four-lobed cloverleaf d-orbital with 2 planar nodal surfaces (l=2).";
        case OrbitalType::Dz2: return "Elongated dumbbell along z-axis surrounded by an equatorial electron-density donut/toroid ring.";
        case OrbitalType::SigmaBonding: return "Cylindrically symmetric bonding molecular orbital formed by end-on constructive interference.";
        case OrbitalType::SigmaAntibonding: return "Antibonding molecular orbital with high energy and a vertical nodal plane between nuclei.";
        case OrbitalType::PiBonding: return "Bonding molecular orbital formed by side-on parallel overlap with an electron density cloud above and below the internuclear axis.";
        case OrbitalType::PiAntibonding: return "Antibonding molecular orbital formed by destructive out-of-phase parallel overlap with a perpendicular nodal plane.";
        case OrbitalType::MolecularDiagram: return "Energy level diagram showing atomic orbital mixing and electron occupancy.";
    }
    return "";
}

QList<BondingCombination> OrbitalEngine::getBondingCombinations() {
    QList<BondingCombination> combos;

    // Image 2 Row 1: py - py => pi_p*
    {
        BondingCombination c;
        c.name = "py - py => π_p* (Antibonding Pi)";
        c.label = "π_p*";
        c.mathFormula = "p_y  -  p_y  =  π_p*";
        c.type = OrbitalType::PiAntibonding;
        c.isAntibonding = true;
        c.hasVerticalNodalPlane = true;
        c.hasHorizontalNodalPlane = true;
        c.description = "Destructive out-of-phase overlap of parallel py orbitals creating two separated lobe pairs and a perpendicular vertical nodal plane.";
        combos.append(c);
    }

    // Image 2 Row 2: py + py => pi_p
    {
        BondingCombination c;
        c.name = "py + py => π_p (Bonding Pi)";
        c.label = "π_p";
        c.mathFormula = "p_y  +  p_y  =  π_p";
        c.type = OrbitalType::PiBonding;
        c.isAntibonding = false;
        c.hasHorizontalNodalPlane = true;
        c.description = "Constructive in-phase overlap of parallel py orbitals forming unified horizontal electron density lobes above (blue) and below (yellow) the internuclear plane.";
        combos.append(c);
    }

    // Image 2 Row 3: pz - pz => sigma_p*
    {
        BondingCombination c;
        c.name = "pz - pz => σ_p* (Antibonding Sigma)";
        c.label = "σ_p*";
        c.mathFormula = "p_z  -  p_z  =  σ_p*";
        c.type = OrbitalType::SigmaAntibonding;
        c.isAntibonding = true;
        c.hasVerticalNodalPlane = true;
        c.description = "Destructive end-on collision of opposite-phase pz lobes yielding repulsion and a central vertical nodal plane.";
        combos.append(c);
    }

    // Image 2 Row 4: pz + pz => sigma_p
    {
        BondingCombination c;
        c.name = "pz + pz => σ_p (Bonding Sigma)";
        c.label = "σ_p";
        c.mathFormula = "p_z  +  p_z  =  σ_p";
        c.type = OrbitalType::SigmaBonding;
        c.isAntibonding = false;
        c.description = "Constructive end-on overlap of matching-phase pz lobes merging into an elongated central bonding lobe flanked by two outer diminished counter-lobes.";
        combos.append(c);
    }

    // Image 2 Row 5: s - s => sigma_s*
    {
        BondingCombination c;
        c.name = "s - s => σ_s* (Antibonding Sigma s)";
        c.label = "σ_s*";
        c.mathFormula = "s  -  s  =  σ_s*";
        c.type = OrbitalType::SigmaAntibonding;
        c.isAntibonding = true;
        c.hasVerticalNodalPlane = true;
        c.description = "Destructive interference of opposite-phase spherical s-orbitals separated by an internuclear vertical nodal plane.";
        combos.append(c);
    }

    // Image 2 Row 6: s + s => sigma_s
    {
        BondingCombination c;
        c.name = "s + s => σ_s (Bonding Sigma s)";
        c.label = "σ_s";
        c.mathFormula = "s  +  s  =  σ_s";
        c.type = OrbitalType::SigmaBonding;
        c.isAntibonding = false;
        c.description = "Constructive in-phase coalescence of two spherical s-orbitals into a large continuous oval-shaped sigma bonding molecular orbital.";
        combos.append(c);
    }

    return combos;
}

QList<MolecularOrbitalDiagram> OrbitalEngine::getPredefinedMODiagrams() {
    QList<MolecularOrbitalDiagram> diagrams;

    // 1. Dihydrogen H2
    {
        MolecularOrbitalDiagram d;
        d.moleculeName = "Dihydrogen";
        d.formula = "H₂";
        d.totalValenceElectrons = 2;
        d.bondOrder = 1.0;
        d.isParamagnetic = false;
        d.magnetismDescription = "Diamagnetic (All electrons spin-paired in σ₁s)";

        d.leftAtomicOrbitals.append({"1s (H_A)", "s", -13.6, 1, false, false, false, 0.0});
        d.rightAtomicOrbitals.append({"1s (H_B)", "s", -13.6, 1, false, false, false, 0.0});

        d.molecularOrbitals.append({"σ₁s", "σ_g", -17.0, 2, true, false, false, 0.0});    // HOMO
        d.molecularOrbitals.append({"σ*₁s", "σ_u*", -4.0, 0, false, true, false, 0.0});   // LUMO
        diagrams.append(d);
    }

    // 2. Dihelium He2 (Unbound)
    {
        MolecularOrbitalDiagram d;
        d.moleculeName = "Dihelium (Hypothetical)";
        d.formula = "He₂";
        d.totalValenceElectrons = 4;
        d.bondOrder = 0.0;
        d.isParamagnetic = false;
        d.magnetismDescription = "Diamagnetic (Unbound noble gas dimer; Bond Order = 0)";

        d.leftAtomicOrbitals.append({"1s (He_A)", "s", -24.6, 2, false, false, false, 0.0});
        d.rightAtomicOrbitals.append({"1s (He_B)", "s", -24.6, 2, false, false, false, 0.0});

        d.molecularOrbitals.append({"σ₁s", "σ_g", -28.0, 2, false, false, false, 0.0});
        d.molecularOrbitals.append({"σ*₁s", "σ_u*", -19.0, 2, true, false, false, 0.0});  // HOMO
        diagrams.append(d);
    }

    // 3. Dinitrogen N2
    {
        MolecularOrbitalDiagram d;
        d.moleculeName = "Dinitrogen";
        d.formula = "N₂";
        d.totalValenceElectrons = 10; // valence
        d.bondOrder = 3.0;
        d.isParamagnetic = false;
        d.magnetismDescription = "Diamagnetic (Extremely stable triple bond; BO = 3.0)";

        d.leftAtomicOrbitals.append({"2s (N_A)", "s", -25.5, 2, false, false, false, 0.0});
        d.leftAtomicOrbitals.append({"2p (N_A)", "p", -13.1, 3, false, false, true, -13.1});

        d.rightAtomicOrbitals.append({"2s (N_B)", "s", -25.5, 2, false, false, false, 0.0});
        d.rightAtomicOrbitals.append({"2p (N_B)", "p", -13.1, 3, false, false, true, -13.1});

        d.molecularOrbitals.append({"σ₂s", "σ_g", -31.0, 2, false, false, false, 0.0});
        d.molecularOrbitals.append({"σ*₂s", "σ_u*", -21.0, 2, false, false, false, 0.0});
        d.molecularOrbitals.append({"π₂p (x,y)", "π_u", -15.5, 4, false, false, true, -15.5});
        d.molecularOrbitals.append({"σ₂p_z", "σ_g", -14.5, 2, true, false, false, 0.0});   // HOMO (sp mixing)
        d.molecularOrbitals.append({"π*₂p (x,y)", "π_g*", -7.0, 0, false, true, true, -7.0}); // LUMO
        d.molecularOrbitals.append({"σ*₂p_z", "σ_u*", -2.0, 0, false, false, false, 0.0});
        diagrams.append(d);
    }

    // 4. Dioxygen O2 (Paramagnetic triplet ground state)
    {
        MolecularOrbitalDiagram d;
        d.moleculeName = "Dioxygen";
        d.formula = "O₂";
        d.totalValenceElectrons = 12; // valence
        d.bondOrder = 2.0;
        d.isParamagnetic = true;
        d.magnetismDescription = "Paramagnetic (2 unpaired electrons in degenerate π*₂p antibonding orbitals)";

        d.leftAtomicOrbitals.append({"2s (O_A)", "s", -32.3, 2, false, false, false, 0.0});
        d.leftAtomicOrbitals.append({"2p (O_A)", "p", -15.8, 4, false, false, true, -15.8});

        d.rightAtomicOrbitals.append({"2s (O_B)", "s", -32.3, 2, false, false, false, 0.0});
        d.rightAtomicOrbitals.append({"2p (O_B)", "p", -15.8, 4, false, false, true, -15.8});

        d.molecularOrbitals.append({"σ₂s", "σ_g", -38.0, 2, false, false, false, 0.0});
        d.molecularOrbitals.append({"σ*₂s", "σ_u*", -28.0, 2, false, false, false, 0.0});
        d.molecularOrbitals.append({"σ₂p_z", "σ_g", -18.5, 2, false, false, false, 0.0});  // no sp mixing
        d.molecularOrbitals.append({"π₂p (x,y)", "π_u", -16.0, 4, false, false, true, -16.0});
        d.molecularOrbitals.append({"π*₂p (x,y)", "π_g*", -10.5, 2, true, false, true, -10.5}); // HOMO (1 e- each)
        d.molecularOrbitals.append({"σ*₂p_z", "σ_u*", -4.0, 0, false, true, false, 0.0});   // LUMO
        diagrams.append(d);
    }

    // 5. Carbon Monoxide CO (Heteronuclear)
    {
        MolecularOrbitalDiagram d;
        d.moleculeName = "Carbon Monoxide";
        d.formula = "CO";
        d.totalValenceElectrons = 10;
        d.bondOrder = 3.0;
        d.isParamagnetic = false;
        d.magnetismDescription = "Diamagnetic (Heteronuclear dipoles; strong π-backbonding ligand)";

        d.leftAtomicOrbitals.append({"2s (C)", "s", -19.4, 2, false, false, false, 0.0});
        d.leftAtomicOrbitals.append({"2p (C)", "p", -10.7, 2, false, false, true, -10.7});

        d.rightAtomicOrbitals.append({"2s (O)", "s", -32.3, 2, false, false, false, 0.0});
        d.rightAtomicOrbitals.append({"2p (O)", "p", -15.8, 4, false, false, true, -15.8});

        d.molecularOrbitals.append({"3σ", "σ", -36.0, 2, false, false, false, 0.0});
        d.molecularOrbitals.append({"4σ*", "σ*", -20.0, 2, false, false, false, 0.0});
        d.molecularOrbitals.append({"1π (x,y)", "π", -16.8, 4, false, false, true, -16.8});
        d.molecularOrbitals.append({"5σ", "σ", -14.0, 2, true, false, false, 0.0});     // HOMO (carbon lone pair)
        d.molecularOrbitals.append({"2π* (x,y)", "π*", -6.5, 0, false, true, true, -6.5}); // LUMO
        d.molecularOrbitals.append({"6σ*", "σ*", -1.0, 0, false, false, false, 0.0});
        diagrams.append(d);
    }

    // 6. Nitric Oxide NO (Stable radical)
    {
        MolecularOrbitalDiagram d;
        d.moleculeName = "Nitric Oxide";
        d.formula = "NO";
        d.totalValenceElectrons = 11;
        d.bondOrder = 2.5;
        d.isParamagnetic = true;
        d.magnetismDescription = "Paramagnetic (Odd-electron biological signaling radical; 1 e- in π*₂p)";

        d.leftAtomicOrbitals.append({"2s (N)", "s", -25.5, 2, false, false, false, 0.0});
        d.leftAtomicOrbitals.append({"2p (N)", "p", -13.1, 3, false, false, true, -13.1});

        d.rightAtomicOrbitals.append({"2s (O)", "s", -32.3, 2, false, false, false, 0.0});
        d.rightAtomicOrbitals.append({"2p (O)", "p", -15.8, 4, false, false, true, -15.8});

        d.molecularOrbitals.append({"σ₂s", "σ", -34.0, 2, false, false, false, 0.0});
        d.molecularOrbitals.append({"σ*₂s", "σ*", -23.0, 2, false, false, false, 0.0});
        d.molecularOrbitals.append({"π₂p", "π", -16.0, 4, false, false, true, -16.0});
        d.molecularOrbitals.append({"σ₂p", "σ", -14.8, 2, false, false, false, 0.0});
        d.molecularOrbitals.append({"π*₂p", "π*", -9.0, 1, true, false, true, -9.0});     // HOMO (single electron)
        d.molecularOrbitals.append({"σ*₂p", "σ*", -3.0, 0, false, true, false, 0.0});     // LUMO
        diagrams.append(d);
    }

    return diagrams;
}

MolecularOrbitalDiagram OrbitalEngine::getMODiagramForMolecule(const QString &moleculeKey) {
    const auto list = getPredefinedMODiagrams();
    QString subKey = moleculeKey;
    subKey.replace("2", "₂");
    for (const auto &d : list) {
        if (d.formula.contains(moleculeKey, Qt::CaseInsensitive) ||
            d.formula.contains(subKey, Qt::CaseInsensitive) ||
            d.moleculeName.contains(moleculeKey, Qt::CaseInsensitive)) {
            return d;
        }
    }
    return list.first();
}

void OrbitalEngine::renderOrbital2D(QPainter *painter, const QPointF &center, OrbitalType type,
                                    double size, double angleDeg,
                                    const QColor &posColor, const QColor &negColor,
                                    bool drawNodalPlane, bool glossy3D) {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->translate(center);
    painter->rotate(angleDeg);

    double s = size;

    if (type == OrbitalType::S) {
        // Spherical orbital: radial gradient with 3D highlight
        if (glossy3D) {
            QRadialGradient grad(-s * 0.25, -s * 0.25, s * 1.2);
            grad.setColorAt(0.0, Qt::white);
            grad.setColorAt(0.35, posColor.lighter(130));
            grad.setColorAt(0.85, posColor);
            grad.setColorAt(1.0, posColor.darker(140));
            painter->setBrush(grad);
            painter->setPen(QPen(posColor.darker(150), 1.2));
        } else {
            painter->setBrush(posColor);
            painter->setPen(QPen(posColor.darker(130), 1.5));
        }
        painter->drawEllipse(QPointF(0, 0), s, s);
    } else if (type == OrbitalType::HybridSp || type == OrbitalType::HybridSp2 || type == OrbitalType::HybridSp3) {
        // Hybrid orbital: Major lobe (positive, right) and minor counter-lobe (negative, left)
        QPainterPath front;
        front.moveTo(0, 0);
        front.cubicTo(s * 0.6, -s * 0.55, s * 1.3, -s * 0.45, s * 1.5, 0);
        front.cubicTo(s * 1.3, s * 0.45, s * 0.6, s * 0.55, 0, 0);

        if (glossy3D) {
            QLinearGradient g(0, -s * 0.5, s * 1.5, s * 0.5);
            g.setColorAt(0.0, posColor.lighter(140));
            g.setColorAt(0.5, posColor);
            g.setColorAt(1.0, posColor.darker(130));
            painter->setBrush(g);
        } else {
            painter->setBrush(posColor);
        }
        painter->setPen(QPen(posColor.darker(150), 1.2));
        painter->drawPath(front);

        QPainterPath rear;
        rear.moveTo(0, 0);
        rear.cubicTo(-s * 0.25, -s * 0.3, -s * 0.45, -s * 0.25, -s * 0.5, 0);
        rear.cubicTo(-s * 0.45, s * 0.25, -s * 0.25, s * 0.3, 0, 0);

        if (glossy3D) {
            QLinearGradient g2(0, -s * 0.3, -s * 0.5, s * 0.3);
            g2.setColorAt(0.0, negColor.lighter(130));
            g2.setColorAt(1.0, negColor.darker(130));
            painter->setBrush(g2);
        } else {
            painter->setBrush(negColor);
        }
        painter->setPen(QPen(negColor.darker(150), 1.2));
        painter->drawPath(rear);

        if (type == OrbitalType::HybridSp2) {
            // Add faint secondary lobes at 120 and 240 deg
            painter->save();
            painter->rotate(120);
            painter->setOpacity(0.35);
            painter->drawPath(front);
            painter->rotate(120);
            painter->drawPath(front);
            painter->restore();
        } else if (type == OrbitalType::HybridSp3) {
            // Add faint tetrahedral lobes at 109.5 deg
            painter->save();
            painter->setOpacity(0.35);
            painter->rotate(109.5);
            painter->drawPath(front);
            painter->rotate(109.5);
            painter->drawPath(front);
            painter->restore();
        }
    } else if (type == OrbitalType::Dz2) {
        // dz^2: Dumbbell along vertical/horizontal plus central toroid ring
        // Toroid ring first (behind)
        QRectF ringRect(-s * 0.6, -s * 0.25, s * 1.2, s * 0.5);
        painter->setBrush(negColor);
        painter->setPen(QPen(negColor.darker(140), 1.2));
        painter->drawEllipse(ringRect);

        // Positive lobes (vertical)
        QPainterPath topLobe;
        topLobe.moveTo(0, 0);
        topLobe.cubicTo(-s * 0.4, -s * 0.5, -s * 0.3, -s * 1.2, 0, -s * 1.3);
        topLobe.cubicTo(s * 0.3, -s * 1.2, s * 0.4, -s * 0.5, 0, 0);

        QPainterPath botLobe;
        botLobe.moveTo(0, 0);
        botLobe.cubicTo(-s * 0.4, s * 0.5, -s * 0.3, s * 1.2, 0, s * 1.3);
        botLobe.cubicTo(s * 0.3, s * 1.2, s * 0.4, s * 0.5, 0, 0);

        painter->setBrush(posColor);
        painter->setPen(QPen(posColor.darker(150), 1.2));
        painter->drawPath(topLobe);
        painter->drawPath(botLobe);

        // Front half of toroid ring
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(negColor.lighter(130), 1.8));
        painter->drawArc(ringRect, 0, -180 * 16);
    } else if (type == OrbitalType::Dxy || type == OrbitalType::Dxz ||
               type == OrbitalType::Dyz || type == OrbitalType::Dx2y2) {
        // 4-lobed cloverleaf with alternating positive / negative phases
        for (int i = 0; i < 4; ++i) {
            painter->save();
            painter->rotate(i * 90);
            QPainterPath lobe;
            lobe.moveTo(0, 0);
            lobe.cubicTo(-s * 0.35, -s * 0.4, -s * 0.25, -s * 1.0, 0, -s * 1.15);
            lobe.cubicTo(s * 0.25, -s * 1.0, s * 0.35, -s * 0.4, 0, 0);

            const QColor &c = (i % 2 == 0) ? posColor : negColor;
            if (glossy3D) {
                QLinearGradient g(0, 0, 0, -s * 1.15);
                g.setColorAt(0.0, c.lighter(130));
                g.setColorAt(0.7, c);
                g.setColorAt(1.0, c.darker(130));
                painter->setBrush(g);
            } else {
                painter->setBrush(c);
            }
            painter->setPen(QPen(c.darker(140), 1.2));
            painter->drawPath(lobe);
            painter->restore();
        }
    } else if (type == OrbitalType::SigmaBonding) {
        // Image 2 Row 4 / 6: Large central elongated oval bonding lobe
        QRectF centerLobe(-s * 1.3, -s * 0.6, s * 2.6, s * 1.2);
        if (glossy3D) {
            QRadialGradient g(0, -s * 0.15, s * 1.4);
            g.setColorAt(0.0, Qt::white);
            g.setColorAt(0.3, posColor.lighter(130));
            g.setColorAt(0.85, posColor);
            g.setColorAt(1.0, posColor.darker(140));
            painter->setBrush(g);
        } else {
            painter->setBrush(posColor);
        }
        painter->setPen(QPen(posColor.darker(150), 1.2));
        painter->drawEllipse(centerLobe);

        // Two small outer counter-lobes (pz + pz case)
        QPainterPath leftLobe;
        leftLobe.moveTo(-s * 1.2, 0);
        leftLobe.cubicTo(-s * 1.4, -s * 0.25, -s * 1.6, -s * 0.2, -s * 1.7, 0);
        leftLobe.cubicTo(-s * 1.6, s * 0.2, -s * 1.4, s * 0.25, -s * 1.2, 0);
        painter->setBrush(negColor);
        painter->setPen(QPen(negColor.darker(140), 1.2));
        painter->drawPath(leftLobe);

        QPainterPath rightLobe;
        rightLobe.moveTo(s * 1.2, 0);
        rightLobe.cubicTo(s * 1.4, -s * 0.25, s * 1.6, -s * 0.2, s * 1.7, 0);
        rightLobe.cubicTo(s * 1.6, s * 0.2, s * 1.4, s * 0.25, s * 1.2, 0);
        painter->drawPath(rightLobe);
    } else if (type == OrbitalType::SigmaAntibonding) {
        // Image 2 Row 3 / 5: Antibonding with vertical nodal plane
        // Left lobe (Yellow/Negative)
        QRectF leftLobe(-s * 1.3, -s * 0.6, s * 1.1, s * 1.2);
        painter->setBrush(negColor);
        painter->setPen(QPen(negColor.darker(140), 1.2));
        painter->drawEllipse(leftLobe);

        // Right lobe (Blue/Positive)
        QRectF rightLobe(s * 0.2, -s * 0.6, s * 1.1, s * 1.2);
        painter->setBrush(posColor);
        painter->setPen(QPen(posColor.darker(150), 1.2));
        painter->drawEllipse(rightLobe);

        // Vertical nodal plane dashed line
        painter->setPen(QPen(Qt::black, 1.4, Qt::DashLine));
        painter->drawLine(QPointF(0, -s * 0.8), QPointF(0, s * 0.8));
    } else if (type == OrbitalType::PiBonding) {
        // Image 2 Row 2: Two horizontal elongated lobes (top blue, bottom yellow)
        QRectF topLobe(-s * 1.3, -s * 0.75, s * 2.6, s * 0.65);
        if (glossy3D) {
            QLinearGradient g(0, -s * 0.75, 0, -s * 0.1);
            g.setColorAt(0.0, posColor.lighter(130));
            g.setColorAt(0.5, posColor);
            g.setColorAt(1.0, posColor.darker(130));
            painter->setBrush(g);
        } else {
            painter->setBrush(posColor);
        }
        painter->setPen(QPen(posColor.darker(150), 1.2));
        painter->drawEllipse(topLobe);

        QRectF botLobe(-s * 1.3, s * 0.1, s * 2.6, s * 0.65);
        if (glossy3D) {
            QLinearGradient g2(0, s * 0.1, 0, s * 0.75);
            g2.setColorAt(0.0, negColor.lighter(130));
            g2.setColorAt(0.5, negColor);
            g2.setColorAt(1.0, negColor.darker(130));
            painter->setBrush(g2);
        } else {
            painter->setBrush(negColor);
        }
        painter->setPen(QPen(negColor.darker(140), 1.2));
        painter->drawEllipse(botLobe);

        // Internuclear horizontal nodal plane
        painter->setPen(QPen(Qt::black, 1.2, Qt::DashLine));
        painter->drawLine(QPointF(-s * 1.4, 0), QPointF(s * 1.4, 0));
    } else if (type == OrbitalType::PiAntibonding) {
        // Image 2 Row 1: Four separated lobes with vertical and horizontal nodal planes
        double lw = s * 0.55;
        double lh = s * 0.65;
        // Top-left (Blue)
        painter->setBrush(posColor);
        painter->setPen(QPen(posColor.darker(150), 1.2));
        painter->drawEllipse(QRectF(-s * 0.75, -s * 0.75, lw, lh));

        // Top-right (Blue)
        painter->drawEllipse(QRectF(s * 0.2, -s * 0.75, lw, lh));

        // Bottom-left (Yellow)
        painter->setBrush(negColor);
        painter->setPen(QPen(negColor.darker(140), 1.2));
        painter->drawEllipse(QRectF(-s * 0.75, s * 0.1, lw, lh));

        // Bottom-right (Yellow)
        painter->drawEllipse(QRectF(s * 0.2, s * 0.1, lw, lh));

        // Vertical nodal plane
        painter->setPen(QPen(Qt::black, 1.4, Qt::DashLine));
        painter->drawLine(QPointF(0, -s * 0.85), QPointF(0, s * 0.85));
    } else {
        // Default: standard p orbital dumbbell (vertical)
        // Positive lobe (top, blue)
        QPainterPath top;
        top.moveTo(0, 0);
        top.cubicTo(-s * 0.45, -s * 0.4, -s * 0.35, -s * 1.0, 0, -s * 1.15);
        top.cubicTo(s * 0.35, -s * 1.0, s * 0.45, -s * 0.4, 0, 0);

        if (glossy3D) {
            QRadialGradient g(0, -s * 0.7, s * 0.7);
            g.setColorAt(0.0, Qt::white);
            g.setColorAt(0.3, posColor.lighter(130));
            g.setColorAt(0.85, posColor);
            g.setColorAt(1.0, posColor.darker(140));
            painter->setBrush(g);
        } else {
            painter->setBrush(posColor);
        }
        painter->setPen(QPen(posColor.darker(150), 1.2));
        painter->drawPath(top);

        // Negative lobe (bottom, yellow)
        QPainterPath bot;
        bot.moveTo(0, 0);
        bot.cubicTo(-s * 0.45, s * 0.4, -s * 0.35, s * 1.0, 0, s * 1.15);
        bot.cubicTo(s * 0.35, s * 1.0, s * 0.45, s * 0.4, 0, 0);

        if (glossy3D) {
            QRadialGradient g2(0, s * 0.7, s * 0.7);
            g2.setColorAt(0.0, Qt::white);
            g2.setColorAt(0.3, negColor.lighter(130));
            g2.setColorAt(0.85, negColor);
            g2.setColorAt(1.0, negColor.darker(140));
            painter->setBrush(g2);
        } else {
            painter->setBrush(negColor);
        }
        painter->setPen(QPen(negColor.darker(140), 1.2));
        painter->drawPath(bot);

        if (drawNodalPlane) {
            painter->setPen(QPen(Qt::black, 1.2, Qt::DashLine));
            painter->drawLine(QPointF(-s * 0.8, 0), QPointF(s * 0.8, 0));
        }
    }

    painter->restore();
}

void OrbitalEngine::renderCombinationScheme(QPainter *painter, const QRectF &rect, const BondingCombination &combo) {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    double cy = rect.center().y();
    double leftX = rect.left() + 70;
    double midSignX = rect.left() + 150;
    double rightX = rect.left() + 230;
    double equalSignX = rect.left() + 310;
    double moX = rect.left() + 410;
    double labelX = rect.right() - 80;

    double s = 24.0;

    // Draw left and right Atomic Orbitals based on combination
    if (combo.name.startsWith("py")) {
        renderOrbital2D(painter, QPointF(leftX, cy), OrbitalType::Py, s, 0.0, combo.positivePhaseColor, combo.negativePhaseColor);
        renderOrbital2D(painter, QPointF(rightX, cy), OrbitalType::Py, s, 0.0,
                        combo.isAntibonding ? combo.negativePhaseColor : combo.positivePhaseColor,
                        combo.isAntibonding ? combo.positivePhaseColor : combo.negativePhaseColor);
    } else if (combo.name.startsWith("pz")) {
        renderOrbital2D(painter, QPointF(leftX, cy), OrbitalType::Pz, s, 90.0, combo.positivePhaseColor, combo.negativePhaseColor);
        renderOrbital2D(painter, QPointF(rightX, cy), OrbitalType::Pz, s, 90.0,
                        combo.isAntibonding ? combo.negativePhaseColor : combo.positivePhaseColor,
                        combo.isAntibonding ? combo.positivePhaseColor : combo.negativePhaseColor);
    } else {
        // s orbitals
        renderOrbital2D(painter, QPointF(leftX, cy), OrbitalType::S, s * 0.8, 0.0,
                        combo.positivePhaseColor, combo.negativePhaseColor);
        renderOrbital2D(painter, QPointF(rightX, cy), OrbitalType::S, s * 0.8, 0.0,
                        combo.isAntibonding ? combo.negativePhaseColor : combo.positivePhaseColor,
                        combo.negativePhaseColor);
    }

    // Mathematical operator signs (+, -, =)
    QFont signFont("Helvetica", 18, QFont::Bold);
    painter->setFont(signFont);
    painter->setPen(Qt::black);
    QString op = combo.isAntibonding ? "-" : "+";
    painter->drawText(QRectF(midSignX - 15, cy - 15, 30, 30), Qt::AlignCenter, op);
    painter->drawText(QRectF(equalSignX - 15, cy - 15, 30, 30), Qt::AlignCenter, "=");

    // Resulting Molecular Orbital (Center right)
    renderOrbital2D(painter, QPointF(moX, cy), combo.type, s * 1.1, 0.0, combo.positivePhaseColor, combo.negativePhaseColor, true);

    // Label with KaTeX style typography (e.g. π_p*, σ_p, σ_s)
    QFont lblFont("Helvetica", 16, QFont::Bold);
    painter->setFont(lblFont);
    painter->drawText(QRectF(labelX - 30, cy - 15, 70, 30), Qt::AlignLeft | Qt::AlignVCenter, combo.label);

    painter->restore();
}

void OrbitalEngine::renderMODiagram(QPainter *painter, const QRectF &rect, const MolecularOrbitalDiagram &diag) {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    // Background card
    painter->setBrush(Qt::white);
    painter->setPen(QPen(QColor(0xdd, 0xdd, 0xdd), 1.0));
    painter->drawRoundedRect(rect, 6, 6);

    double pad = 20.0;
    double top = rect.top() + pad + 35.0;
    double bot = rect.bottom() - pad - 45.0;
    double h = bot - top;

    // Header Title
    QFont tFont("Helvetica", 12, QFont::Bold);
    painter->setFont(tFont);
    painter->setPen(QColor(0x1a, 0x25, 0x2f));
    painter->drawText(QRectF(rect.left() + pad, rect.top() + 8, rect.width() - pad * 2, 24),
                      Qt::AlignLeft | Qt::AlignVCenter,
                      QString("Molecular Orbital Energy Level Diagram: %1 (%2)").arg(diag.moleculeName).arg(diag.formula));

    // Energy Axis (Left side with upward arrow)
    double axisX = rect.left() + pad + 25.0;
    painter->setPen(QPen(Qt::black, 1.8));
    painter->drawLine(QPointF(axisX, bot), QPointF(axisX, top - 15));
    // Arrow head
    painter->drawLine(QPointF(axisX, top - 15), QPointF(axisX - 4, top - 6));
    painter->drawLine(QPointF(axisX, top - 15), QPointF(axisX + 4, top - 6));

    QFont axFont("Helvetica", 9, QFont::Bold);
    painter->setFont(axFont);
    painter->drawText(QPointF(axisX - 25, top - 18), "Energy (E)");

    // Determine energy scaling (min, max eV)
    double minE = -40.0;
    double maxE = 0.0;
    for (const auto &mo : diag.molecularOrbitals) {
        minE = std::min(minE, mo.energyEv - 2.0);
        maxE = std::max(maxE, mo.energyEv + 2.0);
    }
    double eRange = std::max(10.0, maxE - minE);

    auto energyToY = [&](double ev) -> double {
        double norm = (ev - minE) / eRange;
        return bot - norm * h;
    };

    double colLeftAO = rect.left() + 90.0;
    double colRightAO = rect.right() - 110.0;
    double colMO = rect.center().x() - 40.0;
    double levelWidth = 55.0;

    auto drawSpinElectrons = [&](double x, double y, int count) {
        QFont spinFont("Helvetica", 11, QFont::Bold);
        painter->setFont(spinFont);
        painter->setPen(QColor(0x27, 0xae, 0x60)); // Green electron spin arrows
        if (count == 1) {
            painter->drawText(QPointF(x + 22, y - 3), "↿");
        } else if (count >= 2) {
            painter->drawText(QPointF(x + 14, y - 3), "↿");
            painter->setPen(QColor(0xc0, 0x39, 0x2b)); // Red opposite spin
            painter->drawText(QPointF(x + 28, y - 3), "⇂");
        }
    };

    // Draw Left Atomic Orbitals
    for (const auto &ao : diag.leftAtomicOrbitals) {
        double y = energyToY(ao.energyEv);
        painter->setPen(QPen(QColor(0x29, 0x80, 0xb9), 2.0));
        painter->drawLine(QPointF(colLeftAO, y), QPointF(colLeftAO + levelWidth, y));
        drawSpinElectrons(colLeftAO, y, ao.electronCount);

        QFont lblFont("Helvetica", 8, QFont::Bold);
        painter->setFont(lblFont);
        painter->setPen(QColor(0x2c, 0x3e, 0x50));
        painter->drawText(QPointF(colLeftAO - 50, y + 4), ao.label);
    }

    // Draw Right Atomic Orbitals
    for (const auto &ao : diag.rightAtomicOrbitals) {
        double y = energyToY(ao.energyEv);
        painter->setPen(QPen(QColor(0x29, 0x80, 0xb9), 2.0));
        painter->drawLine(QPointF(colRightAO, y), QPointF(colRightAO + levelWidth, y));
        drawSpinElectrons(colRightAO, y, ao.electronCount);

        QFont lblFont("Helvetica", 8, QFont::Bold);
        painter->setFont(lblFont);
        painter->setPen(QColor(0x2c, 0x3e, 0x50));
        painter->drawText(QPointF(colRightAO + levelWidth + 6, y + 4), ao.label);
    }

    // Draw Molecular Orbitals (Center) & Correlation Lines
    for (const auto &mo : diag.molecularOrbitals) {
        double y = energyToY(mo.energyEv);

        // Dashed correlation lines from AO to MO
        painter->setPen(QPen(QColor(0xbd, 0xc3, 0xc7), 1.0, Qt::DashLine));
        painter->drawLine(QPointF(colLeftAO + levelWidth, y + 10), QPointF(colMO, y));
        painter->drawLine(QPointF(colRightAO, y + 10), QPointF(colMO + levelWidth + 30, y));

        // Molecular level line
        QColor moColor = mo.label.contains("*") ? QColor(0xe7, 0x4c, 0x3c) : QColor(0x29, 0x80, 0xb9);
        painter->setPen(QPen(moColor, 2.4));
        painter->drawLine(QPointF(colMO, y), QPointF(colMO + levelWidth + 30, y));
        drawSpinElectrons(colMO + 8, y, mo.electronCount);

        // Label
        QFont moFont("Helvetica", 8, QFont::Bold);
        painter->setFont(moFont);
        painter->setPen(moColor);
        painter->drawText(QPointF(colMO + levelWidth + 35, y + 4), mo.label);

        // HOMO / LUMO badge
        if (mo.isHOMO) {
            painter->setBrush(QColor(0x27, 0xae, 0x60));
            painter->setPen(Qt::NoPen);
            painter->drawRoundedRect(QRectF(colMO - 55, y - 8, 48, 16), 3, 3);
            painter->setPen(Qt::white);
            QFont bFont("Helvetica", 7, QFont::Bold);
            painter->setFont(bFont);
            painter->drawText(QRectF(colMO - 55, y - 8, 48, 16), Qt::AlignCenter, "HOMO");
        } else if (mo.isLUMO) {
            painter->setBrush(QColor(0xd3, 0x54, 0x00));
            painter->setPen(Qt::NoPen);
            painter->drawRoundedRect(QRectF(colMO - 55, y - 8, 48, 16), 3, 3);
            painter->setPen(Qt::white);
            QFont bFont("Helvetica", 7, QFont::Bold);
            painter->setFont(bFont);
            painter->drawText(QRectF(colMO - 55, y - 8, 48, 16), Qt::AlignCenter, "LUMO");
        }
    }

    // Bottom Summary Footer (Bond Order & Magnetism)
    QRectF footerRect(rect.left() + pad, rect.bottom() - 32, rect.width() - pad * 2, 24);
    painter->setBrush(QColor(0xec, 0xf0, 0xf1));
    painter->setPen(QPen(QColor(0xbd, 0xc3, 0xc7), 1.0));
    painter->drawRoundedRect(footerRect, 4, 4);

    QFont fFont("Helvetica", 8, QFont::Bold);
    painter->setFont(fFont);
    painter->setPen(QColor(0x2c, 0x3e, 0x50));
    QString summary = QString("Bond Order: %1  |  Magnetism: %2  |  Total Valence Electrons: %3")
                          .arg(diag.bondOrder, 0, 'f', 1)
                          .arg(diag.magnetismDescription)
                          .arg(diag.totalValenceElectrons);
    painter->drawText(footerRect, Qt::AlignCenter, summary);

    painter->restore();
}

} // namespace MolForge
