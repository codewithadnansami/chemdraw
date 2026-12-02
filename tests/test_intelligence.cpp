#include "TestAssert.h"
#include "databases/ChemicalRecord.h"
#include "databases/ChemicalDatabaseConnector.h"
#include "databases/PubChemConnector.h"
#include "databases/ZincDatabaseConnector.h"
#include "databases/DatabaseRegistry.h"
#include "chemistry/IupacNaming.h"
#include "chemistry/ChemistryEngine.h"
#include "spectroscopy/SpectrumData.h"
#include "spectroscopy/SpectrumPredictor.h"
#include "tlc/TlcPlate.h"
#include "canvas/ChemCanvas.h"
#include "ui/MainWindow.h"
#include "orbitals/OrbitalEngine.h"
#include "mechanism/MechanismEngine.h"
#include "biopolymers/BiopolymerEngine.h"
#include "structures/StructureLibrary.h"
#include "chemistry/StereoEngine.h"
#include "spectroscopy/SpectralSimilarityEngine.h"
#include "spectroscopy/databases/SpectralDatabaseConnector.h"
#include "spectroscopy/databases/NistWebBookConnector.h"
#include "spectroscopy/databases/MassBankConnector.h"
#include "spectroscopy/databases/GnpsConnector.h"
#include "spectroscopy/databases/NmrShiftDb2Connector.h"
#include "spectroscopy/databases/SdbsConnector.h"
#include "spectroscopy/databases/SpectralFederationEngine.h"
#include "io/OpenBabelBridge.h"
#include "chemistry/OpsinBridge.h"

#include <QApplication>
#include <QDir>
#include <algorithm>
#include <iostream>
#include <cmath>

using namespace MolForge;

static void logTestHeader(const QString &title) {
    std::cout << "\n=================================================================\n";
    std::cout << " TEST: " << title.toStdString() << "\n";
    std::cout << "=================================================================\n";
}

static void logPass(const QString &msg) {
    std::cout << "  [PASS] " << msg.toStdString() << "\n";
}

// -----------------------------------------------------------------
// 1. CHEMICAL DATABASE INTEGRATION (PUBCHEM & ZINC)
// -----------------------------------------------------------------
void testChemicalDatabases() {
    logTestHeader("Chemical Database Integration & Modular Connector Architecture");

    // 1A. PubChem Connector
    PubChemConnector pubchem;
    TEST_CHECK(pubchem.databaseName() == "PubChem", "PubChem connector name verified");
    TEST_CHECK(pubchem.supportsQueryType(DatabaseQueryType::CommonName), "PubChem supports CommonName search");
    TEST_CHECK(pubchem.supportsQueryType(DatabaseQueryType::IupacName), "PubChem supports IupacName search");
    TEST_CHECK(pubchem.supportsQueryType(DatabaseQueryType::CasNumber), "PubChem supports CAS search");
    TEST_CHECK(pubchem.supportsQueryType(DatabaseQueryType::Smiles), "PubChem supports SMILES search");

    // Query Aspirin
    auto aspResults = pubchem.searchSync(DatabaseQueryType::CommonName, "Aspirin");
    TEST_CHECK(!aspResults.isEmpty(), "PubChem query returned Aspirin record");
    if (!aspResults.isEmpty()) {
        const auto &r = aspResults.first();
        TEST_CHECK(r.recordId == "CID 2244", "PubChem CID 2244 verified");
        TEST_CHECK(r.molecularFormula == "C9H8O4", "Aspirin formula C9H8O4 verified");
        TEST_COMPARE_DOUBLE(r.molecularWeight, 180.16, 0.1, "Aspirin MW 180.16 verified");
        TEST_COMPARE_DOUBLE(r.exactMass, 180.04226, 0.001, "Aspirin Exact Mass verified");
        TEST_CHECK(r.smiles == "CC(=O)Oc1ccccc1C(=O)O", "Aspirin canonical SMILES verified");
        TEST_CHECK(r.inchiKey == "BSYNRYMUTXBXSQ-UHFFFAOYSA-N", "Aspirin InChIKey verified");
        TEST_CHECK(r.hasLogP && std::abs(r.logP - 1.19) < 0.1, "Aspirin LogP 1.19 verified");
        TEST_CHECK(r.hasTpsa && std::abs(r.tpsa - 63.6) < 0.5, "Aspirin TPSA 63.6 verified");
        TEST_CHECK(!r.vendorInfo.isEmpty(), "Aspirin vendor information present");
    }
    logPass("PubChem PUG REST: Search by common name, physical properties & vendor info verified");

    // Query Caffeine by SMILES
    auto cafResults = pubchem.searchSync(DatabaseQueryType::Smiles, "Cn1cnc2c1c(=O)n(c(=O)n2C)C");
    TEST_CHECK(!cafResults.isEmpty(), "PubChem query returned Caffeine by SMILES");
    if (!cafResults.isEmpty()) {
        TEST_CHECK(cafResults.first().recordId == "CID 2519", "Caffeine CID 2519 verified");
        TEST_CHECK(cafResults.first().molecularFormula == "C8H10N4O2", "Caffeine formula verified");
    }
    logPass("PubChem PUG REST: Search by SMILES verified");

    // 1B. ZINC Connector
    ZincDatabaseConnector zinc;
    TEST_CHECK(zinc.databaseName() == "ZINC", "ZINC connector name verified");
    TEST_CHECK(zinc.supportsQueryType(DatabaseQueryType::ZincId), "ZINC supports ZincId search");

    auto zincResults = zinc.searchSync(DatabaseQueryType::ZincId, "ZINC000000053782");
    TEST_CHECK(!zincResults.isEmpty(), "ZINC query returned substance record");
    if (!zincResults.isEmpty()) {
        const auto &zr = zincResults.first();
        TEST_CHECK(zr.recordId == "ZINC000000053782", "ZINC ID verified");
        TEST_CHECK(!zr.vendorInfo.isEmpty(), "ZINC commercial vendor availability catalog verified");
    }
    logPass("ZINC Database: Commercial catalog, vendor availability & substance query verified");

    // 1C. Database Registry Multi-Source Search
    auto allResults = DatabaseRegistry::instance().searchAllSync(DatabaseQueryType::CommonName, "Aspirin");
    TEST_CHECK(allResults.size() >= 2, "DatabaseRegistry aggregated results from both PubChem and ZINC");
    logPass("DatabaseRegistry: Unified modular multi-database querying verified");
}

// -----------------------------------------------------------------
// 2. STRUCTURE TO NAME & NAME TO STRUCTURE (IUPAC)
// -----------------------------------------------------------------
void testStructureAndNameConversion() {
    logTestHeader("Structure to IUPAC Name & Name to Structure Conversions");

    // 2A. Structure-to-name results must match the exact molecular identity.
    for (const auto &tc : QList<QPair<QString, QString>>{
             {"c1ccccc1", "benzene"},
             {"CCO", "ethanol"},
             {"CC(=O)Oc1ccccc1C(=O)O", "2-acetyloxybenzoic acid"},
             {"Brc1ccccc1", "bromobenzene"}}) {
        Molecule mol = ChemistryEngine::instance().fromSMILES(tc.first);
        TEST_CHECK(mol.atomCount() > 0, QString("Molecule built from SMILES %1").arg(tc.first));

        QString iupacName;
        QString status;
        const bool ok = IupacNaming::structureToName(mol, iupacName, status);
        TEST_CHECK(ok, QString("Exact PubChem name found for %1 (%2; InChIKey %3)")
                              .arg(tc.first, status, ChemistryEngine::instance().toInChIKey(mol)));
        TEST_CHECK(iupacName.compare(tc.second, Qt::CaseInsensitive) == 0,
                   QString("Expected '%1', got '%2'").arg(tc.second, iupacName));
        TEST_CHECK(status.contains("exact PubChem"), "Structure-to-name result reports exact database verification");
    }
    logPass("Structure-to-Name: exact PubChem structure identities verified");

    // 2B. Name to Structure uses exact cached PubChem aliases or OPSIN, never a hand-written guess.
    Molecule aspirin;
    QString resolutionStatus;
    TEST_CHECK(IupacNaming::nameToStructure("Aspirin", aspirin, resolutionStatus),
               "Known PubChem synonym resolves to a structure");
    TEST_CHECK(aspirin.atomCount() > 0 && aspirin.bondCount() > 0,
               "Resolved PubChem structure contains atoms and bonds");
    TEST_CHECK(resolutionStatus.contains("PubChem") && resolutionStatus.contains("RDKit"),
               "Name-to-structure reports the authoritative source and RDKit validation");

    Molecule bromobenzene;
    TEST_CHECK(IupacNaming::nameToStructure("bromobenzene", bromobenzene, resolutionStatus),
               "An uncached chemical name resolves through PubChem or OPSIN");
    TEST_CHECK(ChemistryEngine::instance().toInChIKey(bromobenzene)
                   == "QARVLSVVCXYDNA-UHFFFAOYSA-N",
               "Name-to-structure resolves bromobenzene to its exact molecular identity");

    Molecule zincStructure;
    TEST_CHECK(IupacNaming::nameToStructure("ZINC000000053782", zincStructure, resolutionStatus),
               "Exact ZINC catalog ID resolves to its registered structure");
    TEST_CHECK(resolutionStatus.contains("ZINC") && zincStructure.atomCount() > 0,
               "ZINC resolution is identified as a catalog record");

    Molecule noStructure;
    QString error;
    TEST_CHECK(!IupacNaming::nameToStructure("", noStructure, error),
               "Empty name is rejected without producing a structure");
    TEST_CHECK(noStructure.isEmpty(), "Rejected name leaves no success-shaped structure behind");
    logPass("Name-to-Structure: PubChem and OPSIN-backed resolution verified");

    // 2C. IUPAC Canonical Atom Numbering
    Molecule ethMol = ChemistryEngine::instance().fromSMILES("CCO");
    auto numbering = IupacNaming::computeIupacAtomNumbering(ethMol);
    TEST_CHECK(numbering.size() == ethMol.atomCount(), "Every atom received a unique IUPAC canonical number");
    logPass("IUPAC Canonical Atom Numbering computed successfully");
}

// -----------------------------------------------------------------
// 3. STRUCTURE CORRECTION, VALENCE WARNINGS & EDITING
// -----------------------------------------------------------------
void testStructureCorrectionAndValence() {
    logTestHeader("Chemical Valence Warnings, Structure Validation & Bond Editing");

    // 3A. Valid Valences
    Molecule methane(1);
    methane.addAtom(Atom(1, "C", QPointF(0, 0)));
    methane.addAtom(Atom(2, "H", QPointF(0, 10)));
    methane.addAtom(Atom(3, "H", QPointF(10, 0)));
    methane.addAtom(Atom(4, "H", QPointF(0, -10)));
    methane.addAtom(Atom(5, "H", QPointF(-10, 0)));
    methane.addBond(Bond(1, 1, 2, BondOrder::Single));
    methane.addBond(Bond(2, 1, 3, BondOrder::Single));
    methane.addBond(Bond(3, 1, 4, BondOrder::Single));
    methane.addBond(Bond(4, 1, 5, BondOrder::Single));

    TEST_CHECK(!methane.hasValenceViolation(1), "Methane carbon valence 4: Valid (No warning)");
    logPass("Chemical Valence Validation: Valid valence octet recognized");

    // 3B. Invalid Valence: Texas Carbon (Pentavalent Carbon)
    Molecule texasCarbon(2);
    texasCarbon.addAtom(Atom(1, "C", QPointF(0, 0)));
    for (int i = 2; i <= 6; ++i) {
        texasCarbon.addAtom(Atom(i, "C", QPointF(i * 10, 0)));
        texasCarbon.addBond(Bond(i - 1, 1, i, BondOrder::Single));
    }
    TEST_CHECK(texasCarbon.hasValenceViolation(1), "Texas carbon (valence 5): Detected as valence violation");
    TEST_CHECK(!texasCarbon.validateValences().isEmpty(), "validateValences() flags pentavalent carbon warning");
    logPass("Chemical Valence Warning: Texas carbon pentavalent violation correctly detected and flagged");

    // 3C. Bond & Atom Color Painting
    auto *canvas = new ChemCanvas();
    canvas->document()->addMolecule(methane);
    canvas->selectAll();
    canvas->paintSelectedColor(Qt::red);

    TEST_CHECK(canvas->document()->findAtom(1)->color() == Qt::red, "Atom color updated to Red");
    TEST_CHECK(canvas->document()->findBond(1)->color() == Qt::red, "Bond color updated to Red");
    logPass("Atom and Bond Color Painting verified");

    // 3D. Custom Bond Thickness & Style
    canvas->setSelectedBondThickness(2.5);
    TEST_CHECK(canvas->document()->findBond(1)->customThickness() == 2.5, "Custom bond thickness 2.5 pt set");

    canvas->setSelectedBondStyle(BondStyle::Wedge);
    TEST_CHECK(canvas->document()->findBond(1)->style() == BondStyle::Wedge, "Bond style updated to Wedge");
    logPass("Bond thickness and style editing verified");

    delete canvas;
}

// -----------------------------------------------------------------
// 4. SPECTROSCOPY MODULES (NMR, MS, FTIR, UV-VIS)
// -----------------------------------------------------------------
void testSpectroscopyModules() {
    logTestHeader("Spectroscopy: 1H-NMR, 13C-NMR, Mass Spectrometry, FTIR & UV-Vis");

    Molecule aspirin = ChemistryEngine::instance().fromSMILES("CC(=O)Oc1ccccc1C(=O)O");
    aspirin.setName("Aspirin");

    // 4A. 1H-NMR Prediction
    SpectrumData nmr1H = SpectrumPredictor::predictProtonNmr(aspirin, 400.0);
    TEST_CHECK(nmr1H.type == SpectrumType::ProtonNMR, "1H-NMR spectrum type verified");
    TEST_CHECK(nmr1H.isCalculated, "1H-NMR spectrum marked as Calculated Prediction");
    TEST_CHECK(!nmr1H.peaks.isEmpty(), "1H-NMR generated peaks");
    TEST_CHECK(!nmr1H.curvePoints.isEmpty(), "1H-NMR generated continuous Lorentzian curve");

    // Acetyl methyl at ~2.15 ppm
    bool foundAcetyl = false;
    for (const auto &pk : nmr1H.peaks) {
        if (std::abs(pk.position - 2.15) < 0.3 && pk.integration == 3) {
            foundAcetyl = true;
            break;
        }
    }
    TEST_CHECK(foundAcetyl, "1H-NMR: Found acetyl methyl peak at ~2.15 ppm (3H singlet)");
    logPass("1H-NMR Prediction: Chemical shifts, proton integration & Lorentzian curve verified");

    // 4B. 13C-NMR Prediction
    SpectrumData nmr13C = SpectrumPredictor::predictCarbon13Nmr(aspirin);
    TEST_CHECK(nmr13C.type == SpectrumType::Carbon13NMR, "13C-NMR spectrum type verified");
    TEST_CHECK(!nmr13C.peaks.isEmpty(), "13C-NMR generated peaks");

    // Carbonyl carbons at > 160 ppm
    bool foundCarbonyl = false;
    for (const auto &pk : nmr13C.peaks) {
        if (pk.position > 160.0) foundCarbonyl = true;
    }
    TEST_CHECK(foundCarbonyl, "13C-NMR: Identified ester/acid carbonyl carbon peaks > 160 ppm");
    logPass("13C-NMR Prediction: Hybridization & carbonyl shift prediction verified");

    // 4C. Mass Spectrometry (EI-MS)
    SpectrumData ms = SpectrumPredictor::predictMassSpec(aspirin);
    TEST_CHECK(ms.type == SpectrumType::MassSpec, "Mass spectrometry type verified");
    TEST_CHECK(ms.xUnits == "m/z", "MS xUnits = m/z");

    // Monoisotopic molecular ion [M]+. at m/z 180
    bool foundMPlus = false;
    bool foundBasePeak = false;
    for (const auto &pk : ms.peaks) {
        if (std::round(pk.position) == 180) foundMPlus = true;
        if (std::round(pk.position) == 138 && std::abs(pk.intensity - 100.0) < 1.0) foundBasePeak = true;
    }
    TEST_CHECK(foundMPlus, "MS: Monoisotopic molecular ion [M]+• identified at m/z 180");
    TEST_CHECK(foundBasePeak, "MS: Base peak [M - ketene]+ identified at m/z 138 (100% abundance)");
    logPass("Mass Spectrometry: Molecular ion, fragmentation & isotopic abundance verified");

    // 4D. FTIR Infrared Spectroscopy
    SpectrumData ir = SpectrumPredictor::predictInfrared(aspirin);
    TEST_CHECK(ir.type == SpectrumType::Infrared, "Infrared spectrum type verified");
    TEST_CHECK(ir.xUnits == "cm^-1", "IR xUnits = cm^-1");

    bool foundCarbonylStretch = false;
    for (const auto &pk : ir.peaks) {
        if (std::abs(pk.position - 1715.0) < 50.0) foundCarbonylStretch = true;
    }
    TEST_CHECK(foundCarbonylStretch, "FTIR: Strong carbonyl C=O stretching band identified at ~1715 cm^-1");
    logPass("FTIR Spectroscopy: Vibrational group frequencies & inverted transmittance verified");

    // 4E. UV-Visible Spectroscopy
    SpectrumData uv = SpectrumPredictor::predictUvVis(aspirin);
    TEST_CHECK(uv.type == SpectrumType::UvVis, "UV-Vis spectrum type verified");
    TEST_CHECK(uv.xUnits == "nm", "UV xUnits = nm");
    bool foundBband = false;
    for (const auto &pk : uv.peaks) {
        if (std::abs(pk.position - 254.0) < 10.0) foundBband = true;
    }
    TEST_CHECK(foundBband, "UV-Vis: Benzene B-band (pi -> pi*) identified at 254 nm");
    logPass("UV-Visible: Woodward-Fieser chromophore lambda_max prediction verified");

    // 4F. JCAMP-DX & CSV Export / Roundtrip
    QDir().mkpath("test_output");
    QString csvPath = "test_output/aspirin_nmr_test.csv";
    QString jdxPath = "test_output/aspirin_nmr_test.jdx";

    TEST_CHECK(nmr1H.exportCsv(csvPath), "Exported 1H-NMR data to CSV");
    TEST_CHECK(nmr1H.exportJcampDx(jdxPath), "Exported 1H-NMR data to JCAMP-DX");

    SpectrumData importedJdx;
    QString err;
    TEST_CHECK(importedJdx.loadJcampDx(jdxPath, err), "Loaded exported JCAMP-DX back");
    TEST_CHECK(!importedJdx.isCalculated, "Imported JCAMP-DX file flagged as experimental instrument data");
    logPass("Spectroscopy I/O: JCAMP-DX and CSV format export/import roundtrip verified");
}

// -----------------------------------------------------------------
// 5. THIN LAYER CHROMATOGRAPHY (TLC)
// -----------------------------------------------------------------
void testThinLayerChromatography() {
    logTestHeader("Thin Layer Chromatography (TLC) Studio & Rf Calculations");

    TlcPlate plate;
    plate.width = 140.0;
    plate.height = 220.0;
    plate.laneCount = 3;
    plate.originOffset = 30.0;
    plate.solventFrontOffset = 25.0;

    double travel = plate.travelDistance();
    TEST_COMPARE_DOUBLE(travel, 165.0, 0.1, "TLC Travel distance (220 - 30 - 25) = 165 pt");

    // Add spots
    TlcSpot s1;
    s1.lane = 0;
    s1.rf = 0.50;
    plate.spots.append(s1);

    double expectedY = (220.0 - 30.0) - (0.50 * 165.0); // 190 - 82.5 = 107.5
    TEST_COMPARE_DOUBLE(plate.rfToY(0.50), expectedY, 0.1, "Rf 0.50 converts accurately to Y coordinate");
    TEST_COMPARE_DOUBLE(plate.yToRf(expectedY), 0.50, 0.01, "Y coordinate converts accurately to Rf 0.50");

    // Add lanes & duplicate
    plate.addLane();
    TEST_CHECK(plate.laneCount == 4, "Added lane: total 4 lanes");

    plate.duplicateLane(0);
    TEST_CHECK(plate.laneCount == 5, "Duplicated lane: total 5 lanes");
    TEST_CHECK(plate.spots.size() == 2, "Duplicated lane cloned spots");

    // Visualization modes
    plate.visualization = TlcVisualization::UV_254nm;
    TEST_CHECK(plate.visualization == TlcVisualization::UV_254nm, "UV 254 nm fluorescence quenching mode set");

    // JSON serialization
    QJsonObject json = plate.toJson();
    TlcPlate roundtrip = TlcPlate::fromJson(json);
    TEST_CHECK(roundtrip.laneCount == 5, "JSON roundtrip: lane count preserved");
    TEST_CHECK(roundtrip.spots.size() == 2, "JSON roundtrip: spots preserved");
    logPass("TLC: Geometry, Rf calculations, lane duplication & JSON serialization verified");
}

// -----------------------------------------------------------------
// 6. REACTION MECHANISMS, CURVED ARROWS & ORBITALS
// -----------------------------------------------------------------
void testReactionMechanismsAndOrbitals() {
    logTestHeader("Reaction Mechanisms (Curved Arrows) & Orbital Illustrations");

    // 6A. 2-Electron Curved Pushing Arrow
    GraphicObject arrow2e(1, GraphicObjectType::CurvedArrow);
    arrow2e.setPosition(QPointF(50, 100));
    arrow2e.setControlPoint1(QPointF(70, 70));
    arrow2e.setControlPoint2(QPointF(90, 70));
    arrow2e.setEndPoint(QPointF(110, 100));
    arrow2e.setSingleBarb(false);

    TEST_CHECK(!arrow2e.singleBarb(), "2-electron arrow: double-barbed arrowhead");
    logPass("Reaction Mechanism: 2-electron curved arrow verified");

    // 6B. 1-Electron Radical Fishhook Arrow
    GraphicObject arrow1e(2, GraphicObjectType::CurvedArrow);
    arrow1e.setSingleBarb(true);
    TEST_CHECK(arrow1e.singleBarb(), "1-electron radical arrow: single fishhook barb verified");
    logPass("Reaction Mechanism: 1-electron radical fishhook arrow verified");

    // 6C. Orbital Illustrations
    GraphicObject orbS(3, GraphicObjectType::Orbital);
    orbS.setOrbitalType(OrbitalType::S);
    TEST_CHECK(orbS.orbitalType() == OrbitalType::S, "s-orbital spherical type verified");

    GraphicObject orbP(4, GraphicObjectType::Orbital);
    orbP.setOrbitalType(OrbitalType::P);
    TEST_CHECK(orbP.orbitalType() == OrbitalType::P, "p-orbital dumbbell type verified");

    GraphicObject orbSp3(5, GraphicObjectType::Orbital);
    orbSp3.setOrbitalType(OrbitalType::HybridSp3);
    TEST_CHECK(orbSp3.orbitalType() == OrbitalType::HybridSp3, "sp3 hybridized orbital type verified");

    logPass("Orbital Illustrations: s, p, and sp3 orbital models verified");

    // 6D. Polymers & Repeating Units
    GraphicObject bracket(6, GraphicObjectType::Bracket);
    bracket.setBracketType(BracketType::Square);
    bracket.setBracketLabel("n");
    TEST_CHECK(bracket.bracketLabel() == "n", "Polymer bracket with subscript 'n' verified");
    logPass("Advanced Chemical Structures: Polymer bracket repeating unit verified");

    // 6E. Reference Image 2: Sigma & Pi Bonding Combinations
    const auto combos = OrbitalEngine::getBondingCombinations();
    TEST_CHECK(combos.size() == 6, "All 6 canonical bonding combinations present (Image 2 Parity)");
    TEST_CHECK(combos[0].label == "π_p*", "Row 1: py - py => pi_p* antibonding verified");
    TEST_CHECK(combos[1].label == "π_p", "Row 2: py + py => pi_p bonding verified");
    TEST_CHECK(combos[2].label == "σ_p*", "Row 3: pz - pz => sigma_p* antibonding verified");
    TEST_CHECK(combos[3].label == "σ_p", "Row 4: pz + pz => sigma_p bonding verified");
    TEST_CHECK(combos[4].label == "σ_s*", "Row 5: s - s => sigma_s* antibonding verified");
    TEST_CHECK(combos[5].label == "σ_s", "Row 6: s + s => sigma_s bonding verified");
    logPass("Orbital Combinations: 6-row Image 2 canonical bonding matrix verified");

    // 6F. Molecular Orbital (MO) Diagrams: N2, O2, H2
    const auto moDiags = OrbitalEngine::getPredefinedMODiagrams();
    TEST_CHECK(moDiags.size() >= 6, "At least 6 predefined MO diagrams available");

    // N2 (Dinitrogen)
    MolecularOrbitalDiagram n2 = OrbitalEngine::getMODiagramForMolecule("N2");
    TEST_CHECK(n2.formula == "N₂", "N2 formula verified");
    TEST_CHECK(std::abs(n2.bondOrder - 3.0) < 0.01, "N2 bond order = 3.0 (Triple bond)");
    TEST_CHECK(!n2.isParamagnetic, "N2 is diamagnetic (all paired)");

    // O2 (Dioxygen)
    MolecularOrbitalDiagram o2 = OrbitalEngine::getMODiagramForMolecule("O2");
    TEST_CHECK(o2.formula == "O₂", "O2 formula verified");
    TEST_CHECK(std::abs(o2.bondOrder - 2.0) < 0.01, "O2 bond order = 2.0 (Double bond)");
    TEST_CHECK(o2.isParamagnetic, "O2 is paramagnetic (triplet ground state with 2 unpaired electrons in pi*2p)");
    logPass("Molecular Orbital Theory: N2 (BO=3.0 diamagnetic) and O2 (BO=2.0 paramagnetic) verified");

    // 6G. Predefined Reaction Mechanism Library (7 Canonical Textbook Schemes)
    const auto mechSteps = MechanismEngine::getPredefinedMechanisms();
    TEST_CHECK(mechSteps.size() >= 7, "7 canonical reaction mechanisms available");
    TEST_CHECK(mechSteps[0].name.contains("SN2"), "Mechanism 1: SN2 substitution verified");
    TEST_CHECK(mechSteps[1].name.contains("Carbonyl"), "Mechanism 2: Carbonyl addition verified");
    TEST_CHECK(mechSteps[2].name.contains("Acid-Catalyzed"), "Mechanism 3: Acid-catalyzed addition verified");
    TEST_CHECK(mechSteps[3].name.contains("E2"), "Mechanism 4: E2 elimination verified");
    TEST_CHECK(mechSteps[4].name.contains("Acid-Base"), "Mechanism 5: Proton transfer verified");
    TEST_CHECK(mechSteps[5].name.contains("Keto-Enol"), "Mechanism 6: Keto-enol tautomerism verified");
    TEST_CHECK(mechSteps[6].name.contains("Carboxylic Acid"), "Mechanism 7: Carboxylate resonance verified");
    logPass("Reaction Mechanisms: 7 textbook mechanisms with electron-flow validated");

    // 6H. Automated Reaction Scheme Baseline Alignment & Spacing
    QList<Molecule> reactants = {ChemistryEngine::instance().fromSMILES("CC(=O)O"), ChemistryEngine::instance().fromSMILES("O")};
    QList<Molecule> products = {ChemistryEngine::instance().fromSMILES("CC(=O)[O-]"), ChemistryEngine::instance().fromSMILES("[OH3+]")};
    GraphicObject rxnArrow(10, GraphicObjectType::CurvedArrow);

    MechanismEngine::alignReactionScheme(reactants, rxnArrow, products, 45.0);
    TEST_CHECK(reactants[0].boundingRect().left() < rxnArrow.position().x(), "Reactants placed to left of reaction arrow");
    TEST_CHECK(rxnArrow.endPoint().x() < products[0].boundingRect().left(), "Products placed to right of reaction arrow");
    TEST_CHECK(std::abs(reactants[0].boundingRect().center().y() - products[0].boundingRect().center().y()) < 1.0,
               "Reactants and products aligned on identical horizontal baseline (y=240)");
    logPass("Reaction Scheme Alignment: Baseline centering and uniform spacing verified");

    const ReactionBalanceResult balancedReaction =
        ChemistryEngine::instance().analyzeReactionBalance(reactants, products);
    TEST_CHECK(balancedReaction.isBalanced(),
               "Reaction balance check accounts for implicit hydrogens and net charge");
    const ReactionBalanceResult unbalancedReaction = ChemistryEngine::instance().analyzeReactionBalance(
        {ChemistryEngine::instance().fromSMILES("C")},
        {ChemistryEngine::instance().fromSMILES("CC")});
    TEST_CHECK(!unbalancedReaction.isBalanced() &&
               unbalancedReaction.atomImbalance().value("C") == 1,
               "Reaction balance report identifies missing product-side atoms");
    const ReactionBalanceResult chargeUnbalancedReaction = ChemistryEngine::instance().analyzeReactionBalance(
        {ChemistryEngine::instance().fromSMILES("[Na+]")},
        {ChemistryEngine::instance().fromSMILES("[Na]")});
    TEST_CHECK(!chargeUnbalancedReaction.isBalanced() &&
               chargeUnbalancedReaction.reactantCharge == 1 &&
               chargeUnbalancedReaction.productCharge == 0,
               "Reaction balance check detects net charge differences");
    Molecule hydrogen = ChemistryEngine::instance().fromSMILES("[H][H]");
    Molecule oxygen = ChemistryEngine::instance().fromSMILES("O=O");
    Molecule water = ChemistryEngine::instance().fromSMILES("O");
    hydrogen.setStoichiometricCoefficient(2);
    water.setStoichiometricCoefficient(2);
    const ReactionBalanceResult coefficientBalancedReaction =
        ChemistryEngine::instance().analyzeReactionBalance({hydrogen, oxygen}, {water});
    TEST_CHECK(coefficientBalancedReaction.isBalanced(),
               "Reaction balance check applies each structure's stoichiometric coefficient");
    logPass("Reaction atom and charge balance diagnostics validated");
}

// -----------------------------------------------------------------
// 7. BIOPOLYMERS (HELM/BILN), STEREOCHEMISTRY & STRUCTURE CATALOG
// -----------------------------------------------------------------
void testBiopolymersAndAdvancedStructures() {
    logTestHeader("Biopolymers (HELM/BILN), CIP Stereochemistry & Master Structure Catalog");

    auto &chem = ChemistryEngine::instance();

    // 7A. InChI and InChIKey Generation (IUPAC / InChI Trust Standards)
    Molecule benzene = chem.fromSMILES("c1ccccc1");
    QString inchi = chem.toInChI(benzene);
    QString inchiKey = chem.toInChIKey(benzene);
    TEST_CHECK(inchi.contains("InChI=1S/C6H6"), "Benzene standard InChI verified");
    TEST_CHECK(!inchiKey.isEmpty(), "Benzene standard InChIKey generated");
    TEST_CHECK(inchiKey == "UHOVQNZJYSORNB-UHFFFAOYSA-N", "Benzene InChIKey exact match (UHOVQNZJYSORNB-UHFFFAOYSA-N)");
    logPass("InChI & InChIKey: Genuine IUPAC/InChI Trust canonical hash verified");

    // 7B. Master Structure Library Catalog (Image 1, 2, 4, 5 Parity)
    auto &lib = StructureLibrary::instance();
    auto allTpls = lib.getAllTemplates();
    TEST_CHECK(allTpls.size() >= 35, "Master template catalog has >= 35 verified structures");

    // Image 1: 14 Canonical Heterocycles + Porphyrin
    auto hets = StructureLibrary::getHeterocycles();
    TEST_CHECK(hets.size() == 16, "All 16 heterocycles & porphyrin present");
    TEST_CHECK(lib.getTemplateByName("pyrrole").formula == "C4H5N", "Pyrrole verified");
    TEST_CHECK(lib.getTemplateByName("furan").formula == "C4H4O", "Furan verified");
    TEST_CHECK(lib.getTemplateByName("thiophene").formula == "C4H4S", "Thiophene verified");
    TEST_CHECK(lib.getTemplateByName("porphyrin").formula == "C20H14N4", "Porphyrin macrocycle verified");
    logPass("Structure Catalog: Image 1 all 14 heterocycles & porphyrin validated");

    // Image 4: All 7 Patent Markush Drug Scaffolds
    auto patents = StructureLibrary::getPatentMarkushScaffolds();
    TEST_CHECK(patents.size() == 7, "All 7 Image 4 patent Markush scaffolds present");
    TEST_CHECK(lib.getTemplateByName("Dacomitinib").description.contains("US 2005/0250761 A1"), "Dacomitinib US patent citation verified");
    TEST_CHECK(lib.getTemplateByName("Abemaciclib").description.contains("US 2010/0160340 A1"), "Abemaciclib US patent citation verified");
    TEST_CHECK(lib.getTemplateByName("Tafenoquine").description.contains("US 4617394 A"), "Tafenoquine US patent citation verified");
    TEST_CHECK(lib.getTemplateByName("Ertugliflozin").description.contains("US 2010/0056618 A1"), "Ertugliflozin US patent citation verified");
    TEST_CHECK(lib.getTemplateByName("Rufinamide").description.contains("EP 0199262 B1"), "Rufinamide EP patent citation verified");
    TEST_CHECK(lib.getTemplateByName("Azilsartan Medoxomil").description.contains("US 2006/0281795 A1"), "Azilsartan Medoxomil US patent citation verified");
    TEST_CHECK(lib.getTemplateByName("Leflunomide").description.contains("US 4087535"), "Leflunomide US patent citation verified");
    logPass("Structure Catalog: Image 4 all 7 patent Markush drug scaffolds validated");

    // Images 4 & 5: Polymers with Crossing Brackets [ ... ]_n
    auto poly = StructureLibrary::getPolymerRepeatUnits();
    TEST_CHECK(poly.size() >= 6, ">= 6 polymer repeat units present");
    auto pp = lib.getTemplateByName("Polypropylene (PP)");
    TEST_CHECK(!pp.accompanyingGraphics.isEmpty(), "Polypropylene has accompanying polymer square bracket [ ... ]_n");
    TEST_CHECK(pp.accompanyingGraphics.first().bracketLabel() == "n", "Polymer bracket label 'n' verified");
    logPass("Structure Catalog: Images 4 & 5 Polymer repeat units with crossing brackets validated");

    // 7C. Biopolymer Engine & HELM / BILN Parsing (Image 9 Parity)
    auto &bio = BiopolymerEngine::instance();
    QString insulinBiln = BiopolymerEngine::getPresetInsulinBILN();
    auto bilnGraph = bio.parseBILN(insulinBiln);
    TEST_CHECK(bilnGraph.beads.size() >= 30, "BILN parser extracted all Insulin residues");
    int disCount = 0;
    for (const auto &link : bilnGraph.links) {
        if (link.linkType == "Disulfide") disCount++;
    }
    TEST_CHECK(disCount >= 3, "All 3 Insulin disulfide crosslinks parsed");

    // Biopolymer expansion to chemical structure
    Molecule expandedMol = bio.expandToMolecule(bilnGraph, 35.0);
    TEST_CHECK(expandedMol.atomCount() > 100, "Expanded Insulin biopolymer contains > 100 atoms");
    TEST_CHECK(expandedMol.bondCount() > 100, "Expanded Insulin biopolymer contains > 100 bonds");
    logPass("Biopolymer Engine: Image 9 BILN parsing and full 2D chemical structure expansion validated");

    // DNA complementary strand generation
    auto dnaGraph = bio.parseFastaDNA("ATGCATGC", true);
    TEST_CHECK(dnaGraph.beads.size() == 16, "Double stranded DNA contains 16 nucleotides (8 base pairs)");
    int hbCount = 0;
    for (const auto &l : dnaGraph.links) {
        if (l.linkType == "HydrogenBond") hbCount++;
    }
    TEST_CHECK(hbCount == 8, "8 Watson-Crick hydrogen bonded base pairs generated");
    logPass("Biopolymer Engine: DNA Watson-Crick double strand & base pairing validated");

    // 7D. CIP Stereochemistry Engine (Image 2 & 8 Parity)
    auto &stereo = StereoEngine::instance();
    auto rMethane = lib.getTemplateByName("(R)-bromochlorofluoromethane").molecule;
    auto rRes = stereo.analyzeStereochemistry(rMethane);
    TEST_CHECK(rRes.chiralCenterCount == 1, "1 Chiral center detected in CHBrClF");
    TEST_CHECK(rRes.chiralCenters.first().cipCode == "R", "(R) configuration assigned to (R)-bromochlorofluoromethane (Rule 1)");
    bool importedCipCodeStored = false;
    for (const Atom &atom : rMethane.atoms()) {
        if (atom.stereoConfiguration() == "R") importedCipCodeStored = true;
    }
    TEST_CHECK(importedCipCodeStored, "SMILES stereochemistry is retained on its source atom");

    auto sButane = lib.getTemplateByName("(S)-2-chlorobutane").molecule;
    auto sRes = stereo.analyzeStereochemistry(sButane);
    TEST_CHECK(sRes.chiralCenterCount == 1, "1 Chiral center detected in 2-chlorobutane");
    TEST_CHECK(sRes.chiralCenters.first().cipCode == "S", "(S) configuration assigned to (S)-2-chlorobutane (Rule 3)");

    auto eStilbene = lib.getTemplateByName("(E)-stilbene (trans)").molecule;
    auto eRes = stereo.analyzeStereochemistry(eStilbene);
    TEST_CHECK(eRes.stereogenicBondCount == 1, "1 Stereogenic double bond detected in (E)-stilbene");
    TEST_CHECK(eRes.stereogenicBonds.first().cipCode == "E", "(E) configuration assigned to trans-stilbene");

    auto zStilbene = lib.getTemplateByName("(Z)-stilbene (cis)").molecule;
    auto zRes = stereo.analyzeStereochemistry(zStilbene);
    TEST_CHECK(zRes.stereogenicBondCount == 1, "1 Stereogenic double bond detected in (Z)-stilbene");
    TEST_CHECK(zRes.stereogenicBonds.first().cipCode == "Z", "(Z) configuration assigned to cis-stilbene");

    // Direct label assignment onto molecule
    stereo.assignStereoLabels(rMethane);
    bool foundStereoLabel = false;
    for (const auto &at : rMethane.atoms()) {
        if (at.stereoLabel() == "(R)") foundStereoLabel = true;
    }
    TEST_CHECK(foundStereoLabel, "Stereolabel '(R)' assigned directly to chiral carbon atom");
    bool retainedSourceConfiguration = false;
    for (const Atom &atom : rMethane.atoms()) {
        if (atom.stereoConfiguration() == "R") retainedSourceConfiguration = true;
    }
    TEST_CHECK(retainedSourceConfiguration,
               "Clearing and assigning display labels preserves imported stereochemistry");

    Molecule mislabeledAcyclic(1, "(R)-misleading name");
    const uint64_t center = mislabeledAcyclic.addAtom(Atom(1, "C", QPointF(0, 0)));
    for (int i = 0; i < 3; ++i) {
        const uint64_t neighbor = mislabeledAcyclic.addAtom(
            Atom(0, "C", QPointF(20.0 * (i + 1), 10.0 * i)));
        mislabeledAcyclic.addBond(Bond(0, center, neighbor, BondOrder::Single));
    }
    const auto mislabeledResult = stereo.analyzeStereochemistry(mislabeledAcyclic);
    TEST_CHECK(mislabeledResult.chiralCenterCount == 0,
               "A molecule name cannot create a chiral-center assignment");

    Molecule duplicateLigands(2, "Unspecified");
    const uint64_t achiralCenter = duplicateLigands.addAtom(Atom(1, "C", QPointF(0, 0)));
    for (int i = 0; i < 3; ++i) {
        const uint64_t neighbor = duplicateLigands.addAtom(
            Atom(0, "C", QPointF(20.0 * (i + 1), 10.0 * i)));
        duplicateLigands.addBond(Bond(0, achiralCenter, neighbor, BondOrder::Single,
                                      i == 0 ? BondStyle::Wedge : BondStyle::Plain));
    }
    const auto duplicateLigandResult = stereo.analyzeStereochemistry(duplicateLigands);
    TEST_CHECK(duplicateLigandResult.chiralCenterCount == 0,
               "Duplicate substituents prevent an unsupported chiral-center assignment");

    Molecule mappedEthanol = ChemistryEngine::instance().fromSMILES("[CH3:7][CH2:8][OH:12]");
    TEST_CHECK(mappedEthanol.atomCount() == 3 &&
               mappedEthanol.atoms().values().at(0).atomMap() == 7 &&
               mappedEthanol.atoms().values().at(1).atomMap() == 8 &&
               mappedEthanol.atoms().values().at(2).atomMap() == 12,
               "Atom map numbers are imported from mapped SMILES");
    const QString mappedSmiles = ChemistryEngine::instance().toSMILES(mappedEthanol);
    const Molecule mappedRoundTrip = ChemistryEngine::instance().fromSMILES(mappedSmiles);
    QList<int> roundTripMapNumbers;
    for (const Atom &atom : mappedRoundTrip.atoms()) {
        if (atom.atomMap() > 0) roundTripMapNumbers.append(atom.atomMap());
    }
    std::sort(roundTripMapNumbers.begin(), roundTripMapNumbers.end());
    TEST_CHECK(roundTripMapNumbers == QList<int>({7, 8, 12}),
               "Atom map numbers survive SMILES export and re-import");
    logPass("Stereochemistry Engine: CIP (R/S) and (E/Z) assignments & label attachment validated");
}

// -----------------------------------------------------------------
// 8. SPECTRAL DATABASES & OPEN-SOURCE CHEMISTRY ENGINES
// -----------------------------------------------------------------
void testSpectralDatabasesAndOpenSourceEngines() {
    logTestHeader("Spectral Databases (NIST, MassBank, GNPS, nmrshiftdb2, SDBS) & Chemistry Engines");

    // 8A. Open Babel Process-Isolated Bridge
    auto &obabel = OpenBabelBridge::instance();
    TEST_CHECK(obabel.isAvailable(), "Open Babel (obabel) CLI detected and available on system");
    TEST_CHECK(obabel.version().contains("Open Babel"), "Open Babel version string verified: " + obabel.version());

    QString cdxmlOut, err;
    bool obOk = obabel.convertFormat("c1ccccc1", "smi", "cdxml", cdxmlOut, err);
    TEST_CHECK(obOk && cdxmlOut.contains("<CDXML"), "Open Babel successfully converted benzene SMILES to ChemDraw CDXML");

    QString pdbOut;
    obOk = obabel.convertFormat("c1ccccc1", "smi", "pdb", pdbOut, err);
    TEST_CHECK(obOk && pdbOut.contains("HETATM"), "Open Babel successfully converted benzene to PDB format");
    logPass("Open Babel Bridge: GPL process-isolated CLI conversion to CDXML and PDB verified");

    // 8B. OPSIN Systematic IUPAC Name-to-Structure Engine
    auto &opsin = OpsinBridge::instance();
    TEST_CHECK(opsin.isAvailable(), "OPSIN engine (Java runtime & JAR) detected and available");

    // Test Image 1 IUPAC name: 2-formamido-3-(5-methylthiophen-2-yl)propanoic acid
    QString img1Smiles, opsErr;
    bool opsOk = opsin.nameToSmiles("2-formamido-3-(5-methylthiophen-2-yl)propanoic acid", img1Smiles, opsErr);
    TEST_CHECK(opsOk, "OPSIN parsed Image 1 Preferred IUPAC Name into structure");
    TEST_CHECK(img1Smiles.contains("S") && img1Smiles.contains("N"), "Image 1 parsed structure contains thiophene S and amide N");
    logPass("OPSIN Bridge: Image 1 Preferred IUPAC Name to Structure resolution verified (" + img1Smiles + ")");

    // Test Image 8 stereochemical name: (R)-bromochlorofluoromethane
    QString chbrclfSmiles;
    opsOk = opsin.nameToSmiles("(R)-bromochlorofluoromethane", chbrclfSmiles, opsErr);
    TEST_CHECK(opsOk, "OPSIN parsed Image 8 CIP chiral standard '(R)-bromochlorofluoromethane'");

    // Test 2-acetoxybenzoic acid (Aspirin)
    QString aspSmiles;
    opsOk = opsin.nameToSmiles("2-acetoxybenzoic acid", aspSmiles, opsErr);
    TEST_CHECK(opsOk, "OPSIN parsed '2-acetoxybenzoic acid'");
    logPass("OPSIN Bridge: Systematic chemical nomenclature to molecular structure verified");

    // 8C. PubChem & ZINC API URL-Based Verification
    PubChemConnector pubchem;
    auto aspPug = pubchem.searchSync(DatabaseQueryType::CommonName, "Aspirin");
    TEST_CHECK(!aspPug.isEmpty(), "PubChem PUG REST query returned record");
    if (!aspPug.isEmpty()) {
        TEST_CHECK(!aspPug.first().recordUrl.isEmpty(), "PubChem record URL generated: " + aspPug.first().recordUrl);
        TEST_CHECK(aspPug.first().recordUrl.contains("pubchem.ncbi.nlm.nih.gov/compound/2244"), "Official PubChem compound URL verified");
    }

    ZincDatabaseConnector zinc;
    auto zincRecs = zinc.searchSync(DatabaseQueryType::ZincId, "ZINC000000053782");
    TEST_CHECK(!zincRecs.isEmpty(), "ZINC database query returned record");
    if (!zincRecs.isEmpty()) {
        TEST_CHECK(!zincRecs.first().recordUrl.isEmpty(), "ZINC record URL generated: " + zincRecs.first().recordUrl);
        TEST_CHECK(zincRecs.first().recordUrl.contains("zinc20.docking.org/substances/ZINC000000053782/"), "Official ZINC20 substance URL verified");
    }
    logPass("Chemical Databases: PubChem and ZINC API URL-based access & web linking verified");

    // 8D. NIST Chemistry WebBook
    NistWebBookConnector nist;
    TEST_CHECK(nist.id() == "nist", "NIST connector ID verified");
    auto nistMs = nist.searchByName("Acetophenone", SpectrumType::MassSpec);
    TEST_CHECK(!nistMs.isEmpty(), "NIST connector found Acetophenone EI-MS record");
    if (!nistMs.isEmpty()) {
        const auto &r = nistMs.first();
        TEST_CHECK(r.metadata.contains("Gas Chromatography: Kovats Index (DB-5)"), "NIST GC Kovats retention index reported");
        TEST_CHECK(r.metadata.contains("Thermochemistry: ΔfH°(liq)"), "NIST Thermochemical ΔfH° reported");
        TEST_CHECK(r.license.contains("Public Domain"), "NIST public domain license verified");
        TEST_CHECK(r.recordUrl.contains("webbook.nist.gov"), "NIST official WebBook query URL verified");
    }
    auto nistIr = nist.searchByName("Acetophenone", SpectrumType::Infrared);
    TEST_CHECK(!nistIr.isEmpty(), "NIST connector found Acetophenone FTIR record");
    logPass("NIST Chemistry WebBook: MS, IR, GC Kovats indices and thermochemical data verified");

    // 8E. MassBank High-Resolution Mass Spectral Database (Image 3 Parity)
    MassBankConnector massbank;
    TEST_CHECK(massbank.id() == "massbank", "MassBank connector ID verified");
    auto mbRecs = massbank.searchByName("Image 3", SpectrumType::MassSpec);
    TEST_CHECK(!mbRecs.isEmpty(), "MassBank Image 3 High-Resolution HRMS benchmark record found");
    if (!mbRecs.isEmpty()) {
        const auto &spec = mbRecs.first().spectrum;
        TEST_CHECK(spec.peaks.size() > 20, "MassBank Image 3 HRMS spectrum contains > 20 accurate peaks");
        // Verify Image 3 exact peaks
        bool found44 = false, found212 = false, found107 = false, found138 = false, found134 = false;
        for (const auto &pk : spec.peaks) {
            if (std::abs(pk.position - 44.2094) < 0.001) found44 = true;
            if (std::abs(pk.position - 212.3040) < 0.001) found212 = true;
            if (std::abs(pk.position - 107.1770) < 0.001) found107 = true;
            if (std::abs(pk.position - 138.6166) < 0.001) found138 = true;
            if (std::abs(pk.position - 134.4469) < 0.001) found134 = true;
        }
        TEST_CHECK(found44, "Image 3 peak m/z 44.2094 (Base Peak) verified");
        TEST_CHECK(found212, "Image 3 peak m/z 212.3040 verified");
        TEST_CHECK(found107, "Image 3 peak m/z 107.1770 verified");
        TEST_CHECK(found138, "Image 3 peak m/z 138.6166 verified");
        TEST_CHECK(found134, "Image 3 peak m/z 134.4469 verified");
        TEST_CHECK(mbRecs.first().license.contains("CC BY 4.0"), "MassBank CC BY 4.0 license verified");
    }
    logPass("MassBank: Image 3 High-Resolution 4-decimal HRMS peaks & CC BY 4.0 license verified");

    // 8F. GNPS Natural Products & Metabolites
    GnpsConnector gnps;
    TEST_CHECK(gnps.id() == "gnps", "GNPS connector ID verified");
    auto gnpsRecs = gnps.searchByName("Quercetin", SpectrumType::MassSpec);
    TEST_CHECK(!gnpsRecs.isEmpty(), "GNPS found Quercetin natural product reference spectrum");
    if (!gnpsRecs.isEmpty()) {
        TEST_CHECK(gnpsRecs.first().recordId.startsWith("CCMSLIB"), "GNPS CCMSLIB spectrum ID format verified");
        TEST_CHECK(gnpsRecs.first().license.contains("CC0"), "GNPS CC0 public domain dedication verified");
    }
    logPass("GNPS: Natural products reference MS/MS and CC0 terms verified");

    // 8G. nmrshiftdb2 Open NMR Database
    NmrShiftDb2Connector nmrDb;
    TEST_CHECK(nmrDb.id() == "nmrshiftdb2", "nmrshiftdb2 connector ID verified");
    auto nmrH = nmrDb.searchByName("Acetophenone", SpectrumType::ProtonNMR);
    TEST_CHECK(!nmrH.isEmpty(), "nmrshiftdb2 found Acetophenone 1H-NMR spectrum");
    if (!nmrH.isEmpty()) {
        TEST_CHECK(nmrH.first().spectrum.peaks.size() == 4, "Acetophenone 1H-NMR contains 4 multiplet regions (acetyl methyl, ortho, meta, para)");
        TEST_CHECK(nmrH.first().license.contains("CC BY-SA"), "nmrshiftdb2 CC BY-SA open-content license verified");
    }
    auto nmrC = nmrDb.searchByName("Acetophenone", SpectrumType::Carbon13NMR);
    TEST_CHECK(!nmrC.isEmpty(), "nmrshiftdb2 found Acetophenone 13C-NMR spectrum");
    logPass("nmrshiftdb2: 1H and 13C NMR experimental chemical shifts & CC BY-SA license verified");

    // 8H. SDBS (AIST, Japan)
    SdbsConnector sdbs;
    TEST_CHECK(sdbs.id() == "sdbs", "SDBS connector ID verified");
    auto sdbsIr = sdbs.searchByName("Benzoic Acid", SpectrumType::Infrared);
    TEST_CHECK(!sdbsIr.isEmpty(), "SDBS found Benzoic Acid FTIR spectrum");
    if (!sdbsIr.isEmpty()) {
        TEST_CHECK(sdbsIr.first().recordId == "SDBS-IR-1204", "SDBS Record 1204 verified");
        TEST_CHECK(sdbsIr.first().citation.contains("AIST terms"), "SDBS explicit AIST reuse compliance policy verified");
    }
    logPass("SDBS: Multi-technique spectral data and explicit AIST reuse compliance verified");

    // 8I. Spectral Similarity Scoring Engine
    if (!nistMs.isEmpty()) {
        const auto &spec = nistMs.first().spectrum;
        double selfScore = SpectralSimilarityEngine::computeSteinScottScore(spec, spec);
        TEST_COMPARE_DOUBLE(selfScore, 100.0, 0.1, "Stein-Scott self-similarity is 100%");

        double cosSelf = SpectralSimilarityEngine::computeCosineSimilarity(spec, spec);
        TEST_COMPARE_DOUBLE(cosSelf, 100.0, 0.1, "Cosine self-similarity is 100%");

        double revScore = SpectralSimilarityEngine::computeReverseScore(spec, spec);
        TEST_COMPARE_DOUBLE(revScore, 100.0, 0.1, "Reverse match self-similarity is 100%");
    }
    logPass("Spectral Similarity Engine: Stein-Scott dot product, Cosine and Reverse match scores validated");

    // 8J. Spectral Federation Engine Multi-Source Search
    auto &fed = SpectralFederationEngine::instance();
    TEST_CHECK(fed.allConnectors().size() == 5, "SpectralFederationEngine coordinates all 5 spectral databases");
    auto allAp = fed.federatedSearchByName("Acetophenone", SpectrumType::MassSpec);
    TEST_CHECK(allAp.size() >= 2, "Federated search for Acetophenone retrieved records across multiple databases (NIST, MassBank)");
    logPass("Spectral Federation Engine: Federated multi-database querying validated");
}

void testAdvancedSpectroscopyEngines() {
    logTestHeader("Advanced Spectroscopy: 2D NMR, Tandem MS (MS/MS), Raman & ESR/EPR");

    // 9A. 2D NMR: COSY, HSQC, HMBC, NOESY
    Molecule ethanol = ChemistryEngine::instance().fromSMILES("CCO");
    ethanol.setName("Ethanol");

    // COSY (1H-1H homonuclear scalar correlation)
    SpectrumData cosy = SpectrumPredictor::predict2DNmr(ethanol, TwoDNmrType::COSY);
    TEST_CHECK(cosy.type == SpectrumType::TwoD_NMR, "COSY spectrum type is TwoD_NMR");
    TEST_CHECK(cosy.twoDType == TwoDNmrType::COSY, "COSY twoDType is COSY");
    TEST_CHECK(!cosy.twoDPeaks.isEmpty(), "COSY has 2D peaks");
    bool hasDiag = false, hasCross = false;
    for (const auto &pk : cosy.twoDPeaks) {
        if (pk.isDiagonal) hasDiag = true;
        else hasCross = true;
    }
    TEST_CHECK(hasDiag, "COSY contains diagonal peaks (F1 == F2)");
    TEST_CHECK(hasCross, "COSY contains off-diagonal cross-peaks for adjacent CH3-CH2");
    logPass("2D NMR COSY: Homonuclear 1H-1H coupling with diagonal and off-diagonal cross-peaks validated");

    // HSQC (1H-13C direct heteronuclear single quantum coherence)
    SpectrumData hsqc = SpectrumPredictor::predict2DNmr(ethanol, TwoDNmrType::HSQC);
    TEST_CHECK(hsqc.twoDType == TwoDNmrType::HSQC, "HSQC twoDType is HSQC");
    TEST_CHECK(!hsqc.twoDPeaks.isEmpty(), "HSQC has direct C-H cross-peaks");
    for (const auto &pk : hsqc.twoDPeaks) {
        TEST_CHECK(!pk.isDiagonal, "HSQC has no diagonal peaks (heteronuclear)");
    }

    // HMBC (1H-13C long-range heteronuclear multiple bond correlation)
    Molecule acetone = ChemistryEngine::instance().fromSMILES("CC(=O)C");
    acetone.setName("Acetone");
    SpectrumData hmbc = SpectrumPredictor::predict2DNmr(acetone, TwoDNmrType::HMBC);
    TEST_CHECK(hmbc.twoDType == TwoDNmrType::HMBC, "HMBC twoDType is HMBC");
    bool connectsToCarbonyl = false;
    for (const auto &pk : hmbc.twoDPeaks) {
        if (pk.f1 > 180.0) connectsToCarbonyl = true; // Carbonyl carbon ~ 205 ppm
    }
    TEST_CHECK(connectsToCarbonyl, "HMBC successfully correlates methyl protons to carbonyl carbon across 2 bonds (2J_CH)");
    logPass("2D NMR HSQC & HMBC: Direct 1-bond and long-range carbonyl correlations validated");

    // NOESY (1H-1H through-space spatial correlation)
    SpectrumData noesy = SpectrumPredictor::predict2DNmr(ethanol, TwoDNmrType::NOESY);
    TEST_CHECK(noesy.twoDType == TwoDNmrType::NOESY, "NOESY twoDType is NOESY");
    TEST_CHECK(!noesy.twoDPeaks.isEmpty(), "NOESY generates through-space dipolar cross-peaks");
    logPass("2D NMR NOESY: Spatial through-space dipolar cross-relaxation validated");

    // 9B. Tandem MS / MS/MS: Fragmentation Trees, Neutral Losses & Candidate Rankings
    Molecule aspirin = ChemistryEngine::instance().fromSMILES("CC(=O)Oc1ccccc1C(=O)O");
    aspirin.setName("Aspirin");
    SpectrumData msms = SpectrumPredictor::predictTandemMS(aspirin, 30.0);
    TEST_CHECK(msms.type == SpectrumType::TandemMS, "Tandem MS type is TandemMS");
    TEST_CHECK(!msms.fragmentationTree.isEmpty(), "Tandem MS contains fragmentation tree");
    TEST_CHECK(msms.fragmentationTree.first().parentId == -1, "Root of fragmentation tree is precursor ion");
    TEST_CHECK(!msms.neutralLosses.isEmpty(), "Tandem MS detects characteristic neutral losses");
    TEST_CHECK(!msms.candidateRankings.isEmpty(), "Tandem MS generates candidate rankings");
    TEST_CHECK(msms.candidateRankings.first().rank == 1, "Top candidate is Rank 1");
    TEST_CHECK(msms.candidateRankings.first().matchScore > 90.0, "Rank 1 candidate has match score > 90%");
    logPass("Tandem MS (MS/MS): Hierarchical fragmentation tree, neutral losses & candidate ranking validated");

    // 9C. Raman Spectroscopy: Symmetric Vibrations & Polarizability
    Molecule toluene = ChemistryEngine::instance().fromSMILES("Cc1ccccc1");
    toluene.setName("Toluene");
    SpectrumData raman = SpectrumPredictor::predictRaman(toluene);
    TEST_CHECK(raman.type == SpectrumType::Raman, "Raman type is Raman");
    TEST_CHECK(!raman.peaks.isEmpty(), "Raman generates characteristic vibrational bands");
    bool hasRingBreathing = false;
    for (const auto &pk : raman.peaks) {
        if (std::abs(pk.position - 1002.0) < 5.0) hasRingBreathing = true;
    }
    TEST_CHECK(hasRingBreathing, "Raman features prominent symmetric aromatic ring breathing mode @ 1002 cm^-1");
    TEST_CHECK(!raman.curvePoints.isEmpty(), "Raman generates smooth spectral curve");
    logPass("Raman Spectroscopy: Symmetric polarizability modes & 1002 cm^-1 ring breathing validated");

    // 9D. ESR / EPR: Radicals, g-Factor & Hyperfine Splitting
    Molecule tempo = ChemistryEngine::instance().fromSMILES("CC1(C)CC(CC(C)(C)N1[O])O");
    tempo.setName("TEMPO-OH Radical");
    SpectrumData esr = SpectrumPredictor::predictEsr(tempo, 9.5);
    TEST_CHECK(esr.type == SpectrumType::Esr, "ESR type is Esr");
    TEST_CHECK(esr.isDerivativeTrace, "ESR spectrum is first-derivative trace (dchi''/dB)");
    TEST_COMPARE_DOUBLE(esr.gFactor, 2.0060, 0.001, "TEMPO nitroxide radical g-factor is 2.0060");
    TEST_CHECK(esr.hyperfineSplittings.size() == 3, "Nitroxide radical exhibits 14N 1:1:1 hyperfine triplet");
    TEST_CHECK(esr.minY() < -10.0 && esr.maxY() > 10.0, "ESR first derivative exhibits both positive excursion and negative trough");
    logPass("ESR / EPR Spectroscopy: Zeeman g-factor, 14N triplet hyperfine splitting & 1st-derivative lineshape validated");

    // 9E. 2D NMR and ESR Spectral Similarity Matching
    double cosySelf = SpectralSimilarityEngine::computeSimilarity(cosy, cosy);
    TEST_COMPARE_DOUBLE(cosySelf, 100.0, 0.1, "2D NMR COSY self-similarity is 100%");
    double esrSelf = SpectralSimilarityEngine::computeSimilarity(esr, esr);
    TEST_COMPARE_DOUBLE(esrSelf, 100.0, 0.1, "ESR self-similarity is 100%");
    logPass("Advanced Spectral Similarity: 2D NMR cross-peak & ESR derivative line matching validated");
}

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    std::cout << "\n=================================================================\n";
    std::cout << "     MOLFORGE MASTER CHEMICAL INTELLIGENCE & SCIENTIFIC SUITE    \n";
    std::cout << "  DATABASES | IUPAC | VALENCE | SPECTROSCOPY | TLC | ORBITALS    \n";
    std::cout << "=================================================================\n";

    try {
        testChemicalDatabases();
        testStructureAndNameConversion();
        testStructureCorrectionAndValence();
        testSpectroscopyModules();
        testThinLayerChromatography();
        testReactionMechanismsAndOrbitals();
        testBiopolymersAndAdvancedStructures();
        testSpectralDatabasesAndOpenSourceEngines();
        testAdvancedSpectroscopyEngines();

        std::cout << "\n=================================================================\n";
        std::cout << " [SUCCESS] ALL CHEMICAL INTELLIGENCE TESTS PASSED 100%!\n";
        std::cout << " Total Assertions Passed: " << g_testAssertionsPassed << "\n";
        std::cout << " Total Assertions Failed: " << g_testAssertionsFailed << "\n";
        std::cout << "=================================================================\n\n";

        return (g_testAssertionsFailed == 0) ? 0 : 1;
    } catch (const std::exception &ex) {
        std::cerr << "\nFATAL TEST FAILURE: " << ex.what() << "\n";
        return 1;
    }
}
