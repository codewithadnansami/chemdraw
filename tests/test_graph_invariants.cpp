#include <QApplication>
#include <QTest>
#include <QFileInfo>
#include <QFile>
#include <QDir>
#include <QPixmap>
#include <QImage>
#include <QPainter>
#include <QDebug>
#include <QLineEdit>
#include <QTextEdit>
#include <QTextDocument>
#include <iostream>
#include <iomanip>
#include <vector>

#include "TestAssert.h"
#include "model/Document.h"
#include "model/Molecule.h"
#include "model/Atom.h"
#include "model/Bond.h"
#include "commands/UndoCommands.h"
#include "ui/MainWindow.h"
#include "canvas/ChemCanvas.h"

using namespace MolForge;

int main(int argc, char *argv[]) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QApplication::setApplicationName("MolForge");
    QDir().mkpath("test_output");

    std::cout << "====================================================================\n";
    std::cout << " MOLFORGE: MILESTONE 3.5.1 ENDPOINT OWNERSHIP & HIT-TESTING TESTS   \n";
    std::cout << "====================================================================\n\n";

    std::cout << "[Test Text] Inline text creation, edit, undo and redo...\n";
    {
        ChemCanvas canvas;
        canvas.resize(800, 600);
        canvas.show();
        canvas.setTool(CanvasTool::TextAnnotation);
        QPoint textPoint = canvas.mapFromScene(QPointF(120, 120));
        QTest::mouseClick(canvas.viewport(), Qt::LeftButton, Qt::NoModifier, textPoint);

        TEST_CHECK(canvas.isInlineLabelEditing(), "Text click starts inline editing");
        QTextEdit *editor = canvas.inlineGraphicTextEditor();
        TEST_CHECK(editor && editor->isVisible(), "Inline text editor is visible");
        const QSize initialEditorSize = editor->size();
        TEST_CHECK(initialEditorSize.width() <= 140 && initialEditorSize.height() <= 50,
                   "New annotation starts as a compact text input, not a large empty box");
        QTest::keyClicks(editor, "Reaction note");
        QTest::keyClick(editor, Qt::Key_Return);
        QTest::keyClicks(editor, "Second line");
        TEST_CHECK(editor->height() > initialEditorSize.height(),
                   "Inline text input grows to fit added lines");
        TEST_CHECK(editor->toPlainText() == "Reaction note\nSecond line",
                   "Enter inserts a new annotation line");
        QTest::keyClick(editor, Qt::Key_Return, Qt::ControlModifier);

        TEST_CHECK(!canvas.isInlineLabelEditing(), "Enter commits text editing");
        TEST_CHECK(canvas.document()->graphicObjects().size() == 1, "Text object is created");
        uint64_t objectId = canvas.document()->graphicObjects().first().id();
        TEST_CHECK(canvas.document()->graphicObject(objectId)->text() == "Reaction note\nSecond line",
                   "Typed content is saved to the text object");

        canvas.undoStack()->undo();
        TEST_CHECK(canvas.document()->graphicObjects().isEmpty(), "Undo removes newly created text");
        canvas.undoStack()->redo();
        TEST_CHECK(canvas.document()->graphicObject(objectId) &&
                   canvas.document()->graphicObject(objectId)->text() == "Reaction note\nSecond line",
                   "Redo restores text and content");

        canvas.setTool(CanvasTool::SelectMarquee);
        QPoint existingTextPoint = canvas.mapFromScene(QPointF(120, 120));
        QTest::mouseDClick(canvas.viewport(), Qt::LeftButton, Qt::NoModifier, existingTextPoint);
        TEST_CHECK(canvas.isInlineLabelEditing(), "Double-click starts editing existing text");
        QTextEdit *editingText = canvas.inlineGraphicTextEditor();
        QTest::keyClick(editingText, Qt::Key_B, Qt::ControlModifier);
        QTest::keyClick(editingText, Qt::Key_I, Qt::ControlModifier);
        QTest::keyClick(editingText, Qt::Key_U, Qt::ControlModifier);
        QTest::keyClicks(editingText, "Edited note");
        QTest::keyClick(editingText, Qt::Key_Return, Qt::ControlModifier);
        TEST_CHECK(canvas.document()->graphicObject(objectId)->text() == "Edited note",
                   "Edited content is saved");
        QTextDocument editedDocument;
        editedDocument.setHtml(canvas.document()->graphicObject(objectId)->richText());
        QTextCursor editedCursor(&editedDocument);
        editedCursor.setPosition(0);
        editedCursor.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
        TEST_CHECK(editedCursor.charFormat().fontWeight() >= QFont::Bold &&
                   editedCursor.charFormat().fontItalic() &&
                   editedCursor.charFormat().fontUnderline(),
                   "Ctrl+B, Ctrl+I, and Ctrl+U format annotation text while editing");
        canvas.undoStack()->undo();
        TEST_CHECK(canvas.document()->graphicObject(objectId)->text() == "Reaction note\nSecond line",
                   "Undo restores previous text");
        canvas.undoStack()->redo();
        TEST_CHECK(canvas.document()->graphicObject(objectId)->text() == "Edited note",
                   "Redo restores edited text");

        canvas.setSelectedTextFontFamily("Georgia");
        canvas.setSelectedTextFontSize(18);
        canvas.setSelectedTextBold(true);
        canvas.setSelectedTextItalic(true);
        canvas.setSelectedTextUnderline(true);
        canvas.paintSelectedColor(QColor(180, 20, 40));
        const GraphicObject *formatted = canvas.document()->graphicObject(objectId);
        TEST_CHECK(formatted->fontFamily() == "Georgia" && formatted->fontSize() == 18 &&
                   formatted->isBold() && formatted->isItalic() && formatted->isUnderline() &&
                   formatted->color() == QColor(180, 20, 40),
                   "Text formatting controls update the selected annotation");
        canvas.undoStack()->undo();
        TEST_CHECK(canvas.document()->graphicObject(objectId)->color() == QColor(Qt::black),
                   "Undo reverts selected annotation color");
        const QJsonObject savedText = canvas.document()->graphicObject(objectId)->toJson();
        const GraphicObject loadedText = GraphicObject::fromJson(savedText);
        TEST_CHECK(loadedText.fontFamily() == "Georgia" && loadedText.isUnderline(),
                   "Text formatting survives annotation JSON round-trip");

        GraphicObject formula(0, GraphicObjectType::Text);
        formula.setText("H2O");
        auto *addFormula = new AddGraphicObjectCommand(canvas.document(), formula);
        canvas.undoStack()->push(addFormula);
        const uint64_t formulaId = addFormula->objectId();
        canvas.selectGraphic(formulaId);
        canvas.setSelectedTextAlignment(Qt::AlignRight);
        canvas.setSelectedTextFormulaSubscript();
        const GraphicObject *formattedFormula = canvas.document()->graphicObject(formulaId);
        QTextDocument formulaDocument;
        formulaDocument.setHtml(formattedFormula->richText());
        QTextCursor digitCursor(&formulaDocument);
        digitCursor.setPosition(1);
        digitCursor.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
        TEST_CHECK(formattedFormula->textAlignment() == static_cast<int>(Qt::AlignRight) &&
                   digitCursor.charFormat().verticalAlignment() == QTextCharFormat::AlignSubScript,
                   "Text alignment and chemical formula subscript are applied");
        canvas.setSelectedTextScript(true);
        QTextDocument superscriptDocument;
        superscriptDocument.setHtml(canvas.document()->graphicObject(formulaId)->richText());
        QTextCursor superscriptCursor(&superscriptDocument);
        superscriptCursor.setPosition(0);
        superscriptCursor.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
        TEST_CHECK(superscriptCursor.charFormat().verticalAlignment() == QTextCharFormat::AlignSuperScript,
                   "Superscript formatting is applied to selected annotation text");
        const GraphicObject formulaRoundTrip = GraphicObject::fromJson(formattedFormula->toJson());
        TEST_CHECK(formulaRoundTrip.richText() == formattedFormula->richText(),
                   "Rich text formatting survives JSON serialization");

        Molecule isotopicMolecule(0, "Isotope test");
        isotopicMolecule.addAtom(Atom(0, "C", QPointF(300, 300)));
        const double naturalMass = isotopicMolecule.exactMass();
        auto *addIsotopicMolecule = new AddMoleculeCommand(canvas.document(), isotopicMolecule);
        canvas.undoStack()->push(addIsotopicMolecule);
        const uint64_t placedCarbonId =
            canvas.document()->molecule(addIsotopicMolecule->moleculeId())->atoms().first().id();
        canvas.undoStack()->push(new ChangeAtomPropertiesCommand(
            canvas.document(), placedCarbonId, 13, 0, RadicalType::Monoradical, 1));
        const Molecule *placedIsotopicMolecule = canvas.document()->molecule(addIsotopicMolecule->moleculeId());
        const Atom *configuredAtom = placedIsotopicMolecule->atom(placedCarbonId);
        TEST_CHECK(configuredAtom->isotope() == 13 && configuredAtom->formalCharge() == 0 &&
                   configuredAtom->radical() == RadicalType::Monoradical && configuredAtom->lonePairs() == 1,
                   "Atom properties command applies isotope, radical, and lone pairs");
        TEST_CHECK(qAbs(placedIsotopicMolecule->exactMass() - naturalMass - 1.0) < 1e-6,
                   "Isotope mass updates exact molecular mass");
        canvas.undoStack()->push(new ChangeAtomPropertiesCommand(
            canvas.document(), placedCarbonId, 13, 1, RadicalType::DiradicalTriplet, 2));
        configuredAtom = canvas.document()->molecule(addIsotopicMolecule->moleculeId())->atom(placedCarbonId);
        TEST_CHECK(configuredAtom->formalCharge() == 1 &&
                   configuredAtom->radical() == RadicalType::DiradicalTriplet &&
                   configuredAtom->lonePairs() == 2,
                   "Atom property editor values update charge, radical, and lone-pair state");
        canvas.undoStack()->undo();
        configuredAtom = canvas.document()->molecule(addIsotopicMolecule->moleculeId())->atom(placedCarbonId);
        TEST_CHECK(configuredAtom->formalCharge() == 0 &&
                   configuredAtom->radical() == RadicalType::Monoradical &&
                   configuredAtom->lonePairs() == 1,
                   "Undo restores previous atom property values");
        canvas.undoStack()->undo();
        const Atom *restoredAtom = canvas.document()->molecule(addIsotopicMolecule->moleculeId())
                                       ->atom(placedCarbonId);
        TEST_CHECK(restoredAtom->isotope() == 0 && restoredAtom->formalCharge() == 0 &&
                   restoredAtom->radical() == RadicalType::None && restoredAtom->lonePairs() == 0,
                   "Undo restores original atom properties");
        Document metadataDocument;
        Molecule metadataMolecule(0, "Reaction metadata test");
        const uint64_t metadataAtomId =
            metadataMolecule.addAtom(Atom(0, "C", QPointF(0, 0)));
        const uint64_t metadataMoleculeId = metadataDocument.addMolecule(metadataMolecule);
        QUndoStack metadataUndoStack;
        metadataUndoStack.push(new ChangeAtomMapCommand(&metadataDocument, metadataAtomId, 42));
        TEST_CHECK(metadataDocument.findAtom(metadataAtomId)->atomMap() == 42,
                   "Atom map number command applies the requested map");
        metadataUndoStack.undo();
        TEST_CHECK(metadataDocument.findAtom(metadataAtomId)->atomMap() == 0,
                   "Undo clears the atom map number");
        metadataUndoStack.redo();
        TEST_CHECK(metadataDocument.findAtom(metadataAtomId)->atomMap() == 42,
                   "Redo restores the atom map number");
        metadataUndoStack.undo();
        metadataUndoStack.push(
            new ChangeMoleculeCoefficientCommand(&metadataDocument, metadataMoleculeId, 3));
        const Molecule *coefficientMolecule = metadataDocument.molecule(metadataMoleculeId);
        TEST_CHECK(coefficientMolecule->stoichiometricCoefficient() == 3,
                   "Stoichiometric coefficient command updates the molecule");
        const Molecule coefficientRoundTrip = Molecule::fromJson(coefficientMolecule->toJson());
        TEST_CHECK(coefficientRoundTrip.stoichiometricCoefficient() == 3,
                   "Stoichiometric coefficient survives molecule serialization");
        metadataUndoStack.undo();
        TEST_CHECK(metadataDocument.molecule(metadataMoleculeId)->stoichiometricCoefficient() == 1,
                   "Undo restores the default stoichiometric coefficient");
        metadataUndoStack.redo();
        canvas.undoStack()->undo();
        metadataUndoStack.push(new SetMoleculeVisibilityCommand(
            &metadataDocument, metadataMoleculeId, false));
        TEST_CHECK(!metadataDocument.molecule(metadataMoleculeId)->isVisible(),
                   "Visibility command hides the complete structure");
        TEST_CHECK(!Molecule::fromJson(metadataDocument.molecule(metadataMoleculeId)->toJson()).isVisible(),
                   "Hidden structure state survives JSON serialization");
        metadataUndoStack.undo();
        TEST_CHECK(metadataDocument.molecule(metadataMoleculeId)->isVisible(),
                   "Undo restores structure visibility");
        metadataUndoStack.redo();
        TEST_CHECK(metadataDocument.boundingRect().isEmpty(),
                   "Hidden structures are excluded from document bounds");

        GraphicObject hiddenGraphic(0, GraphicObjectType::Text);
        hiddenGraphic.setVisible(false);
        const GraphicObject hiddenGraphicRoundTrip =
            GraphicObject::fromJson(hiddenGraphic.toJson());
        TEST_CHECK(!hiddenGraphicRoundTrip.isVisible(),
                   "Hidden graphic state survives JSON serialization");

        Document reactionDocument;
        Reaction reaction(0, "Reaction condition test");
        reaction.setArrow(ReactionArrow(0, ReactionArrowType::Forward,
                                        QPointF(100, 100), QPointF(200, 100)));
        const uint64_t reactionId = reactionDocument.addReaction(reaction);
        QUndoStack reactionUndoStack;
        reactionUndoStack.push(new ChangeReactionConditionsCommand(
            &reactionDocument, reactionId, "Pd/C, H2", "room temperature"));
        TEST_CHECK(reactionDocument.reaction(reactionId)->arrow().conditionsAbove() == "Pd/C, H2" &&
                   reactionDocument.reaction(reactionId)->arrow().conditionsBelow() == "room temperature",
                   "Reaction conditions command updates both arrow labels");
        reactionUndoStack.undo();
        TEST_CHECK(reactionDocument.reaction(reactionId)->arrow().conditionsAbove().isEmpty() &&
                   reactionDocument.reaction(reactionId)->arrow().conditionsBelow().isEmpty(),
                   "Undo clears newly added reaction conditions");
        reactionUndoStack.redo();
        const Reaction restoredReaction = Reaction::fromJson(
            reactionDocument.reaction(reactionId)->toJson());
        TEST_CHECK(restoredReaction.arrow().conditionsAbove() == "Pd/C, H2" &&
                   restoredReaction.arrow().conditionsBelow() == "room temperature",
                   "Reaction conditions survive serialization and redo");
        Molecule ethanol(0, "Ethanol");
        const uint64_t carbon1 = ethanol.addAtom(Atom(0, "C", QPointF(400, 300)));
        const uint64_t carbon2 = ethanol.addAtom(Atom(0, "C", QPointF(430, 300)));
        const uint64_t oxygen = ethanol.addAtom(Atom(0, "O", QPointF(460, 300)));
        ethanol.addBond(Bond(0, carbon1, carbon2));
        ethanol.addBond(Bond(0, carbon2, oxygen));
        auto *addEthanol = new AddMoleculeCommand(canvas.document(), ethanol);
        canvas.undoStack()->push(addEthanol);
        const Molecule *placedEthanol = canvas.document()->molecule(addEthanol->moleculeId());
        QList<uint64_t> ethanolAtomIds;
        for (const Atom &atom : placedEthanol->atoms()) ethanolAtomIds.append(atom.id());
        canvas.selectAtom(ethanolAtomIds.at(0));
        canvas.selectAtom(ethanolAtomIds.at(1), true);
        const Molecule fragment = canvas.selectedFragment();
        TEST_CHECK(fragment.atomCount() == 2 && fragment.bondCount() == 1,
                   "Selected fragment contains only selected atoms and connecting bonds");
        TEST_CHECK(fragment.formula() == "C2H6",
                   QString("Selected fragment formula saturates cut valences without changing source (got %1)")
                       .arg(fragment.formula()));
        TEST_CHECK(placedEthanol->atomCount() == 3 && placedEthanol->formula() == "C2H6O",
                   "Fragment analysis leaves the source molecule unchanged");
        canvas.undoStack()->undo();

        GraphicObject curve(0, GraphicObjectType::PenCurve);
        curve.setPenPoints(QPolygonF{QPointF(0, 0), QPointF(20, 10), QPointF(40, 0)});
        curve.setCurveDashed(true);
        curve.setCurveClosed(true);
        curve.setCurveFilled(true);
        curve.setCurveArrowAtStart(true);
        curve.setCurveArrowAtEnd(true);
        const GraphicObject curveRoundTrip = GraphicObject::fromJson(curve.toJson());
        TEST_CHECK(curveRoundTrip.curveDashed() && curveRoundTrip.curveClosed() &&
                   curveRoundTrip.curveFilled() && curveRoundTrip.curveArrowAtStart() &&
                   curveRoundTrip.curveArrowAtEnd(),
                   "Curve styling survives JSON serialization");

        GraphicObject shape(0, GraphicObjectType::Shape);
        shape.setRect(QRectF(0, 0, 80, 50));
        auto *addShape = new AddGraphicObjectCommand(canvas.document(), shape);
        canvas.undoStack()->push(addShape);
        const uint64_t shapeId = addShape->objectId();
        canvas.selectGraphic(shapeId);
        canvas.setSelectedShapeFillColor(QColor(40, 130, 210, 100));
        canvas.setSelectedShapeStrokeWidth(3.0);
        const GraphicObject *formattedShape = canvas.document()->graphicObject(shapeId);
        TEST_CHECK(formattedShape->fillColor() == QColor(40, 130, 210, 100) &&
                   qFuzzyCompare(formattedShape->strokeWidth(), 3.0),
                   "Shape editing updates fill and line width");
        canvas.undoStack()->undo();
        TEST_CHECK(qFuzzyCompare(canvas.document()->graphicObject(shapeId)->strokeWidth(), 1.5),
                   "Undo restores shape line width");
    }

    // =========================================================================
    // TEST A: Forward Overlapping-ID Connection
    // Molecule 1 has atom IDs 1 and 2. Molecule 2 has atom IDs 1 and 2.
    // Connect Mol 1 atom 1 to Mol 2 atom 2.
    // Expected: Mol 1 atom 1 connected to remapped Mol 2 atom 4.
    // =========================================================================
    std::cout << "[Test A] Forward Overlapping-ID Connection...\n";
    {
        Document doc;
        QUndoStack undoStack;

        Molecule m1(1, "M1");
        m1.addAtom(Atom(1, "C", QPointF(100, 100)));
        m1.addAtom(Atom(2, "O", QPointF(130, 100)));
        m1.addBond(Bond(1, 1, 2, BondOrder::Single));

        Molecule m2(2, "M2");
        m2.addAtom(Atom(1, "N", QPointF(200, 100)));
        m2.addAtom(Atom(2, "Cl", QPointF(230, 100)));
        m2.addBond(Bond(1, 1, 2, BondOrder::Single));

        doc.molecules().insert(1, m1);
        doc.molecules().insert(2, m2);

        MergeEndpoint ep1(1, 1); // Mol 1 atom 1
        MergeEndpoint ep2(2, 2); // Mol 2 atom 2
        auto *cmd = new ConnectAndMergeMoleculesCommand(&doc, 1, 2, ep1, ep2, BondOrder::Single, BondStyle::Plain);
        undoStack.push(cmd);

        TEST_CHECK(doc.molecules().size() == 1, "Molecules merged into 1");
        Molecule *merged = doc.molecule(1);
        TEST_CHECK(merged != nullptr, "Merged molecule 1 exists");
        TEST_CHECK(merged->atomCount() == 4, "Merged molecule has 4 atoms");
        TEST_CHECK(merged->bondCount() == 3, "Merged molecule has 3 bonds");

        uint64_t connBId = cmd->createdBondId();
        const Bond *connB = merged->bond(connBId);
        TEST_CHECK(connB != nullptr, "Connecting bond exists");
        TEST_CHECK(connB->atom1Id() == 1, "Connecting bond endpoint 1 is Mol 1 atom 1");
        uint64_t translatedM2A2 = cmd->atomTranslationMap().value(2);
        TEST_CHECK(translatedM2A2 == 4, "Mol 2 atom 2 remapped to 4");
        TEST_CHECK(connB->atom2Id() == 4, "Connecting bond endpoint 2 is remapped Mol 2 atom 4");

        // Verify element identity
        TEST_CHECK(merged->atom(1)->element() == "C", "Endpoint 1 is Carbon");
        TEST_CHECK(merged->atom(4)->element() == "Cl", "Endpoint 2 is Chlorine");
    }

    // =========================================================================
    // TEST B: Reverse Overlapping-ID Connection
    // Same molecules: connect Mol 2 atom 2 to Mol 1 atom 1.
    // Expected: connecting bond originates at remapped Mol 2 atom 4 and points to Mol 1 atom 1.
    // =========================================================================
    std::cout << "[Test B] Reverse Overlapping-ID Connection...\n";
    {
        Document doc;
        QUndoStack undoStack;

        Molecule m1(1, "M1");
        m1.addAtom(Atom(1, "C", QPointF(100, 100)));
        m1.addAtom(Atom(2, "O", QPointF(130, 100)));
        m1.addBond(Bond(1, 1, 2, BondOrder::Single));

        Molecule m2(2, "M2");
        m2.addAtom(Atom(1, "N", QPointF(200, 100)));
        m2.addAtom(Atom(2, "Cl", QPointF(230, 100)));
        m2.addBond(Bond(1, 1, 2, BondOrder::Single));

        doc.molecules().insert(1, m1);
        doc.molecules().insert(2, m2);

        // Reverse drag: started on Mol 2 atom 2, ended on Mol 1 atom 1
        MergeEndpoint ep1(2, 2); // Mol 2 atom 2
        MergeEndpoint ep2(1, 1); // Mol 1 atom 1
        auto *cmd = new ConnectAndMergeMoleculesCommand(&doc, 1, 2, ep1, ep2, BondOrder::Single, BondStyle::Wedge);
        undoStack.push(cmd);

        TEST_CHECK(doc.molecules().size() == 1, "Molecules merged into 1");
        Molecule *merged = doc.molecule(1);
        TEST_CHECK(merged != nullptr, "Merged molecule exists");

        uint64_t connBId = cmd->createdBondId();
        const Bond *connB = merged->bond(connBId);
        TEST_CHECK(connB != nullptr, "Connecting bond exists");

        // Explicit ownership ensures ep1 (Mol 2 atom 2) is translated to 4,
        // and ep2 (Mol 1 atom 1) remains 1!
        TEST_CHECK(connB->atom1Id() == 4, "Connecting bond endpoint 1 is remapped Mol 2 atom 4 (origin)");
        TEST_CHECK(connB->atom2Id() == 1, "Connecting bond endpoint 2 is Mol 1 atom 1 (target)");
        TEST_CHECK(connB->style() == BondStyle::Wedge, "Wedge style preserved in reverse connection");

        // Verify chemical correctness
        TEST_CHECK(merged->atom(connB->atom1Id())->element() == "Cl", "Origin is Chlorine (Mol 2)");
        TEST_CHECK(merged->atom(connB->atom2Id())->element() == "C", "Target is Carbon (Mol 1)");
    }

    // =========================================================================
    // TEST C: Identical Endpoint IDs (e.g. 1 -> 1)
    // =========================================================================
    std::cout << "[Test C] Identical Endpoint IDs...\n";
    {
        // Forward: 1 (in M1) -> 1 (in M2)
        Document doc1;
        Molecule m1(1, "M1");
        m1.addAtom(Atom(1, "C", QPointF(10, 10)));
        m1.addAtom(Atom(2, "O", QPointF(30, 10)));
        m1.addBond(Bond(1, 1, 2, BondOrder::Single));

        Molecule m2(2, "M2");
        m2.addAtom(Atom(1, "N", QPointF(100, 10)));
        m2.addAtom(Atom(2, "S", QPointF(130, 10)));
        m2.addBond(Bond(1, 1, 2, BondOrder::Single));

        doc1.molecules().insert(1, m1);
        doc1.molecules().insert(2, m2);

        MergeEndpoint fwdEp1(1, 1);
        MergeEndpoint fwdEp2(2, 1);
        auto *fwdCmd = new ConnectAndMergeMoleculesCommand(&doc1, 1, 2, fwdEp1, fwdEp2, BondOrder::Single);
        QUndoStack u1;
        u1.push(fwdCmd);

        Molecule *merged1 = doc1.molecule(1);
        const Bond *bFwd = merged1->bond(fwdCmd->createdBondId());
        TEST_CHECK(bFwd->atom1Id() == 1, "Forward 1->1: atom1 is Mol 1 atom 1 (C)");
        TEST_CHECK(bFwd->atom2Id() == 3, "Forward 1->1: atom2 is remapped Mol 2 atom 1 (N, ID 3)");

        // Reverse: 1 (in M2) -> 1 (in M1)
        Document doc2;
        doc2.molecules().insert(1, m1);
        doc2.molecules().insert(2, m2);

        MergeEndpoint revEp1(2, 1);
        MergeEndpoint revEp2(1, 1);
        auto *revCmd = new ConnectAndMergeMoleculesCommand(&doc2, 1, 2, revEp1, revEp2, BondOrder::Single);
        QUndoStack u2;
        u2.push(revCmd);

        Molecule *merged2 = doc2.molecule(1);
        const Bond *bRev = merged2->bond(revCmd->createdBondId());
        TEST_CHECK(bRev->atom1Id() == 3, "Reverse 1->1: atom1 is remapped Mol 2 atom 1 (N, ID 3)");
        TEST_CHECK(bRev->atom2Id() == 1, "Reverse 1->1: atom2 is Mol 1 atom 1 (C, ID 1)");
    }

    // =========================================================================
    // TEST D: Both Endpoints Ambiguous by ID (Molecules with IDs 1, 2, 3)
    // =========================================================================
    std::cout << "[Test D] Multi-Atom Overlapping IDs Combinations...\n";
    {
        Document doc;
        Molecule m1(10, "M1");
        m1.addAtom(Atom(1, "C", QPointF(0, 0)));
        m1.addAtom(Atom(2, "C", QPointF(20, 0)));
        m1.addAtom(Atom(3, "C", QPointF(40, 0)));
        m1.addBond(Bond(1, 1, 2, BondOrder::Single));
        m1.addBond(Bond(2, 2, 3, BondOrder::Single));

        Molecule m2(20, "M2");
        m2.addAtom(Atom(1, "N", QPointF(100, 0)));
        m2.addAtom(Atom(2, "O", QPointF(120, 0)));
        m2.addAtom(Atom(3, "F", QPointF(140, 0)));
        m2.addBond(Bond(1, 1, 2, BondOrder::Single));
        m2.addBond(Bond(2, 2, 3, BondOrder::Single));

        doc.molecules().insert(10, m1);
        doc.molecules().insert(20, m2);

        // Connect Mol 1 atom 3 to Mol 2 atom 2
        MergeEndpoint ep1(10, 3);
        MergeEndpoint ep2(20, 2);
        auto *cmd = new ConnectAndMergeMoleculesCommand(&doc, 10, 20, ep1, ep2, BondOrder::Single);
        QUndoStack u;
        u.push(cmd);

        Molecule *merged = doc.molecule(10);
        TEST_CHECK(merged->atomCount() == 6, "Merged molecule has 6 atoms");
        TEST_CHECK(merged->bondCount() == 5, "Merged molecule has 5 bonds");
        const Bond *connB = merged->bond(cmd->createdBondId());
        TEST_CHECK(connB->atom1Id() == 3, "Endpoint 1 is Mol 1 atom 3");
        TEST_CHECK(connB->atom2Id() == cmd->atomTranslationMap().value(2), "Endpoint 2 is remapped Mol 2 atom 2");
        TEST_CHECK(merged->atom(connB->atom1Id())->element() == "C", "Atom 1 is Carbon");
        TEST_CHECK(merged->atom(connB->atom2Id())->element() == "O", "Atom 2 is Oxygen");
    }

    // =========================================================================
    // TEST E: Spatial Hit-Testing Retaining Molecule Identity
    // =========================================================================
    std::cout << "[Test E] Spatial Hit-Testing Retaining Molecule Identity...\n";
    {
        MainWindow win;
        ChemCanvas *canvas = win.currentCanvas();
        canvas->newDocument();

        // Place two molecules at different spatial positions with identical local atom IDs
        Molecule m1(1, "M1");
        m1.addAtom(Atom(1, "C", QPointF(100, 100)));
        m1.addAtom(Atom(2, "C", QPointF(130, 100)));
        m1.addBond(Bond(1, 1, 2, BondOrder::Single));

        Molecule m2(2, "M2");
        m2.addAtom(Atom(1, "N", QPointF(500, 500)));
        m2.addAtom(Atom(2, "O", QPointF(530, 500)));
        m2.addBond(Bond(1, 1, 2, BondOrder::Single));

        canvas->document()->molecules().insert(1, m1);
        canvas->document()->molecules().insert(2, m2);

        // Test spatial hit-testing on M1 atom 1 (100, 100)
        uint64_t hitMol1 = 0;
        uint64_t hitAtom1 = canvas->hitTestAtom(QPointF(100, 100), 12.0, &hitMol1);
        TEST_CHECK(hitAtom1 == 1, "Hit test resolved atom 1 at (100, 100)");
        TEST_CHECK(hitMol1 == 1, "Hit test identified owning molecule 1 at (100, 100)");

        // Test spatial hit-testing on M2 atom 1 (500, 500)
        uint64_t hitMol2 = 0;
        uint64_t hitAtom2 = canvas->hitTestAtom(QPointF(500, 500), 12.0, &hitMol2);
        TEST_CHECK(hitAtom2 == 1, "Hit test resolved atom 1 at (500, 500)");
        TEST_CHECK(hitMol2 == 2, "Hit test identified owning molecule 2 at (500, 500)");

        // Test AtomHitResult struct
        ChemCanvas::AtomHitResult res = canvas->hitTestAtomResult(QPointF(500, 500));
        TEST_CHECK(res.isValid(), "AtomHitResult is valid");
        TEST_CHECK(res.atomId == 1, "AtomHitResult has atomId 1");
        TEST_CHECK(res.moleculeId == 2, "AtomHitResult has moleculeId 2");
    }

    // =========================================================================
    // TEST F: 12-Cycle Undo/Redo Invariance & Determinism
    // =========================================================================
    std::cout << "[Test F] 12-Cycle Undo/Redo Invariance...\n";
    {
        Document doc;
        QUndoStack undoStack;

        Molecule m1(1, "M1");
        m1.addAtom(Atom(1, "C", QPointF(100, 100)));
        m1.addAtom(Atom(2, "C", QPointF(130, 100)));
        m1.addBond(Bond(1, 1, 2, BondOrder::Single));

        Molecule m2(2, "M2");
        m2.addAtom(Atom(1, "N", QPointF(200, 100)));
        m2.addAtom(Atom(2, "O", QPointF(230, 100)));
        m2.addBond(Bond(1, 1, 2, BondOrder::Single));

        doc.molecules().insert(1, m1);
        doc.molecules().insert(2, m2);

        MergeEndpoint ep1(2, 2); // M2 atom 2
        MergeEndpoint ep2(1, 1); // M1 atom 1
        auto *cmd = new ConnectAndMergeMoleculesCommand(&doc, 1, 2, ep1, ep2, BondOrder::Single);
        undoStack.push(cmd);
        uint64_t expectedBondId = cmd->createdBondId();

        for (int cycle = 1; cycle <= 12; ++cycle) {
            undoStack.undo();
            TEST_CHECK(doc.molecules().size() == 2, "Undo cycle restores 2 molecules");
            TEST_CHECK(doc.molecule(1)->atomCount() == 2, "Restored M1 atom count is 2");
            TEST_CHECK(doc.molecule(2)->atomCount() == 2, "Restored M2 atom count is 2");
            TEST_CHECK(doc.molecule(1)->atom(1)->element() == "C", "Restored M1 atom 1 is Carbon");
            TEST_CHECK(doc.molecule(2)->atom(2)->element() == "O", "Restored M2 atom 2 is Oxygen");

            undoStack.redo();
            TEST_CHECK(doc.molecules().size() == 1, "Redo cycle re-merges into 1 molecule");
            Molecule *m = doc.molecule(1);
            TEST_CHECK(m->atomCount() == 4, "Redo atom count stable at 4");
            TEST_CHECK(m->bondCount() == 3, "Redo bond count stable at 3");
            const Bond *b = m->bond(expectedBondId);
            TEST_CHECK(b != nullptr, "Redo connecting bond exists");
            TEST_CHECK(b->atom1Id() == 4 && b->atom2Id() == 1, "Connecting bond endpoints unchanged across cycles");
        }
    }

    // =========================================================================
    // TEST G: Stereochemical Bonds & Stereo Labels Preservation
    // =========================================================================
    std::cout << "[Test G] Stereochemical Bonds & Stereo Labels Preservation...\n";
    {
        Document doc;
        Molecule m1(1, "Chiral1");
        m1.addAtom(Atom(1, "C", QPointF(50, 50)));
        m1.addAtom(Atom(2, "F", QPointF(70, 30)));
        Bond b1(1, 1, 2, BondOrder::Single, BondStyle::Wedge);
        b1.setStereoLabel("(R)");
        m1.addBond(b1);

        Molecule m2(2, "Chiral2");
        m2.addAtom(Atom(1, "C", QPointF(150, 50)));
        m2.addAtom(Atom(2, "Br", QPointF(170, 70)));
        Bond b2(1, 1, 2, BondOrder::Single, BondStyle::HashedWedge);
        b2.setStereoLabel("(S)");
        m2.addBond(b2);

        doc.molecules().insert(1, m1);
        doc.molecules().insert(2, m2);

        // Connect with a directional Hash bond from M2 to M1 with stereo label "(E)"
        MergeEndpoint ep1(2, 1);
        MergeEndpoint ep2(1, 1);
        auto *cmd = new ConnectAndMergeMoleculesCommand(&doc, 1, 2, ep1, ep2, BondOrder::Single, BondStyle::Hashed, "(E)");
        QUndoStack u;
        u.push(cmd);

        Molecule *merged = doc.molecule(1);
        TEST_CHECK(merged != nullptr, "Merged chiral molecule exists");

        // Verify M1 internal bond stereochemistry preserved
        const Bond *origB1 = merged->bond(1);
        TEST_CHECK(origB1->style() == BondStyle::Wedge, "M1 internal bond retains Wedge style");
        TEST_CHECK(origB1->stereoLabel() == "(R)", "M1 internal bond retains (R) label");

        // Verify M2 internal bond stereochemistry preserved
        uint64_t remappedB2Id = cmd->bondTranslationMap().value(1);
        const Bond *origB2 = merged->bond(remappedB2Id);
        TEST_CHECK(origB2->style() == BondStyle::HashedWedge, "M2 internal bond retains HashedWedge style");
        TEST_CHECK(origB2->stereoLabel() == "(S)", "M2 internal bond retains (S) label");

        // Verify connecting bond stereochemistry preserved
        const Bond *connB = merged->bond(cmd->createdBondId());
        TEST_CHECK(connB->style() == BondStyle::Hashed, "Connecting bond retains Hashed style");
        TEST_CHECK(connB->stereoLabel() == "(E)", "Connecting bond retains (E) stereo label");
        TEST_CHECK(connB->atom1Id() == cmd->atomTranslationMap().value(1), "Connecting bond origin is remapped M2 atom 1");
        TEST_CHECK(connB->atom2Id() == 1, "Connecting bond target is M1 atom 1");
    }

    // =========================================================================
    // TEST H: Document-Wide Collision Resolution & JSON Round-Trip
    // =========================================================================
    std::cout << "[Test H] Document Insertion Collision Resolution & JSON Round-Trip...\n";
    {
        Document doc;
        Molecule m1(0, "Benzene");
        for (int i = 1; i <= 6; ++i) m1.addAtom(Atom(i, "C", QPointF(100 + i * 15, 100)));
        for (int i = 1; i <= 6; ++i) m1.addBond(Bond(i, i, (i % 6) + 1, (i % 2 == 1) ? BondOrder::Double : BondOrder::Single));

        Molecule m2(0, "Pyridine");
        // Colliding IDs 1..6
        m2.addAtom(Atom(1, "N", QPointF(200, 200)));
        for (int i = 2; i <= 6; ++i) m2.addAtom(Atom(i, "C", QPointF(200 + i * 15, 200)));
        for (int i = 1; i <= 6; ++i) m2.addBond(Bond(i, i, (i % 6) + 1, (i % 2 == 1) ? BondOrder::Double : BondOrder::Single));

        uint64_t id1 = doc.addMolecule(m1);
        uint64_t id2 = doc.addMolecule(m2);

        TEST_CHECK(doc.molecules().size() == 2, "Both molecules inserted");
        QSet<uint64_t> allAtoms;
        for (const auto &m : doc.molecules()) {
            for (const auto &at : m.atoms()) {
                TEST_CHECK(!allAtoms.contains(at.id()), "Document-wide unique atom ID");
                allAtoms.insert(at.id());
            }
        }
        TEST_CHECK(allAtoms.size() == 12, "All 12 atoms have unique document-wide IDs");

        // Round-trip to JSON
        QJsonObject json = doc.toJson();
        Document loaded = Document::fromJson(json);
        TEST_CHECK(loaded.molecules().size() == 2, "JSON round-trip restored 2 molecules");
        int count = 0;
        for (const auto &m : loaded.molecules()) count += m.atomCount();
        TEST_CHECK(count == 12, "All 12 atoms present in loaded document");
    }

    std::cout << "\n====================================================================\n";
    std::cout << " [SUCCESS] ALL MILESTONE 3.5.1 REGRESSION TESTS PASSED 100%!        \n";
    std::cout << "====================================================================\n";

    return 0;
}
