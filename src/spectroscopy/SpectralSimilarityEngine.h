#pragma once

#include "spectroscopy/SpectrumData.h"

namespace MolForge {

class SpectralSimilarityEngine {
public:
    // Comprehensive similarity computation dispatcher
    static double computeSimilarity(const SpectrumData &query, const SpectrumData &reference);

    // Mass Spectrometry Algorithms
    static double computeSteinScottScore(const SpectrumData &query, const SpectrumData &reference,
                                         double mzWeight = 0.6, double intWeight = 0.5, double mzTolerance = 0.4);
    static double computeCosineSimilarity(const SpectrumData &query, const SpectrumData &reference,
                                          double mzTolerance = 0.05);
    static double computeReverseScore(const SpectrumData &query, const SpectrumData &reference,
                                      double mzTolerance = 0.4);

    // Infrared (FTIR) Correlation
    static double computeIrCorrelation(const SpectrumData &query, const SpectrumData &reference);

    // NMR Chemical Shift Matcher
    static double computeNmrShiftMatch(const SpectrumData &query, const SpectrumData &reference,
                                       double ppmTolerance = 0.2);

    // UV-Visible Spectral Overlap Score
    static double computeUvVisOverlap(const SpectrumData &query, const SpectrumData &reference);

    // 2D NMR Cross-Peak Matcher (COSY, HSQC, HMBC, NOESY)
    static double computeTwoDNmrMatch(const SpectrumData &query, const SpectrumData &reference,
                                      double f1Tolerance = 0.5, double f2Tolerance = 0.2);

    // ESR / EPR Derivative Line Matcher
    static double computeEsrMatch(const SpectrumData &query, const SpectrumData &reference);
};

} // namespace MolForge
