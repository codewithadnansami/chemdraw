#include "mechanism/MechanismEngine.h"
#include "chemistry/ChemistryEngine.h"
#include <cmath>
#include <algorithm>

namespace MolForge {

static int availableLonePairs(const Molecule &mol, uint64_t atomId) {
    const Atom *at = mol.atom(atomId);
    if (!at) return 0;
    QString el = at->element();
    int fc = at->formalCharge();

    int valenceElectrons = 0;
    if (el == "H") valenceElectrons = 1;
    else if (el == "C") valenceElectrons = 4;
    else if (el == "N" || el == "P") valenceElectrons = 5;
    else if (el == "O" || el == "S") valenceElectrons = 6;
    else if (el == "F" || el == "Cl" || el == "Br" || el == "I") valenceElectrons = 7;

    // Bonding electrons: count connected bonds
    int sharedElectrons = 0;
    for (uint64_t bId : mol.connectedBonds(atomId)) {
        const Bond *b = mol.bond(bId);
        if (b) sharedElectrons += static_cast<int>(b->order());
    }
    sharedElectrons += mol.implicitHydrogens(atomId);

    // Lone pair count = (valenceElectrons - formalCharge - sharedElectrons) / 2
    int nonBonding = valenceElectrons - fc - sharedElectrons;
    return std::max(0, nonBonding / 2);
}

MechanismValidation MechanismEngine::validateCurvedArrow(const Molecule &mol, const GraphicObject &arrow) {
    MechanismValidation val;
    val.isValid = true;

    QPointF start = arrow.position();
    QPointF end = arrow.endPoint();

    // 1. Find source atom or bond closest to start
    uint64_t srcAtomId = 0;
    double minSrcDist = 25.0; // 25 pt threshold
    for (const auto &at : mol.atoms()) {
        double d = std::hypot(at.position().x() - start.x(), at.position().y() - start.y());
        if (d < minSrcDist) {
            minSrcDist = d;
            srcAtomId = at.id();
        }
    }

    uint64_t srcBondId = 0;
    if (srcAtomId == 0) {
        for (const auto &b : mol.bonds()) {
            const auto *a1 = mol.atom(b.atom1Id());
            const auto *a2 = mol.atom(b.atom2Id());
            if (a1 && a2) {
                QPointF mid = (a1->position() + a2->position()) / 2.0;
                double d = std::hypot(mid.x() - start.x(), mid.y() - start.y());
                if (d < 25.0) {
                    srcBondId = b.id();
                    break;
                }
            }
        }
    }

    // 2. Validate Source Electron Pair
    if (srcAtomId != 0) {
        val.affectedAtomIds.append(srcAtomId);
        int lp = availableLonePairs(mol, srcAtomId);
        const auto *srcAt = mol.atom(srcAtomId);
        if (lp == 0 && srcAt && srcAt->formalCharge() <= 0) {
            val.warnings.append(QString("Source atom %1 (ID %2) has 0 available non-bonding electron pairs.")
                                    .arg(srcAt->element()).arg(srcAtomId));
        }
    } else if (srcBondId != 0) {
        val.breakingBondIds.append(srcBondId);
        const auto *b = mol.bond(srcBondId);
        if (b) {
            val.affectedAtomIds.append(b->atom1Id());
            val.affectedAtomIds.append(b->atom2Id());
        }
    } else {
        val.warnings.append("Arrow start point does not align with any atom lone pair or bond electron density.");
    }

    // 3. Find sink atom or bond closest to end
    uint64_t sinkAtomId = 0;
    double minSinkDist = 25.0;
    for (const auto &at : mol.atoms()) {
        double d = std::hypot(at.position().x() - end.x(), at.position().y() - end.y());
        if (d < minSinkDist) {
            minSinkDist = d;
            sinkAtomId = at.id();
        }
    }

    if (sinkAtomId != 0) {
        val.affectedAtomIds.append(sinkAtomId);
        const auto *sinkAt = mol.atom(sinkAtomId);
        if (sinkAt && sinkAt->element() == "C") {
            int curValence = 0;
            for (uint64_t bId : mol.connectedBonds(sinkAtomId)) {
                const auto *b = mol.bond(bId);
                if (b) curValence += static_cast<int>(b->order());
            }
            curValence += mol.implicitHydrogens(sinkAtomId);

            if (curValence >= 4 && srcBondId == 0) {
                // Potential Texas Carbon warning
                val.warnings.append(QString("Target Carbon (ID %1) already has complete octet (valence %2). Requires simultaneous leaving group cleavage.")
                                        .arg(sinkAtomId).arg(curValence));
            }
        }

        if (srcAtomId != 0 && srcAtomId != sinkAtomId) {
            val.formingBondPairs.append(qMakePair(srcAtomId, sinkAtomId));
        }
    }

    return val;
}

MechanismValidation MechanismEngine::validateStep(const Molecule &reactant, const QList<GraphicObject> &arrows) {
    MechanismValidation composite;
    composite.isValid = true;

    for (const auto &arrow : arrows) {
        if (arrow.type() != GraphicObjectType::CurvedArrow) continue;
        MechanismValidation single = validateCurvedArrow(reactant, arrow);
        composite.warnings.append(single.warnings);
        composite.errors.append(single.errors);
        composite.affectedAtomIds.append(single.affectedAtomIds);
        composite.formingBondPairs.append(single.formingBondPairs);
        composite.breakingBondIds.append(single.breakingBondIds);
    }

    // Deduplicate
    QSet<uint64_t> atomSet(composite.affectedAtomIds.begin(), composite.affectedAtomIds.end());
    composite.affectedAtomIds = atomSet.values();

    if (!composite.errors.isEmpty()) composite.isValid = false;
    return composite;
}

Molecule MechanismEngine::transformStep(const Molecule &reactant, const QList<GraphicObject> &arrows, MechanismValidation &validation) {
    validation = validateStep(reactant, arrows);
    Molecule product = reactant;

    // 1. Break or reduce orders of source bonds
    for (uint64_t bId : validation.breakingBondIds) {
        Bond *b = product.bond(bId);
        if (b) {
            if (b->order() == BondOrder::Double) {
                b->setOrder(BondOrder::Single);
            } else if (b->order() == BondOrder::Triple) {
                b->setOrder(BondOrder::Double);
            } else {
                product.removeBond(bId);
            }
        }
    }

    // 2. Form new bonds
    for (const auto &pair : validation.formingBondPairs) {
        uint64_t a1 = pair.first;
        uint64_t a2 = pair.second;
        if (product.hasAtom(a1) && product.hasAtom(a2)) {
            const Bond *existing = product.findBondBetween(a1, a2);
            if (existing) {
                Bond *b = product.bond(existing->id());
                if (b->order() == BondOrder::Single) b->setOrder(BondOrder::Double);
                else if (b->order() == BondOrder::Double) b->setOrder(BondOrder::Triple);
            } else {
                product.addBond(Bond(0, a1, a2, BondOrder::Single));
            }
        }
    }

    // 3. Clean up 2D coordinates
    ChemistryEngine::instance().clean2D(product, 35.0);
    return product;
}

QList<MechanismStep> MechanismEngine::getPredefinedMechanisms() {
    QList<MechanismStep> steps;

    // Step 1: SN2 Bimolecular Nucleophilic Substitution
    // OH- + CH3-Br -> CH3-OH + Br-
    {
        MechanismStep sn2;
        sn2.name = "SN2 Nucleophilic Substitution";
        sn2.description = "Bimolecular nucleophilic attack of hydroxide on bromoethane with simultaneous inversion and bromide displacement.";

        Molecule r;
        r.addAtom(Atom(1, "O", QPointF(100, 200)));
        r.atom(1)->setFormalCharge(-1);
        r.addAtom(Atom(2, "C", QPointF(200, 200)));
        r.addAtom(Atom(3, "C", QPointF(260, 160)));
        r.addAtom(Atom(4, "Br", QPointF(200, 280)));
        r.addBond(Bond(1, 2, 3, BondOrder::Single));
        r.addBond(Bond(2, 2, 4, BondOrder::Single));
        sn2.reactant = r;

        // Curved arrow 1: O- attacking C2
        GraphicObject arr1(1, GraphicObjectType::CurvedArrow);
        arr1.setPosition(QPointF(105, 200));
        arr1.setEndPoint(QPointF(195, 200));
        arr1.setControlPoint1(QPointF(150, 170));
        arr1.setControlPoint2(QPointF(170, 180));

        // Curved arrow 2: C2-Br bond electrons departing onto Br
        GraphicObject arr2(2, GraphicObjectType::CurvedArrow);
        arr2.setPosition(QPointF(200, 240));
        arr2.setEndPoint(QPointF(200, 275));
        arr2.setControlPoint1(QPointF(230, 250));
        arr2.setControlPoint2(QPointF(225, 270));

        sn2.arrows = {arr1, arr2};

        // Product: Ethanol + Br-
        Molecule p;
        p.addAtom(Atom(1, "O", QPointF(130, 200)));
        p.addAtom(Atom(2, "C", QPointF(200, 200)));
        p.addAtom(Atom(3, "C", QPointF(260, 160)));
        p.addAtom(Atom(4, "Br", QPointF(230, 310)));
        p.atom(4)->setFormalCharge(-1);
        p.addBond(Bond(1, 1, 2, BondOrder::Single));
        p.addBond(Bond(2, 2, 3, BondOrder::Single));
        sn2.product = p;

        steps.append(sn2);
    }

    // Step 2: Nucleophilic Addition to Carbonyl
    // CN- + Acetaldehyde -> Cyanohydrin
    {
        MechanismStep carbonyl;
        carbonyl.name = "Carbonyl Nucleophilic Addition";
        carbonyl.description = "Cyanide ion attacks electrophilic carbonyl carbon; pi-electrons transfer to oxygen creating an alkoxide intermediate.";

        Molecule r;
        r.addAtom(Atom(1, "C", QPointF(80, 240))); // CN
        r.atom(1)->setFormalCharge(-1);
        r.addAtom(Atom(2, "N", QPointF(40, 240)));
        r.addBond(Bond(1, 1, 2, BondOrder::Triple));

        r.addAtom(Atom(3, "C", QPointF(200, 200))); // Carbonyl
        r.addAtom(Atom(4, "O", QPointF(200, 140)));
        r.addAtom(Atom(5, "C", QPointF(260, 240)));
        r.addBond(Bond(2, 3, 4, BondOrder::Double));
        r.addBond(Bond(3, 3, 5, BondOrder::Single));
        carbonyl.reactant = r;

        GraphicObject arr1(1, GraphicObjectType::CurvedArrow);
        arr1.setPosition(QPointF(85, 240));
        arr1.setEndPoint(QPointF(195, 205));
        arr1.setControlPoint1(QPointF(130, 260));
        arr1.setControlPoint2(QPointF(170, 240));

        GraphicObject arr2(2, GraphicObjectType::CurvedArrow);
        arr2.setPosition(QPointF(200, 170));
        arr2.setEndPoint(QPointF(200, 145));
        arr2.setControlPoint1(QPointF(225, 160));
        arr2.setControlPoint2(QPointF(220, 145));
        carbonyl.arrows = {arr1, arr2};

        Molecule p;
        p.addAtom(Atom(1, "C", QPointF(140, 240)));
        p.addAtom(Atom(2, "N", QPointF(90, 260)));
        p.addBond(Bond(1, 1, 2, BondOrder::Triple));
        p.addAtom(Atom(3, "C", QPointF(200, 200)));
        p.addAtom(Atom(4, "O", QPointF(200, 140)));
        p.atom(4)->setFormalCharge(-1);
        p.addAtom(Atom(5, "C", QPointF(260, 240)));
        p.addBond(Bond(2, 1, 3, BondOrder::Single));
        p.addBond(Bond(3, 3, 4, BondOrder::Single));
        p.addBond(Bond(4, 3, 5, BondOrder::Single));
        carbonyl.product = p;

        steps.append(carbonyl);
    }

    // Step 3: Acid-Catalyzed Carbonyl Addition (Image 1 Parity)
    // Ethanol + Protonated Acetone -> Hemiketal
    {
        MechanismStep hemiketal;
        hemiketal.name = "Acid-Catalyzed Carbonyl Addition";
        hemiketal.description = "Nucleophilic attack of ethanol lone pair on protonated carbonyl carbon; pi-electrons neutralize oxygen formal charge.";

        Molecule r;
        r.addAtom(Atom(1, "O", QPointF(180, 140))); // protonated O+
        r.atom(1)->setFormalCharge(1);
        r.addAtom(Atom(2, "C", QPointF(180, 200)));
        r.addAtom(Atom(3, "C", QPointF(120, 240)));
        r.addAtom(Atom(4, "C", QPointF(240, 240)));
        r.addBond(Bond(1, 1, 2, BondOrder::Double));
        r.addBond(Bond(2, 2, 3, BondOrder::Single));
        r.addBond(Bond(3, 2, 4, BondOrder::Single));

        // Ethanol
        r.addAtom(Atom(5, "O", QPointF(180, 310)));
        r.addAtom(Atom(6, "C", QPointF(130, 340)));
        r.addAtom(Atom(7, "C", QPointF(80, 320)));
        r.addBond(Bond(4, 5, 6, BondOrder::Single));
        r.addBond(Bond(5, 6, 7, BondOrder::Single));
        hemiketal.reactant = r;

        // Arrow 1: Ethanol O lone pair to C2
        GraphicObject a1(1, GraphicObjectType::CurvedArrow);
        a1.setPosition(QPointF(180, 305));
        a1.setEndPoint(QPointF(180, 205));
        a1.setControlPoint1(QPointF(150, 260));
        a1.setControlPoint2(QPointF(160, 230));

        // Arrow 2: C=O pi bond electrons to O+
        GraphicObject a2(2, GraphicObjectType::CurvedArrow);
        a2.setPosition(QPointF(180, 175));
        a2.setEndPoint(QPointF(180, 145));
        a2.setControlPoint1(QPointF(205, 170));
        a2.setControlPoint2(QPointF(200, 150));
        hemiketal.arrows = {a1, a2};

        steps.append(hemiketal);
    }

    // Step 4: E2 Bimolecular Elimination (Image 1 Parity)
    // Base deprotonation of beta-H with antiperiplanar Br leaving
    {
        MechanismStep e2;
        e2.name = "E2 Bimolecular Elimination";
        e2.description = "Base deprotonates beta-hydrogen; C-H bonding electrons form C=C double bond as bromide leaving group departs antiperiplanar.";

        Molecule r;
        r.addAtom(Atom(1, "O", QPointF(60, 170))); // :OH-
        r.atom(1)->setFormalCharge(-1);
        r.addAtom(Atom(2, "C", QPointF(170, 220))); // C_beta
        r.addAtom(Atom(3, "C", QPointF(240, 220))); // C_alpha
        r.addAtom(Atom(4, "Br", QPointF(270, 160))); // Leaving group
        r.addBond(Bond(1, 2, 3, BondOrder::Single));
        r.addBond(Bond(2, 3, 4, BondOrder::Single));
        e2.reactant = r;

        // Arrow 1: OH- attacking beta-H / C2
        GraphicObject a1(1, GraphicObjectType::CurvedArrow);
        a1.setPosition(QPointF(70, 170));
        a1.setEndPoint(QPointF(165, 215));
        a1.setControlPoint1(QPointF(110, 150));
        a1.setControlPoint2(QPointF(140, 170));

        // Arrow 2: C-H / beta electrons to C-C bond
        GraphicObject a2(2, GraphicObjectType::CurvedArrow);
        a2.setPosition(QPointF(170, 215));
        a2.setEndPoint(QPointF(205, 220));
        a2.setControlPoint1(QPointF(185, 200));
        a2.setControlPoint2(QPointF(195, 205));

        // Arrow 3: C-Br bond departing to Br
        GraphicObject a3(3, GraphicObjectType::CurvedArrow);
        a3.setPosition(QPointF(255, 190));
        a3.setEndPoint(QPointF(270, 165));
        a3.setControlPoint1(QPointF(280, 195));
        a3.setControlPoint2(QPointF(285, 175));
        e2.arrows = {a1, a2, a3};

        steps.append(e2);
    }

    // Step 5: Acid-Base Proton Transfer (Image 4 Parity)
    // CH3-O^- + H-Br -> CH3-O-H + Br^-
    {
        MechanismStep ab;
        ab.name = "Acid-Base Proton Transfer";
        ab.description = "Methoxide anion lone pair abstracts proton from hydrogen bromide; electrons collapse onto bromine yielding bromide ion.";

        Molecule r;
        r.addAtom(Atom(1, "O", QPointF(100, 200)));
        r.atom(1)->setFormalCharge(-1);
        r.addAtom(Atom(2, "C", QPointF(50, 200)));
        r.addBond(Bond(1, 1, 2, BondOrder::Single));

        r.addAtom(Atom(3, "Br", QPointF(240, 200)));
        ab.reactant = r;

        GraphicObject a1(1, GraphicObjectType::CurvedArrow);
        a1.setPosition(QPointF(105, 200));
        a1.setEndPoint(QPointF(180, 200));
        a1.setControlPoint1(QPointF(135, 160));
        a1.setControlPoint2(QPointF(160, 170));

        GraphicObject a2(2, GraphicObjectType::CurvedArrow);
        a2.setPosition(QPointF(190, 200));
        a2.setEndPoint(QPointF(235, 200));
        a2.setControlPoint1(QPointF(205, 170));
        a2.setControlPoint2(QPointF(225, 175));
        ab.arrows = {a1, a2};

        steps.append(ab);
    }

    // Step 6: Keto-Enol Tautomerism via Enolate Resonance (Images 6 & 7)
    {
        MechanismStep taut;
        taut.name = "Keto-Enol Tautomerism (Enolate Resonance)";
        taut.description = "Base deprotonation of alpha-carbon yields an enolate intermediate with delocalized negative charge between carbon and oxygen.";
        taut.reactant = ChemistryEngine::instance().fromSMILES("CC(=O)C");
        taut.product = ChemistryEngine::instance().fromSMILES("CC(=C)[O-]");

        GraphicObject a1(1, GraphicObjectType::CurvedArrow);
        a1.setPosition(QPointF(160, 220));
        a1.setEndPoint(QPointF(200, 200));
        a1.setControlPoint1(QPointF(180, 240));
        a1.setControlPoint2(QPointF(190, 230));

        GraphicObject a2(2, GraphicObjectType::CurvedArrow);
        a2.setPosition(QPointF(200, 180));
        a2.setEndPoint(QPointF(200, 140));
        a2.setControlPoint1(QPointF(220, 170));
        a2.setControlPoint2(QPointF(220, 150));
        taut.arrows = {a1, a2};

        steps.append(taut);
    }

    // Step 7: Carboxylic Acid Dissociation with Resonance (Image 3 Parity)
    {
        MechanismStep carb;
        carb.name = "Carboxylic Acid Deprotonation & Resonance";
        carb.description = "Water abstracts acidic proton yielding resonance-stabilized carboxylate anion [R-C(=O)O- <-> R-C(O-)=O] and hydronium.";
        carb.reactant = ChemistryEngine::instance().fromSMILES("CC(=O)O.O");
        carb.product = ChemistryEngine::instance().fromSMILES("CC(=O)[O-].[OH3+]");
        steps.append(carb);
    }

    return steps;
}

void MechanismEngine::alignReactionScheme(QList<Molecule> &reactants, GraphicObject &arrow,
                                          QList<Molecule> &products, double spacing) {
    double curX = 80.0;
    double targetCenterY = 240.0;

    // 1. Align and position reactants
    for (int i = 0; i < reactants.size(); ++i) {
        QRectF bounds = reactants[i].boundingRect();
        double shiftX = curX - bounds.left();
        double shiftY = targetCenterY - bounds.center().y();
        reactants[i].translate(QPointF(shiftX, shiftY));
        curX += bounds.width() + spacing;
    }

    // 2. Position reaction arrow
    double arrowLen = 100.0;
    arrow.setType(GraphicObjectType::CurvedArrow); // Or reaction arrow
    arrow.setPosition(QPointF(curX, targetCenterY));
    arrow.setEndPoint(QPointF(curX + arrowLen, targetCenterY));
    arrow.setControlPoint1(QPointF(curX + arrowLen * 0.3, targetCenterY));
    arrow.setControlPoint2(QPointF(curX + arrowLen * 0.7, targetCenterY));
    curX += arrowLen + spacing;

    // 3. Align and position products
    for (int i = 0; i < products.size(); ++i) {
        QRectF bounds = products[i].boundingRect();
        double shiftX = curX - bounds.left();
        double shiftY = targetCenterY - bounds.center().y();
        products[i].translate(QPointF(shiftX, shiftY));
        curX += bounds.width() + spacing;
    }
}

QList<ReactionScheme> MechanismEngine::getPredefinedSchemes() {
    QList<ReactionScheme> list;

    // Scheme 1: Carboxylic Acid Equilibrium (Image 3)
    {
        ReactionScheme sc;
        sc.name = "Carboxylic Acid Dissociation Scheme";
        sc.description = "Acetic acid + H2O <=> [Enclosed Carboxylate Resonance Contributors] -> Acetate + H3O+";
        sc.reactants = {ChemistryEngine::instance().fromSMILES("CC(=O)O"), ChemistryEngine::instance().fromSMILES("O")};
        sc.products = {ChemistryEngine::instance().fromSMILES("CC(=O)[O-]"), ChemistryEngine::instance().fromSMILES("[OH3+]")};
        sc.solvent = "H₂O";
        sc.temperature = "25 °C";

        ResonanceContributor c1;
        c1.label = "Contributor 1 (C=O top)";
        c1.structure = ChemistryEngine::instance().fromSMILES("CC(=O)[O-]");
        c1.isMajorContributor = true;

        ResonanceContributor c2;
        c2.label = "Contributor 2 (C=O right)";
        c2.structure = ChemistryEngine::instance().fromSMILES("CC([O-])=O");
        c2.isMajorContributor = true;

        sc.resonanceForms = {c1, c2};
        list.append(sc);
    }

    // Scheme 2: Keto-Enol Tautomerism (Images 6 & 7)
    {
        ReactionScheme sc;
        sc.name = "Keto-Enol Base-Catalyzed Tautomerism";
        sc.description = "Acetone + OH- <=> [Enolate Resonance Contributors: Carbanion <-> Alkoxide] -> Propen-2-ol + H2O";
        sc.reactants = {ChemistryEngine::instance().fromSMILES("CC(=O)C"), ChemistryEngine::instance().fromSMILES("[OH-]")};
        sc.products = {ChemistryEngine::instance().fromSMILES("CC(=C)O"), ChemistryEngine::instance().fromSMILES("O")};
        sc.catalyst = "KOH (cat.)";
        sc.solvent = "EtOH";
        sc.temperature = "Reflux";
        list.append(sc);
    }

    // Scheme 3: Conjugated Cyclohexadienone Cation Delocalization (Image 5)
    {
        ReactionScheme sc;
        sc.name = "Conjugated Cation 4-Box Resonance Delocalization";
        sc.description = "Cyclic dienone cation delocalizing positive charge across oxygen, ortho, and para carbon positions.";
        ResonanceContributor c1; c1.label = "O-Protonated Enone (C=O+)"; c1.structure = ChemistryEngine::instance().fromSMILES("CC1=CC(=[OH+])C=CC1");
        ResonanceContributor c2; c2.label = "Ortho-Carbocation (+)"; c2.structure = ChemistryEngine::instance().fromSMILES("CC1=CC(O)C=[CH+]C1");
        ResonanceContributor c3; c3.label = "Para-Carbocation (+)"; c3.structure = ChemistryEngine::instance().fromSMILES("CC1=[CH+]C(O)C=CC1");
        ResonanceContributor c4; c4.label = "Allylic Carbocation (+)"; c4.structure = ChemistryEngine::instance().fromSMILES("C[C+]1C=CC(O)=CC1");
        sc.resonanceForms = {c1, c2, c3, c4};
        list.append(sc);
    }

    return list;
}

} // namespace MolForge
