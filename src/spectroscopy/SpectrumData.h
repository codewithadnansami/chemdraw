#pragma once

#include <QString>
#include <QList>
#include <QPointF>
#include <QColor>

namespace MolForge {

enum class SpectrumType {
    ProtonNMR,
    Carbon13NMR,
    TwoD_NMR,
    MassSpec,
    TandemMS,
    Infrared,
    UvVis,
    Raman,
    Esr
};

enum class TwoDNmrType {
    COSY,   // 1H - 1H Homonuclear Correlation
    HSQC,   // 1H - 13C Heteronuclear Single Quantum Coherence (Direct 1J_CH)
    HMBC,   // 1H - 13C Heteronuclear Multiple Bond Correlation (Long-range 2J/3J_CH)
    NOESY   // 1H - 1H Nuclear Overhauser Effect (Through-Space Spatial Proximity < 5 Angstroms)
};

struct TwoDNmrPeak {
    double f1{0.0};             // ppm (F1 axis)
    double f2{0.0};             // ppm (F2 axis)
    double intensity{100.0};    // %
    QString assignmentF1;       // Atom / Proton label
    QString assignmentF2;       // Atom / Carbon or Proton label
    bool isDiagonal{false};     // True for on-diagonal peaks in COSY/NOESY
};

struct NeutralLoss {
    double precursorMz{0.0};
    double productMz{0.0};
    double lossMz{0.0};
    QString lossFormula;
    QString lossName;           // e.g. "Loss of H2O (-18 Da)", "Loss of CO (-28 Da)"
};

struct FragmentationTreeNode {
    int id{0};
    int parentId{-1};
    double mz{0.0};
    double intensity{100.0};
    QString formula;
    QString lossFormula;
    QString mechanism;
    QList<int> childIds;
};

struct CandidateRank {
    int rank{1};
    QString formula;
    QString name;
    QString smiles;
    double exactMass{0.0};
    double matchScore{0.0};     // 0.0 - 100.0%
    QString explanation;
};

struct SpectrumPeak {
    double position{0.0};       // ppm (NMR), cm^-1 (IR), m/z (MS), nm (UV)
    double intensity{0.0};      // 0 - 100%
    QString multiplicity;       // "s", "d", "t", "q", "m", etc.
    QString assignment;         // Atom / group attribution
    double integration{0.0};    // Proton count for 1H-NMR
    bool isBasePeak{false};
    bool isMolecularIon{false};
};

struct SpectrumRegion {
    double startX{0.0};
    double endX{0.0};
    QString name;
    QString note;
    QColor color;
};

struct IsotopePeak {
    double mz{0.0};
    double abundance{0.0};      // Relative to base peak (100%)
    QString label;              // "M", "M+1", "M+2", etc.
    QString formula;
};

struct FragmentationPath {
    double precursorMz{0.0};
    double productMz{0.0};
    double neutralLoss{0.0};
    QString lossFormula;
    QString mechanism;          // e.g. "Alpha-cleavage", "McLafferty rearrangement", "Loss of H2O"
};

class SpectrumData {
public:
    SpectrumType type{SpectrumType::ProtonNMR};
    QString title;
    QString sampleName;
    QString formula;
    QString solvent{"CDCl3"};
    double frequencyMHz{400.0};
    QString xUnits{"ppm"};
    QString yUnits{"Intensity"};
    bool isCalculated{true};    // Clearly distinguishes predicted vs. experimental
    QString predictionMethod;   // e.g. "Increment Rules & Topological Atom Environments"
    bool isTransmittanceMode{false}; // For FTIR: false = Absorbance (upright, Image 2), true = %T

    QList<SpectrumPeak> peaks;
    QList<QPointF> curvePoints; // Dense (x,y) points for predicted curve
    QList<SpectrumRegion> regions;
    QList<IsotopePeak> isotopePattern;
    QList<FragmentationPath> fragmentationPaths;
    QString chromophoreReport;
    QString interpretationReport;

    // Dual-Trace Experimental Spectrum Comparison
    bool hasExperimentalData{false};
    QString experimentalSource;
    QList<QPointF> experimentalCurvePoints;
    QList<SpectrumPeak> experimentalPeaks;
    double similarityScore{0.0}; // 0 - 100%

    // 2D NMR Fields (COSY, HSQC, HMBC, NOESY)
    TwoDNmrType twoDType{TwoDNmrType::COSY};
    QList<TwoDNmrPeak> twoDPeaks;
    double f1Min{0.0};
    double f1Max{12.0};
    double f2Min{0.0};
    double f2Max{12.0};

    // Tandem MS & High-Resolution Fragmentation Trees
    QList<NeutralLoss> neutralLosses;
    QList<FragmentationTreeNode> fragmentationTree;
    QList<CandidateRank> candidateRankings;
    double collisionEnergy{30.0}; // eV

    // ESR / EPR Fields (Radicals, Hyperfine Splitting & g-Factors)
    double gFactor{2.0023};
    double microwaveFreqGHz{9.5}; // X-band default
    QString radicalSpecies;
    QList<double> hyperfineSplittings; // in Gauss / mT
    bool isDerivativeTrace{false};

    // File I/O & Processing
    bool loadJcampDx(const QString &filePath, QString &error);
    bool loadCsv(const QString &filePath, QString &error);
    bool loadExperimentalFile(const QString &filePath, QString &error);
    bool exportCsv(const QString &filePath) const;
    bool exportJcampDx(const QString &filePath) const;
    void pickPeaks(double threshold = 5.0, double minDistance = 2.0);
    double computeSimilarity();

    double minX() const;
    double maxX() const;
    double minY() const;
    double maxY() const;
};

} // namespace MolForge
