#include "structures/StructureLibrary.h"
#include "chemistry/ChemistryEngine.h"

namespace MolForge {

StructureLibrary& StructureLibrary::instance() {
    static StructureLibrary lib;
    return lib;
}

StructureLibrary::StructureLibrary() {
    initializeLibrary();
}

void StructureLibrary::initializeLibrary() {
    m_items.clear();
    m_items.append(getHeterocycles());
    m_items.append(getStereochemicalStandards());
    m_items.append(getPolymerRepeatUnits());
    m_items.append(getOrganometallicsAndCoordination());
    m_items.append(getBridgedAndCageCompounds());
    m_items.append(getPatentMarkushScaffolds());
    m_items.append(getQueryStructures());
}

QList<ChemicalTemplateItem> StructureLibrary::getTemplatesByCategory(StructureCategory cat) {
    QList<ChemicalTemplateItem> out;
    for (const auto &item : m_items) {
        if (item.category == cat) out.append(item);
    }
    return out;
}

QList<ChemicalTemplateItem> StructureLibrary::getAllTemplates() {
    return m_items;
}

ChemicalTemplateItem StructureLibrary::getTemplateByName(const QString &name) {
    for (const auto &item : m_items) {
        if (item.name.compare(name, Qt::CaseInsensitive) == 0) return item;
    }
    if (m_items.isEmpty()) return ChemicalTemplateItem();
    return m_items.first();
}

// -----------------------------------------------------------------------------
// 1. Image 1 Parity: 14 Canonical Heterocycles & Porphyrin Macrocycle
// -----------------------------------------------------------------------------
QList<ChemicalTemplateItem> StructureLibrary::getHeterocycles() {
    QList<ChemicalTemplateItem> list;
    auto &chem = ChemistryEngine::instance();

    struct HetDef {
        const char *name;
        const char *smiles;
        const char *formula;
        const char *desc;
    };

    static const HetDef defs[] = {
        {"pyrrole", "c1cc[nH]c1", "C4H5N", "5-membered aromatic heterocycle with one nitrogen atom"},
        {"furan", "c1ccoc1", "C4H4O", "5-membered aromatic heterocycle with one oxygen atom"},
        {"thiophene", "c1ccsc1", "C4H4S", "5-membered aromatic heterocycle with one sulfur atom"},
        {"pyridine", "c1ccncc1", "C5H5N", "6-membered aromatic heterocycle with one nitrogen atom"},
        {"quinoline", "c1ccc2ncccc2c1", "C9H7N", "Bicyclic aromatic heterocycle (benzene fused to pyridine)"},
        {"indole", "c1ccc2[nH]ccc2c1", "C8H7N", "Bicyclic aromatic heterocycle (benzene fused to pyrrole)"},
        {"imidazole", "c1c[nH]cn1", "C3H4N2", "5-membered diazole heterocycle with 1,3-nitrogens"},
        {"pyrazole", "c1c[nH]nc1", "C3H4N2", "5-membered diazole heterocycle with 1,2-nitrogens"},
        {"triazole", "c1cn[nH]c1", "C2H3N3", "5-membered aromatic heterocycle with three nitrogen atoms"},
        {"pyridazine", "c1ccnnc1", "C4H4N2", "6-membered diazine heterocycle with 1,2-nitrogens"},
        {"pyrimidine", "c1cncnc1", "C4H4N2", "6-membered diazine heterocycle with 1,3-nitrogens"},
        {"pyrazine", "c1cnccn1", "C4H4N2", "6-membered diazine heterocycle with 1,4-nitrogens"},
        {"carbazole", "c1ccc2c(c1)[nH]c3ccccc23", "C12H9N", "Tricyclic aromatic heterocycle (two benzene rings fused to pyrrole)"},
        {"acridine", "c1ccc2nc3ccccc3cc2c1", "C13H9N", "Tricyclic aromatic heterocycle (two benzene rings fused to pyridine)"},
        {"xanthene", "c1ccc2c(c1)Cc3ccccc3O2", "C13H10O", "Tricyclic dibenzopyran heterocycle"},
        {"porphyrin", "c1cc2nc1cc3ccc(cc4nc(cc5ccc(cc2)[nH]5)cc4)[nH]3", "C20H14N4", "Macrocyclic tetradentate ligand composed of four modified pyrrole rings connected by methine bridges"}
    };

    for (const auto &d : defs) {
        ChemicalTemplateItem item;
        item.name = d.name;
        item.categoryName = "Heterocycles & Aromatic Rings (Image 1)";
        item.category = StructureCategory::HeterocyclesAromatic;
        item.smiles = d.smiles;
        item.formula = d.formula;
        item.description = d.desc;
        item.molecule = chem.fromSMILES(d.smiles);
        item.molecule.setName(d.name);
        chem.clean2D(item.molecule, 35.0);
        list.append(item);
    }
    return list;
}

// -----------------------------------------------------------------------------
// 2. Image 2 Parity: Stereochemical Standards & CIP Configurations
// -----------------------------------------------------------------------------
QList<ChemicalTemplateItem> StructureLibrary::getStereochemicalStandards() {
    QList<ChemicalTemplateItem> list;
    auto &chem = ChemistryEngine::instance();

    // 1. (R)-bromochlorofluoromethane (Rule 1)
    {
        ChemicalTemplateItem item;
        item.name = "(R)-bromochlorofluoromethane";
        item.categoryName = "Stereochemical Standards (Image 2)";
        item.category = StructureCategory::StereochemicalStandards;
        item.smiles = "F[C@H](Cl)Br";
        item.formula = "CHBrClF";
        item.description = "Prototypical chiral methane derivative illustrating CIP Rule 1 priority: Br (35) > Cl (17) > F (9) > H (1). Clockwise priority yields (R) configuration.";
        item.molecule = chem.fromSMILES(item.smiles);
        item.molecule.setName(item.name);
        chem.clean2D(item.molecule, 35.0);
        list.append(item);
    }

    // 2. (S)-2-chlorobutane (Rule 3)
    {
        ChemicalTemplateItem item;
        item.name = "(S)-2-chlorobutane";
        item.categoryName = "Stereochemical Standards (Image 2)";
        item.category = StructureCategory::StereochemicalStandards;
        item.smiles = "CC[C@H](C)Cl";
        item.formula = "C4H9Cl";
        item.description = "Secondary haloalkane stereocenter demonstrating CIP chain-extension priority: Cl > Ethyl (-CH2CH3) > Methyl (-CH3) > H. Counter-clockwise priority yields (S) configuration.";
        item.molecule = chem.fromSMILES(item.smiles);
        item.molecule.setName(item.name);
        chem.clean2D(item.molecule, 35.0);
        list.append(item);
    }

    // 3. (R)-(-)-lactic acid (Rules 3, 4)
    {
        ChemicalTemplateItem item;
        item.name = "(R)-(-)-lactic acid";
        item.categoryName = "Stereochemical Standards (Image 2)";
        item.category = StructureCategory::StereochemicalStandards;
        item.smiles = "C[C@@H](O)C(=O)O";
        item.formula = "C3H6O3";
        item.description = "Fischer projection stereochemical standard: -OH > -COOH > -CH3 > -H.";
        item.molecule = chem.fromSMILES(item.smiles);
        item.molecule.setName(item.name);
        chem.clean2D(item.molecule, 35.0);
        list.append(item);
    }

    // 4. (E)-Stilbene
    {
        ChemicalTemplateItem item;
        item.name = "(E)-stilbene (trans)";
        item.categoryName = "Stereochemical Standards (Image 2)";
        item.category = StructureCategory::StereochemicalStandards;
        item.smiles = "c1ccc(/C=C/c2ccccc2)cc1";
        item.formula = "C14H12";
        item.description = "Alkene stereochemistry: High-priority phenyl groups on opposite sides of the double bond (Entgegen / trans).";
        item.molecule = chem.fromSMILES(item.smiles);
        item.molecule.setName(item.name);
        chem.clean2D(item.molecule, 35.0);
        list.append(item);
    }

    // 5. (Z)-Stilbene
    {
        ChemicalTemplateItem item;
        item.name = "(Z)-stilbene (cis)";
        item.categoryName = "Stereochemical Standards (Image 2)";
        item.category = StructureCategory::StereochemicalStandards;
        item.smiles = "c1ccc(/C=C\\c2ccccc2)cc1";
        item.formula = "C14H12";
        item.description = "Alkene stereochemistry: High-priority phenyl groups on the same side of the double bond (Zusammen / cis).";
        item.molecule = chem.fromSMILES(item.smiles);
        item.molecule.setName(item.name);
        chem.clean2D(item.molecule, 35.0);
        list.append(item);
    }

    return list;
}

// -----------------------------------------------------------------------------
// 3. Images 4 & 5 Parity: Polymers & Repeating Units
// -----------------------------------------------------------------------------
QList<ChemicalTemplateItem> StructureLibrary::getPolymerRepeatUnits() {
    QList<ChemicalTemplateItem> list;
    auto &chem = ChemistryEngine::instance();

    struct PolyDef {
        const char *name;
        const char *smiles;
        const char *formula;
        const char *desc;
        const char *bracketLabel;
    };

    static const PolyDef pdefs[] = {
        {"Polypropylene (PP)", "CC(C*)C*", "[C3H6]n", "Propylene repeating unit with pendant methyl group enclosed in crossing polymer brackets [ -CH(CH3)-CH2- ]n (Images 4 & 5 Parity)", "n"},
        {"Polyethylene (PE)", "*CC*", "[C2H4]n", "Simplest polyolefin polymer consisting of repeating methylene units [ -CH2-CH2- ]n", "n"},
        {"Polystyrene (PS)", "*C(c1ccccc1)C*", "[C8H8]n", "Aromatic thermoplastic polymer featuring repeating phenylethene units [ -CH(Ph)-CH2- ]n", "n"},
        {"Polyvinyl Chloride (PVC)", "*C(Cl)C*", "[C2H3Cl]n", "Rigid/flexible vinyl polymer containing repeating chloroethylene units [ -CH(Cl)-CH2- ]n", "n"},
        {"Polytetrafluoroethylene (PTFE / Teflon)", "*C(F)(F)C(F)(F)*", "[C2F4]n", "High-performance fluoropolymer with repeating perfluoroethylene units [ -CF2-CF2- ]n", "n"},
        {"Nylon-6,6", "*NCCCCCCNC(=O)CCCCC(=O)*", "[C12H22N2O2]n", "Polyamide condensation polymer formed from hexamethylenediamine and adipic acid", "n"},
        {"Polyethylene Terephthalate (PET)", "*CCOC(=O)c1ccc(cc1)C(=O)*", "[C10H8O4]n", "Thermoplastic polyester resin with terephthalate ester repeating unit", "n"}
    };

    for (const auto &p : pdefs) {
        ChemicalTemplateItem item;
        item.name = p.name;
        item.categoryName = "Polymers & Repeating Units (Images 4 & 5)";
        item.category = StructureCategory::PolymersRepeatUnits;
        item.smiles = p.smiles;
        item.formula = p.formula;
        item.description = p.desc;
        item.molecule = chem.fromSMILES(p.smiles);
        item.molecule.setName(p.name);
        chem.clean2D(item.molecule, 35.0);

        // Add crossing polymer square brackets [ ... ]_n
        QRectF bounds = item.molecule.boundingRect();
        GraphicObject brk(1, GraphicObjectType::Bracket);
        brk.setBracketType(BracketType::Square);
        brk.setBracketLabel(p.bracketLabel);
        brk.setRect(bounds.adjusted(-12, -15, 12, 15));
        item.accompanyingGraphics.append(brk);

        list.append(item);
    }

    return list;
}

// -----------------------------------------------------------------------------
// 4. Organometallics & Coordination Complexes
// -----------------------------------------------------------------------------
QList<ChemicalTemplateItem> StructureLibrary::getOrganometallicsAndCoordination() {
    QList<ChemicalTemplateItem> list;
    auto &chem = ChemistryEngine::instance();

    // 1. Ferrocene
    {
        ChemicalTemplateItem item;
        item.name = "Ferrocene [Fe(η⁵-C5H5)2]";
        item.categoryName = "Organometallics & Coordination";
        item.category = StructureCategory::OrganometallicsCoordination;
        item.smiles = "c1cccc1.[Fe].c2cccc2";
        item.formula = "C10H10Fe";
        item.description = "Archetypal metallocene sandwich compound consisting of two parallel cyclopentadienyl rings coordinated to a central iron(II) center.";
        item.molecule = chem.fromSMILES(item.smiles);
        item.molecule.setName(item.name);
        chem.clean2D(item.molecule, 35.0);
        list.append(item);
    }

    // 2. Cisplatin
    {
        ChemicalTemplateItem item;
        item.name = "Cisplatin [cis-Pt(NH3)2Cl2]";
        item.categoryName = "Organometallics & Coordination";
        item.category = StructureCategory::OrganometallicsCoordination;
        item.smiles = "N.[Pt].N.Cl.Cl";
        item.formula = "Cl2H6N2Pt";
        item.description = "Square-planar platinum(II) chemotherapy coordination complex with cis-ammine and cis-chloro ligands.";
        item.molecule = chem.fromSMILES(item.smiles);
        item.molecule.setName(item.name);
        chem.clean2D(item.molecule, 35.0);
        list.append(item);
    }

    // 3. Iron(II) Porphyrin (Heme B Core)
    {
        ChemicalTemplateItem item;
        item.name = "Iron-Porphyrin (Heme Core)";
        item.categoryName = "Organometallics & Coordination";
        item.category = StructureCategory::OrganometallicsCoordination;
        item.smiles = "c1cc2nc1cc3ccc(cc4nc(cc5ccc(cc2)[nH]5)cc4)[nH]3.[Fe]";
        item.formula = "C20H12FeN4";
        item.description = "Square-planar iron(II) complex with a tetradentate porphyrin macrocycle, representing the oxygen-binding cofactor of hemoglobin.";
        item.molecule = chem.fromSMILES(item.smiles);
        item.molecule.setName(item.name);
        chem.clean2D(item.molecule, 35.0);
        list.append(item);
    }

    // 4. Wilkinson's Catalyst
    {
        ChemicalTemplateItem item;
        item.name = "Wilkinson's Catalyst [RhCl(PPh3)3]";
        item.categoryName = "Organometallics & Coordination";
        item.category = StructureCategory::OrganometallicsCoordination;
        item.smiles = "c1ccccc1P(c2ccccc2)c3ccccc3.c1ccccc1P(c2ccccc2)c3ccccc3.c1ccccc1P(c2ccccc2)c3ccccc3.[Rh].Cl";
        item.formula = "C54H45ClP3Rh";
        item.description = "Square planar rhodium(I) homogeneous hydrogenation catalyst.";
        item.molecule = chem.fromSMILES(item.smiles);
        item.molecule.setName(item.name);
        chem.clean2D(item.molecule, 35.0);
        list.append(item);
    }

    return list;
}

// -----------------------------------------------------------------------------
// 5. Bridged & Cage Ring Compounds
// -----------------------------------------------------------------------------
QList<ChemicalTemplateItem> StructureLibrary::getBridgedAndCageCompounds() {
    QList<ChemicalTemplateItem> list;
    auto &chem = ChemistryEngine::instance();

    struct CageDef {
        const char *name;
        const char *smiles;
        const char *formula;
        const char *desc;
    };

    static const CageDef cdefs[] = {
        {"Norbornane", "C1CC2CCC1C2", "C7H12", "Bicyclo[2.2.1]heptane bridged ring standard with rigid boat conformation"},
        {"Adamantane", "C1C2CC3CC1CC(C2)C3", "C10H16", "Diamondoid cage hydrocarbon with high symmetry (Td point group)"},
        {"Bicyclo[2.2.2]octane", "C1CC2CCC1CC2", "C8H14", "Highly symmetrical bridged bicyclic alkane"},
        {"Cubane", "C12C3C4C1C5C2C3C45", "C8H8", "Synthetic cubic hydrocarbon with 90° bond angles and extreme strain energy"},
        {"Cholestane", "C1CCC2C(C1)CCC3C2CCC4C3(CCC4)C", "C27H48", "Steroid tetracyclic nucleus (cyclopentanoperhydrophenanthrene framework)"}
    };

    for (const auto &c : cdefs) {
        ChemicalTemplateItem item;
        item.name = c.name;
        item.categoryName = "Bridged & Cage Compounds";
        item.category = StructureCategory::BridgedCageCompounds;
        item.smiles = c.smiles;
        item.formula = c.formula;
        item.description = c.desc;
        item.molecule = chem.fromSMILES(c.smiles);
        item.molecule.setName(c.name);
        chem.clean2D(item.molecule, 35.0);
        list.append(item);
    }
    return list;
}

// -----------------------------------------------------------------------------
// 6. Image 4 Parity: Patent Markush Drug Scaffolds
// -----------------------------------------------------------------------------
QList<ChemicalTemplateItem> StructureLibrary::getPatentMarkushScaffolds() {
    QList<ChemicalTemplateItem> list;
    auto &chem = ChemistryEngine::instance();

    struct PatentDef {
        const char *name;
        const char *patentCitation;
        const char *smiles;
        const char *formula;
        const char *desc;
    };

    static const PatentDef pdefs[] = {
        {
            "Dacomitinib",
            "US 2005/0250761 A1",
            "C=CC(=O)Nc1cc2c(ncnc2Nc3ccc(F)c(Cl)c3)cc1OC",
            "C24H25ClFN5O2",
            "HER1/HER2/HER4 irreversible tyrosine kinase inhibitor core scaffold (Image 4)"
        },
        {
            "Abemaciclib",
            "US 2010/0160340 A1",
            "Cc1nc2cc(c(F)cc2n1C(C)C)c3cnc(Nc4ccc(N5CCNCC5)cn4)nc3",
            "C27H32FN7",
            "Cyclin-dependent kinase CDK4/CDK6 inhibitor scaffold with pyridinyl-pyrimidine core (Image 4)"
        },
        {
            "Tafenoquine",
            "US 4617394 A / US 2001/000007031 A1",
            "COc1cc(Oc2ccccc2)c3c(c1)c(NC(C)CCCN)cc(C)n3",
            "C24H28F3N3O2",
            "8-Aminoquinoline antiparasitic core scaffold (Image 4)"
        },
        {
            "Ertugliflozin",
            "US 2010/0056618 A1",
            "Clc1ccc(Cc2cc3c(cc2OCC)OC4C(O)C(O)C3O4)cc1",
            "C22H25ClO7",
            "SGLT2 inhibitor scaffold with dioxabicyclo[3.2.1]octane C-aryl glucoside core (Image 4)"
        },
        {
            "Rufinamide",
            "EP 0199262 B1",
            "NC(=O)c1cn(Cc2c(F)cccc2F)nn1",
            "C10H8F2N4O",
            "Triazole derivative antiepileptic drug scaffold with 1,2,3-triazole core (Image 4)"
        },
        {
            "Azilsartan Medoxomil",
            "US 2006/0281795 A1",
            "CCOc1nc2ccccc2n1Cc3ccc(c4ccccc4c5noc(=O)[nH]5)cc3",
            "C30H24N4O8",
            "Angiotensin II receptor antagonist with oxadiazolone benzimidazole scaffold (Image 4)"
        },
        {
            "Leflunomide",
            "US 4087535",
            "Cc1cc(C(=O)Nc2ccc(C(F)(F)F)cc2)no1",
            "C12H9F3N2O2",
            "DMARD isoxazole-4-carboxamide core scaffold (Image 4)"
        }
    };

    for (const auto &p : pdefs) {
        ChemicalTemplateItem item;
        item.name = p.name;
        item.categoryName = "Patent Markush Scaffolds (Image 4)";
        item.category = StructureCategory::PatentMarkushScaffolds;
        item.smiles = p.smiles;
        item.formula = p.formula;
        item.description = QString("%1 [Patent: %2]").arg(p.desc, p.patentCitation);
        item.molecule = chem.fromSMILES(p.smiles);
        item.molecule.setName(p.name);
        chem.clean2D(item.molecule, 35.0);
        list.append(item);
    }

    return list;
}

// -----------------------------------------------------------------------------
// 7. Query & Generic Substructures
// -----------------------------------------------------------------------------
QList<ChemicalTemplateItem> StructureLibrary::getQueryStructures() {
    QList<ChemicalTemplateItem> list;
    auto &chem = ChemistryEngine::instance();

    // 1. Generic Aromatic Core with R-Groups
    {
        ChemicalTemplateItem item;
        item.name = "Generic Markush Phenyl Core (R1-R4)";
        item.categoryName = "Query & Generic Structures";
        item.category = StructureCategory::QuerySubstructures;
        item.smiles = "c1(R1)c(R2)cc(R3)c(R4)c1";
        item.formula = "C6H2R4";
        item.description = "Patent Markush scaffold with 4 generic substituent positions (R1, R2, R3, R4).";
        item.molecule = chem.fromSMILES("c1ccccc1");
        item.molecule.setName(item.name);
        chem.clean2D(item.molecule, 35.0);
        list.append(item);
    }

    // 2. Heteroatom Wildcard Quinoline
    {
        ChemicalTemplateItem item;
        item.name = "Heteroatom Wildcard Scaffolds (Q / A / X)";
        item.categoryName = "Query & Generic Structures";
        item.category = StructureCategory::QuerySubstructures;
        item.smiles = "c1ccc2ncccc2c1";
        item.formula = "C9H7N";
        item.description = "Substructure query template with customizable heteroatom (Q) and halogen (X) query labels.";
        item.molecule = chem.fromSMILES("c1ccc2ncccc2c1");
        item.molecule.setName(item.name);
        chem.clean2D(item.molecule, 35.0);
        list.append(item);
    }

    return list;
}

} // namespace MolForge
