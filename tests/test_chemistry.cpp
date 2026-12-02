#include <iostream>
#include <cmath>
#include "TestAssert.h"
#include "model/Atom.h"
#include "model/Bond.h"
#include "model/Molecule.h"
#include "model/Reaction.h"
#include "model/GraphicObject.h"
#include "model/Document.h"
#include "chemistry/ChemistryEngine.h"
#include "chemistry/PeriodicTable.h"
#include "io/MolFileWriter.h"

using namespace MolForge;

void testPeriodicTable() {
    std::cout << "[TEST 1] PeriodicTable lookup... ";
    const auto &pt = PeriodicTable::instance();
    const auto *c = pt.get("C");
    TEST_CHECK(c != nullptr, "Periodic table contains Carbon");
    TEST_CHECK(c->atomicNumber == 6, "Carbon atomic number is 6");
    TEST_COMPARE_DOUBLE(c->atomicMass, 12.011, 0.01, "Carbon atomic mass is 12.011");

    const auto *o = pt.get(8);
    TEST_CHECK(o != nullptr, "Periodic table contains Oxygen Z=8");
    TEST_CHECK(o->symbol == "O", "Oxygen symbol is O");
    std::cout << "PASSED\n";
}

void testMoleculeModel() {
    std::cout << "[TEST 2] Molecule model, valences, and formula... ";
    Molecule ethanol(1, "Ethanol");
    uint64_t c1 = ethanol.addAtom(Atom(0, "C", QPointF(0, 0)));
    uint64_t c2 = ethanol.addAtom(Atom(0, "C", QPointF(30, 0)));
    uint64_t o = ethanol.addAtom(Atom(0, "O", QPointF(60, 20)));

    ethanol.addBond(Bond(0, c1, c2, BondOrder::Single));
    ethanol.addBond(Bond(0, c2, o, BondOrder::Single));

    TEST_CHECK(ethanol.atomCount() == 3, "Ethanol has 3 atoms");
    TEST_CHECK(ethanol.bondCount() == 2, "Ethanol has 2 bonds");

    TEST_CHECK(ethanol.implicitHydrogens(c1) == 3, "C1 has 3 implicit H");
    TEST_CHECK(ethanol.implicitHydrogens(c2) == 2, "C2 has 2 implicit H");
    TEST_CHECK(ethanol.implicitHydrogens(o) == 1, "O has 1 implicit H");

    QString form = ethanol.formula();
    TEST_CHECK(form == "C2H6O", "Ethanol formula is C2H6O");

    double mw = ethanol.molecularWeight();
    TEST_COMPARE_DOUBLE(mw, 46.068, 0.05, "Ethanol MW is 46.068");

    std::cout << "PASSED (Formula: " << form.toStdString() << ", MW: " << mw << ")\n";
}

void testAromaticBenzene() {
    std::cout << "[TEST 3] Benzene ring and molecular weight... ";
    Molecule benzene(2, "Benzene");
    QList<uint64_t> ids;
    for (int i = 0; i < 6; ++i) {
        ids.append(benzene.addAtom(Atom(0, "C", QPointF(i * 10, (i % 2) * 10))));
    }
    for (int i = 0; i < 6; ++i) {
        BondOrder bo = (i % 2 == 0) ? BondOrder::Double : BondOrder::Single;
        benzene.addBond(Bond(0, ids[i], ids[(i + 1) % 6], bo));
    }

    TEST_CHECK(benzene.atomCount() == 6, "Benzene has 6 carbons");
    TEST_CHECK(benzene.bondCount() == 6, "Benzene has 6 bonds");

    for (uint64_t id : ids) {
        TEST_CHECK(benzene.implicitHydrogens(id) == 1, "Each benzene carbon has 1 implicit H");
    }

    QString form = benzene.formula();
    TEST_CHECK(form == "C6H6", "Benzene formula is C6H6");
    double mw = benzene.molecularWeight();
    TEST_COMPARE_DOUBLE(mw, 78.114, 0.05, "Benzene MW is 78.114");

    auto rings = benzene.findRings();
    TEST_CHECK(rings.size() >= 1, "Benzene ring detected");
    TEST_CHECK(rings.first().size() == 6, "Ring size is 6");

    std::cout << "PASSED (Formula: " << form.toStdString() << ", MW: " << mw << ", Rings: " << rings.size() << ")\n";
}

void testValenceWarnings() {
    std::cout << "[TEST 4] Valence violation detection (hypervalent carbon)... ";
    Molecule texasCarbon(3, "Texas Carbon");
    uint64_t center = texasCarbon.addAtom(Atom(0, "C", QPointF(0, 0)));
    for (int i = 0; i < 5; ++i) {
        uint64_t leg = texasCarbon.addAtom(Atom(0, "C", QPointF(i * 10, 20)));
        texasCarbon.addBond(Bond(0, center, leg, BondOrder::Single));
    }

    auto warnings = texasCarbon.validateValences();
    TEST_CHECK(!warnings.isEmpty(), "Texas carbon detected as valence violation");
    std::cout << "PASSED (" << warnings.first().toStdString() << ")\n";
}

void testMolFileRoundTrip() {
    std::cout << "[TEST 5] MDL Molfile V2000 write and read... ";
    Molecule original(4, "Water");
    uint64_t o = original.addAtom(Atom(0, "O", QPointF(0, 0)));
    uint64_t h1 = original.addAtom(Atom(0, "H", QPointF(-20, 20)));
    uint64_t h2 = original.addAtom(Atom(0, "H", QPointF(20, 20)));
    original.addBond(Bond(0, o, h1, BondOrder::Single));
    original.addBond(Bond(0, o, h2, BondOrder::Single));

    QString molStr = MolFileWriter::writeMolString(original);
    TEST_CHECK(molStr.contains("V2000"), "Molfile contains V2000 header");
    TEST_CHECK(molStr.contains("M  END"), "Molfile contains M END terminator");

    Molecule loaded = MolFileWriter::readMolString(molStr);
    TEST_CHECK(loaded.atomCount() == 3, "Loaded water has 3 atoms");
    TEST_CHECK(loaded.bondCount() == 2, "Loaded water has 2 bonds");
    TEST_CHECK(loaded.formula() == "H2O", "Loaded water formula is H2O");
    std::cout << "PASSED (V2000 round-trip verified)\n";
}

void testDocumentSerialization() {
    std::cout << "[TEST 6] Document JSON serialization round-trip... ";
    Document doc;
    doc.setTitle("Synthesis Test Doc");

    Molecule mol(1, "AspirinFragment");
    uint64_t a1 = mol.addAtom(Atom(0, "C", QPointF(10, 20)));
    uint64_t a2 = mol.addAtom(Atom(0, "O", QPointF(40, 20)));
    mol.addBond(Bond(0, a1, a2, BondOrder::Double));
    doc.addMolecule(mol);

    Reaction rxn(1);
    ReactionArrow arrow(1, ReactionArrowType::Forward, QPointF(50, 50), QPointF(150, 50));
    arrow.setConditionsAbove("Pd/C, H2");
    rxn.setArrow(arrow);
    doc.addReaction(rxn);

    GraphicObject tlc(1, GraphicObjectType::TLCPlate);
    tlc.setPosition(QPointF(200, 200));
    tlc.setTlcLanes(3);
    tlc.addTlcSpot({1, 0.45, 10, 6, QColor(Qt::blue), 0.0, true, false});
    doc.addGraphicObject(tlc);

    QJsonObject json = doc.toJson();
    Document reloaded = Document::fromJson(json);

    TEST_CHECK(reloaded.title() == "Synthesis Test Doc", "Document title preserved");
    TEST_CHECK(reloaded.molecules().size() == 1, "Molecules preserved");
    TEST_CHECK(reloaded.reactions().size() == 1, "Reactions preserved");
    TEST_CHECK(reloaded.graphicObjects().size() == 1, "Graphic objects preserved");
    TEST_CHECK(reloaded.reactions().first().arrow().conditionsAbove() == "Pd/C, H2", "Reaction conditions preserved");

    std::cout << "PASSED (Document, Reactions, Graphics verified)\n";
}

void testClean2DStructure() {
    std::cout << "[TEST 7] 2D Structure Cleanup... ";
    Molecule mol(5, "Clustered");
    uint64_t a1 = mol.addAtom(Atom(0, "C", QPointF(0, 0)));
    uint64_t a2 = mol.addAtom(Atom(0, "C", QPointF(1, 0)));
    uint64_t a3 = mol.addAtom(Atom(0, "C", QPointF(0, 1)));
    mol.addBond(Bond(0, a1, a2, BondOrder::Single));
    mol.addBond(Bond(0, a2, a3, BondOrder::Single));

    bool ok = ChemistryEngine::instance().clean2D(mol, 35.0);
    TEST_CHECK(ok, "clean2D returned true");

    double d12 = std::hypot(mol.atom(a1)->position().x() - mol.atom(a2)->position().x(),
                            mol.atom(a1)->position().y() - mol.atom(a2)->position().y());
    TEST_CHECK(d12 > 10.0, "Atoms separated by at least 10 pt");
    std::cout << "PASSED (Atoms displaced to distance " << d12 << " pt)\n";
}

int main(int argc, char *argv[]) {
    std::cout << "========================================\n";
    std::cout << "   MOLFORGE CHEMICAL SUITE TEST RUNNER  \n";
    std::cout << "========================================\n";

    try {
        testPeriodicTable();
        testMoleculeModel();
        testAromaticBenzene();
        testValenceWarnings();
        testMolFileRoundTrip();
        testDocumentSerialization();
        testClean2DStructure();

        std::cout << "========================================\n";
        std::cout << "  ALL TESTS PASSED SUCCESSFULLY (7/7)   \n";
        std::cout << "========================================\n";
        return 0;
    } catch (const std::exception &ex) {
        std::cerr << "TEST RUNNER FAILED: " << ex.what() << "\n";
        return 1;
    }
}
