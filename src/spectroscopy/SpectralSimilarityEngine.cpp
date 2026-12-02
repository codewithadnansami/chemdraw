#include "spectroscopy/SpectralSimilarityEngine.h"
#include <cmath>
#include <algorithm>
#include <QMap>

namespace MolForge {

double SpectralSimilarityEngine::computeSimilarity(const SpectrumData &query, const SpectrumData &reference) {
    if (query.type != reference.type) return 0.0;

    switch (query.type) {
        case SpectrumType::MassSpec:
        case SpectrumType::TandemMS:
            return computeSteinScottScore(query, reference);
        case SpectrumType::Infrared:
        case SpectrumType::Raman:
            return computeIrCorrelation(query, reference);
        case SpectrumType::ProtonNMR:
            return computeNmrShiftMatch(query, reference, 0.2);
        case SpectrumType::Carbon13NMR:
            return computeNmrShiftMatch(query, reference, 2.0);
        case SpectrumType::TwoD_NMR:
            return computeTwoDNmrMatch(query, reference);
        case SpectrumType::UvVis:
            return computeUvVisOverlap(query, reference);
        case SpectrumType::Esr:
            return computeEsrMatch(query, reference);
        default:
            return 0.0;
    }
}

// Stein & Scott (1994) NIST MS Search Dot Product Algorithm
double SpectralSimilarityEngine::computeSteinScottScore(const SpectrumData &query, const SpectrumData &reference,
                                                        double mzWeight, double intWeight, double mzTolerance) {
    if (query.peaks.isEmpty() || reference.peaks.isEmpty()) return 0.0;

    double sumProduct = 0.0;
    double sumQ2 = 0.0;
    double sumR2 = 0.0;
    int matchedCount = 0;

    // Calculate sum of weights squared for query
    for (const auto &qp : query.peaks) {
        double wq = std::pow(std::max(1.0, qp.position), mzWeight) * std::pow(std::max(0.01, qp.intensity), intWeight);
        sumQ2 += wq * wq;
    }

    // Calculate sum of weights squared for reference
    for (const auto &rp : reference.peaks) {
        double wr = std::pow(std::max(1.0, rp.position), mzWeight) * std::pow(std::max(0.01, rp.intensity), intWeight);
        sumR2 += wr * wr;
    }

    if (sumQ2 <= 0.0 || sumR2 <= 0.0) return 0.0;

    // Match peaks within tolerance window
    for (const auto &qp : query.peaks) {
        double bestDist = 1e9;
        const SpectrumPeak *bestRef = nullptr;
        for (const auto &rp : reference.peaks) {
            double dist = std::abs(qp.position - rp.position);
            if (dist <= mzTolerance && dist < bestDist) {
                bestDist = dist;
                bestRef = &rp;
            }
        }

        if (bestRef) {
            double wq = std::pow(std::max(1.0, qp.position), mzWeight) * std::pow(std::max(0.01, qp.intensity), intWeight);
            double wr = std::pow(std::max(1.0, bestRef->position), mzWeight) * std::pow(std::max(0.01, bestRef->intensity), intWeight);
            sumProduct += (wq * wr);
            matchedCount++;
        }
    }

    double dotProduct = (sumProduct * sumProduct) / (sumQ2 * sumR2);
    dotProduct = std::clamp(dotProduct, 0.0, 1.0);

    // Composite NIST scoring combining dot product and matched peak ratio
    double peakRatio = static_cast<double>(matchedCount) / std::max(query.peaks.size(), reference.peaks.size());
    double finalScore = (0.75 * dotProduct + 0.25 * peakRatio) * 100.0;
    return std::clamp(finalScore, 0.0, 100.0);
}

// Cosine Similarity (GNPS / MassBank MS/MS standard)
double SpectralSimilarityEngine::computeCosineSimilarity(const SpectrumData &query, const SpectrumData &reference,
                                                         double mzTolerance) {
    if (query.peaks.isEmpty() || reference.peaks.isEmpty()) return 0.0;

    double dotProduct = 0.0;
    double normQ = 0.0;
    double normR = 0.0;

    for (const auto &qp : query.peaks) {
        normQ += qp.intensity * qp.intensity;
    }
    for (const auto &rp : reference.peaks) {
        normR += rp.intensity * rp.intensity;
    }

    if (normQ <= 0.0 || normR <= 0.0) return 0.0;

    for (const auto &qp : query.peaks) {
        for (const auto &rp : reference.peaks) {
            if (std::abs(qp.position - rp.position) <= mzTolerance) {
                dotProduct += (qp.intensity * rp.intensity);
                break;
            }
        }
    }

    double cosScore = dotProduct / (std::sqrt(normQ) * std::sqrt(normR));
    return std::clamp(cosScore * 100.0, 0.0, 100.0);
}

// Reverse Match Score (ignoring extraneous peaks in query, e.g. impurities)
double SpectralSimilarityEngine::computeReverseScore(const SpectrumData &query, const SpectrumData &reference,
                                                     double mzTolerance) {
    if (reference.peaks.isEmpty()) return 0.0;

    double matchedIntensity = 0.0;
    double totalRefIntensity = 0.0;

    for (const auto &rp : reference.peaks) {
        totalRefIntensity += rp.intensity;
        for (const auto &qp : query.peaks) {
            if (std::abs(qp.position - rp.position) <= mzTolerance) {
                double matchFraction = std::min(qp.intensity, rp.intensity) / std::max(0.1, std::max(qp.intensity, rp.intensity));
                matchedIntensity += rp.intensity * matchFraction;
                break;
            }
        }
    }

    if (totalRefIntensity <= 0.0) return 0.0;
    return std::clamp((matchedIntensity / totalRefIntensity) * 100.0, 0.0, 100.0);
}

// FTIR / IR Correlation across 4000 - 400 cm^-1
double SpectralSimilarityEngine::computeIrCorrelation(const SpectrumData &query, const SpectrumData &reference) {
    if (query.curvePoints.isEmpty() || reference.curvePoints.isEmpty()) {
        // Fall back to peak matching if continuous curves aren't available
        if (query.peaks.isEmpty() || reference.peaks.isEmpty()) return 0.0;
        int matched = 0;
        for (const auto &qp : query.peaks) {
            for (const auto &rp : reference.peaks) {
                if (std::abs(qp.position - rp.position) <= 25.0) { // 25 cm^-1 window
                    matched++;
                    break;
                }
            }
        }
        return (static_cast<double>(matched) / std::max(query.peaks.size(), reference.peaks.size())) * 100.0;
    }

    // Pearson correlation across interpolated grid
    double sumX = 0, sumY = 0, sumX2 = 0, sumY2 = 0, sumXY = 0;
    int n = 0;

    for (double wn = 400.0; wn <= 4000.0; wn += 5.0) {
        // Find closest point in query
        double valQ = 0.0;
        for (const auto &pt : query.curvePoints) {
            if (std::abs(pt.x() - wn) <= 5.0) { valQ = pt.y(); break; }
        }
        // Find closest point in reference
        double valR = 0.0;
        for (const auto &pt : reference.curvePoints) {
            if (std::abs(pt.x() - wn) <= 5.0) { valR = pt.y(); break; }
        }

        sumX += valQ;
        sumY += valR;
        sumX2 += valQ * valQ;
        sumY2 += valR * valR;
        sumXY += valQ * valR;
        n++;
    }

    if (n == 0) return 0.0;
    double numerator = (n * sumXY - sumX * sumY);
    double denom = std::sqrt((n * sumX2 - sumX * sumX) * (n * sumY2 - sumY * sumY));
    if (denom <= 0.0) return 0.0;

    double r = numerator / denom;
    return std::clamp(r * 100.0, 0.0, 100.0);
}

// NMR Chemical Shift Matcher
double SpectralSimilarityEngine::computeNmrShiftMatch(const SpectrumData &query, const SpectrumData &reference,
                                                      double ppmTolerance) {
    if (query.peaks.isEmpty() || reference.peaks.isEmpty()) return 0.0;

    double totalScore = 0.0;
    int totalCount = std::max(query.peaks.size(), reference.peaks.size());

    for (const auto &qp : query.peaks) {
        double bestDiff = 1e9;
        for (const auto &rp : reference.peaks) {
            double diff = std::abs(qp.position - rp.position);
            if (diff < bestDiff) {
                bestDiff = diff;
            }
        }
        if (bestDiff <= ppmTolerance * 3.0) {
            // Gaussian penalty
            double score = std::exp(-(bestDiff * bestDiff) / (2.0 * ppmTolerance * ppmTolerance));
            totalScore += score;
        }
    }

    return std::clamp((totalScore / totalCount) * 100.0, 0.0, 100.0);
}

// UV-Visible Overlap
double SpectralSimilarityEngine::computeUvVisOverlap(const SpectrumData &query, const SpectrumData &reference) {
    if (query.peaks.isEmpty() || reference.peaks.isEmpty()) return 0.0;

    double bestMatch = 0.0;
    for (const auto &qp : query.peaks) {
        for (const auto &rp : reference.peaks) {
            double diff = std::abs(qp.position - rp.position); // wavelength difference in nm
            if (diff <= 30.0) {
                double score = (1.0 - diff / 30.0) * 100.0;
                bestMatch = std::max(bestMatch, score);
            }
        }
    }
    return bestMatch;
}

// 2D NMR Cross-Peak Matcher (COSY, HSQC, HMBC, NOESY)
double SpectralSimilarityEngine::computeTwoDNmrMatch(const SpectrumData &query, const SpectrumData &reference,
                                                    double f1Tolerance, double f2Tolerance) {
    if (query.twoDPeaks.isEmpty() || reference.twoDPeaks.isEmpty()) {
        // Fall back to 1D peak list if twoDPeaks is empty
        return computeNmrShiftMatch(query, reference, f2Tolerance);
    }

    double matchedPoints = 0.0;
    int totalPoints = std::max(query.twoDPeaks.size(), reference.twoDPeaks.size());

    for (const auto &qp : query.twoDPeaks) {
        double bestDist = 1e9;
        for (const auto &rp : reference.twoDPeaks) {
            double dF1 = std::abs(qp.f1 - rp.f1) / f1Tolerance;
            double dF2 = std::abs(qp.f2 - rp.f2) / f2Tolerance;
            double dist = std::sqrt(dF1 * dF1 + dF2 * dF2);
            if (dist < bestDist) bestDist = dist;
        }
        if (bestDist <= 2.5) {
            matchedPoints += std::exp(-0.5 * bestDist * bestDist);
        }
    }

    return std::clamp((matchedPoints / totalPoints) * 100.0, 0.0, 100.0);
}

// ESR / EPR Derivative Line Matcher
double SpectralSimilarityEngine::computeEsrMatch(const SpectrumData &query, const SpectrumData &reference) {
    // Compare g-factor
    double gDiff = std::abs(query.gFactor - reference.gFactor);
    double gScore = std::max(0.0, 100.0 - (gDiff / 0.01) * 50.0);

    // If curve points available, compute cosine correlation of derivative curves
    if (!query.curvePoints.isEmpty() && !reference.curvePoints.isEmpty()) {
        double dot = 0.0, nQ = 0.0, nR = 0.0;
        int count = std::min(query.curvePoints.size(), reference.curvePoints.size());
        for (int i = 0; i < count; ++i) {
            double yq = query.curvePoints[i].y();
            double yr = reference.curvePoints[i].y();
            dot += yq * yr;
            nQ += yq * yq;
            nR += yr * yr;
        }
        if (nQ > 0.0 && nR > 0.0) {
            double cosSim = dot / (std::sqrt(nQ) * std::sqrt(nR));
            return std::clamp((0.4 * gScore + 0.6 * std::clamp(cosSim * 100.0, 0.0, 100.0)), 0.0, 100.0);
        }
    }

    return gScore;
}

} // namespace MolForge
