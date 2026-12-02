#pragma once

#include <QString>
#include <QStringList>
#include <QList>
#include <QMap>
#include <QPair>
#include "model/Molecule.h"
#include "model/GraphicObject.h"

namespace MolForge {

struct MechanismValidation {
    bool isValid{true};
    QStringList warnings;
    QStringList errors;
    QList<uint64_t> affectedAtomIds;
    QList<QPair<uint64_t, uint64_t>> formingBondPairs;
    QList<uint64_t> breakingBondIds;
    QMap<uint64_t, int> chargeChanges; // atomId -> delta charge
};

struct MechanismStep {
    QString name;
    QString description;
    Molecule reactant;
    Molecule product;
    QList<GraphicObject> arrows;
    bool isRadicalFishhook{false}; // Single-electron fishhook arrows
    bool hasTransitionState{false};
    GraphicObject transitionStateObj;
};

struct ResonanceContributor {
    QString label;              // e.g. "Contributor A", "Major (Octet Complete)", "Minor"
    Molecule structure;
    QList<GraphicObject> delocalizationArrows; // Curved arrows showing electron delocalization
    bool isMajorContributor{true};
    QString description;
};

struct ReactionScheme {
    QString name;
    QString description;
    QList<Molecule> reactants;
    QList<Molecule> products;
    QList<Molecule> intermediates;
    GraphicObject reactionArrow;
    QString catalyst;
    QString solvent;
    QString temperature;
    QList<GraphicObject> transitionStates;
    QList<ResonanceContributor> resonanceForms;
};

class MechanismEngine {
public:
    // 1. Electron-pushing Arrow Validation
    static MechanismValidation validateCurvedArrow(const Molecule &mol, const GraphicObject &arrow);
    static MechanismValidation validateStep(const Molecule &reactant, const QList<GraphicObject> &arrows);

    // 2. Before-and-After Structure Generation (Product Prediction from Mechanism Arrows)
    static Molecule transformStep(const Molecule &reactant, const QList<GraphicObject> &arrows, MechanismValidation &validation);

    // 3. Predefined Educational Mechanism Library (7 canonical schemes)
    static QList<MechanismStep> getPredefinedMechanisms();

    // 4. Reaction Scheme Alignment & Layout Cleanup
    static void alignReactionScheme(QList<Molecule> &reactants, GraphicObject &arrow, QList<Molecule> &products, double spacing = 45.0);

    // 5. Predefined Reaction Schemes & Resonance Systems
    static QList<ReactionScheme> getPredefinedSchemes();
};

} // namespace MolForge
