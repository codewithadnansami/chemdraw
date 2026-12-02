#pragma once

#include <QString>
#include <QStringList>
#include <QList>
#include <QMap>
#include "model/Molecule.h"
#include "model/GraphicObject.h"

namespace MolForge {

enum class StructureCategory {
    HeterocyclesAromatic = 0,    // Image 1: Pyrrole, Furan, Thiophene, Pyridine, Quinoline, Indole...
    StereochemicalStandards = 1, // Image 2: (R/S) chiral centers, Fischer projections, E/Z
    PolymersRepeatUnits = 2,     // Images 4 & 5: Polypropylene, Polyethylene, Nylon, PTFE
    OrganometallicsCoordination = 3, // Ferrocene, Cisplatin, Porphyrin-Fe Heme, Octahedral
    BridgedCageCompounds = 4,    // Norbornane, Adamantane, Bicyclo[2.2.2]octane, Steroids
    PatentMarkushScaffolds = 5,  // Image 4: Dacomitinib, Abemaciclib, Tafenoquine, Ertugliflozin...
    InorganicStructures = 6,     // Diborane, Silanes, Polyphosphates
    QuerySubstructures = 7       // Generic R-groups, heteroatom wildcards (A, Q, X, M)
};

struct ChemicalTemplateItem {
    QString name;
    QString categoryName;
    StructureCategory category{StructureCategory::HeterocyclesAromatic};
    QString formula;
    QString smiles;
    QString description;
    Molecule molecule{0};
    QList<GraphicObject> accompanyingGraphics; // e.g. Polymer brackets, stereochemical labels
};

class StructureLibrary {
public:
    static StructureLibrary& instance();

    // 1. Template retrieval
    QList<ChemicalTemplateItem> getTemplatesByCategory(StructureCategory cat);
    QList<ChemicalTemplateItem> getAllTemplates();
    ChemicalTemplateItem getTemplateByName(const QString &name);

    // 2. Specific Chemical Categories
    // Image 1: 14 Canonical Heterocycles & Porphyrin Macrocycle
    static QList<ChemicalTemplateItem> getHeterocycles();

    // Image 2: Stereochemical Standards (R/S, E/Z, Fischer)
    static QList<ChemicalTemplateItem> getStereochemicalStandards();

    // Images 4 & 5: Polymers with Repeat Unit Brackets
    static QList<ChemicalTemplateItem> getPolymerRepeatUnits();

    // Organometallics & Coordination Complexes
    static QList<ChemicalTemplateItem> getOrganometallicsAndCoordination();

    // Bridged & Cage Ring Compounds
    static QList<ChemicalTemplateItem> getBridgedAndCageCompounds();

    // Image 4: Patent Markush Drug Scaffolds
    static QList<ChemicalTemplateItem> getPatentMarkushScaffolds();

    // Query & Generic Structures
    static QList<ChemicalTemplateItem> getQueryStructures();

private:
    StructureLibrary();
    QList<ChemicalTemplateItem> m_items;
    void initializeLibrary();
};

} // namespace MolForge
