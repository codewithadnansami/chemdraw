#pragma once

#include <QString>
#include <QList>
#include <QMap>
#include "model/Molecule.h"

namespace MolForge {

struct StereoCenter {
    uint64_t atomId{0};
    QString cipCode;       // "R" or "S"
    QString description;   // Detailed CIP rule breakdown
    QList<uint64_t> neighborPriorities; // Highest priority (1) to lowest (4)
};

struct StereoBond {
    uint64_t bondId{0};
    QString cipCode;       // "E" or "Z"
    QString description;   // "Entgegen" or "Zusammen"
};

struct StereoAnalysisResult {
    QList<StereoCenter> chiralCenters;
    QList<StereoBond> stereogenicBonds;
    int chiralCenterCount{0};
    int stereogenicBondCount{0};
    QString summaryText;
};

class StereoEngine {
public:
    static StereoEngine& instance();

    // 1. Full stereochemical analysis
    StereoAnalysisResult analyzeStereochemistry(const Molecule &mol);

    // 2. Assign CIP (R/S) and (E/Z) labels directly to Molecule atoms/bonds
    void assignStereoLabels(Molecule &mol);

    // 3. Clear stereochemical annotations
    void clearStereoLabels(Molecule &mol);

    // 4. CIP Priority evaluation between two atoms attached to a stereocenter
    int compareCipPriority(const Molecule &mol, uint64_t centerId, uint64_t atomA, uint64_t atomB);

private:
    StereoEngine() = default;

    void analyzeNative(const Molecule &mol, StereoAnalysisResult &res);
};

} // namespace MolForge
