#include "spectroscopy/SpectrumData.h"
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QStringList>
#include <QRegularExpression>
#include <algorithm>
#include <cmath>

namespace MolForge {

double SpectrumData::minX() const {
    if (curvePoints.isEmpty()) {
        if (peaks.isEmpty()) return 0.0;
        double m = peaks.first().position;
        for (const auto &p : peaks) m = std::min(m, p.position);
        return m;
    }
    double m = curvePoints.first().x();
    for (const auto &pt : curvePoints) m = std::min(m, pt.x());
    return m;
}

double SpectrumData::maxX() const {
    if (curvePoints.isEmpty()) {
        if (peaks.isEmpty()) return 10.0;
        double m = peaks.first().position;
        for (const auto &p : peaks) m = std::max(m, p.position);
        return m;
    }
    double m = curvePoints.first().x();
    for (const auto &pt : curvePoints) m = std::max(m, pt.x());
    return m;
}

double SpectrumData::minY() const {
    if (isDerivativeTrace) {
        double m = 0.0;
        for (const auto &pt : curvePoints) m = std::min(m, pt.y());
        return m;
    }
    return 0.0;
}

double SpectrumData::maxY() const {
    double m = 0.0;
    for (const auto &pt : curvePoints) m = std::max(m, pt.y());
    for (const auto &p : peaks) m = std::max(m, p.intensity);
    return (m > 0.0) ? m : 100.0;
}

bool SpectrumData::loadJcampDx(const QString &filePath, QString &error) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        error = "Could not open file: " + file.errorString();
        return false;
    }

    QTextStream in(&file);
    curvePoints.clear();
    peaks.clear();
    isCalculated = false; // JCAMP-DX files imported from instruments are experimental

    bool inDataBlock = false;
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.startsWith("##TITLE=", Qt::CaseInsensitive)) {
            title = line.mid(8).trimmed();
        } else if (line.startsWith("##XUNITS=", Qt::CaseInsensitive)) {
            xUnits = line.mid(9).trimmed();
        } else if (line.startsWith("##YUNITS=", Qt::CaseInsensitive)) {
            yUnits = line.mid(9).trimmed();
        } else if (line.startsWith("##PEAK TABLE=", Qt::CaseInsensitive) ||
                   line.startsWith("##XYDATA=", Qt::CaseInsensitive)) {
            inDataBlock = true;
            continue;
        } else if (line.startsWith("##END", Qt::CaseInsensitive)) {
            break;
        } else if (line.startsWith("##")) {
            inDataBlock = false;
        } else if (inDataBlock && !line.isEmpty()) {
            // Parse (x, y) coordinates
            QStringList tokens = line.split(QRegularExpression("[,\\s;]+"), Qt::SkipEmptyParts);
            if (tokens.size() >= 2) {
                bool okX = false, okY = false;
                double x = tokens[0].toDouble(&okX);
                double y = tokens[1].toDouble(&okY);
                if (okX && okY) {
                    curvePoints.append(QPointF(x, y));
                    // Check if candidate peak
                    if (y > 20.0) {
                        SpectrumPeak pk;
                        pk.position = x;
                        pk.intensity = y;
                        pk.multiplicity = "m";
                        peaks.append(pk);
                    }
                }
            }
        }
    }
    return true;
}

bool SpectrumData::loadCsv(const QString &filePath, QString &error) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        error = "Could not open file: " + file.errorString();
        return false;
    }

    QTextStream in(&file);
    curvePoints.clear();
    peaks.clear();
    isCalculated = false;

    // Header check
    if (!in.atEnd()) {
        QString header = in.readLine();
        if (header.contains("ppm", Qt::CaseInsensitive)) xUnits = "ppm";
        else if (header.contains("cm-1", Qt::CaseInsensitive) || header.contains("cm^-1", Qt::CaseInsensitive)) xUnits = "cm^-1";
        else if (header.contains("m/z", Qt::CaseInsensitive)) xUnits = "m/z";
    }

    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.isEmpty()) continue;
        QStringList parts = line.split(',');
        if (parts.size() >= 2) {
            bool okX = false, okY = false;
            double x = parts[0].trimmed().toDouble(&okX);
            double y = parts[1].trimmed().toDouble(&okY);
            if (okX && okY) {
                curvePoints.append(QPointF(x, y));
            }
        }
    }
    return true;
}

bool SpectrumData::exportCsv(const QString &filePath) const {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return false;

    QTextStream out(&file);
    out << "# MolForge Spectroscopy Export\n";
    out << "# Sample: " << sampleName << "\n";
    out << "# Mode: " << (isCalculated ? "Calculated Prediction" : "Experimental Measurement") << "\n";
    out << "X (" << xUnits << "),Y (" << yUnits << ")\n";

    if (!curvePoints.isEmpty()) {
        for (const auto &pt : curvePoints) {
            out << QString::number(pt.x(), 'f', 4) << "," << QString::number(pt.y(), 'f', 2) << "\n";
        }
    } else {
        for (const auto &pk : peaks) {
            out << QString::number(pk.position, 'f', 4) << "," << QString::number(pk.intensity, 'f', 2) << "\n";
        }
    }
    return true;
}

bool SpectrumData::exportJcampDx(const QString &filePath) const {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return false;

    QTextStream out(&file);
    out << "##TITLE=" << title << "\n";
    out << "##JCAMP-DX=5.00\n";
    out << "##DATA TYPE=" << ((type == SpectrumType::ProtonNMR) ? "NMR SPECTRUM" : "INFRARED SPECTRUM") << "\n";
    out << "##ORIGIN=MolForge Chemical Studio\n";
    out << "##OWNER=Public Domain Scientific Data\n";
    out << "##STATUS=" << (isCalculated ? "THEORETICAL PREDICTION" : "EXPERIMENTAL") << "\n";
    out << "##XUNITS=" << xUnits << "\n";
    out << "##YUNITS=" << yUnits << "\n";
    out << "##PEAK TABLE=(XY..XY)\n";
    for (const auto &pk : peaks) {
        out << QString::number(pk.position, 'f', 3) << " " << QString::number(pk.intensity, 'f', 2) << "\n";
    }
    out << "##END=\n";
    return true;
}

bool SpectrumData::loadExperimentalFile(const QString &filePath, QString &error) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        error = "Could not open experimental file: " + file.errorString();
        return false;
    }

    experimentalCurvePoints.clear();
    experimentalPeaks.clear();
    hasExperimentalData = false;
    experimentalSource = QFileInfo(filePath).fileName();

    QTextStream in(&file);
    bool inJcampBlock = false;

    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith("#")) continue;

        if (line.startsWith("##XYDATA=", Qt::CaseInsensitive) ||
            line.startsWith("##PEAK TABLE=", Qt::CaseInsensitive)) {
            inJcampBlock = true;
            continue;
        } else if (line.startsWith("##END", Qt::CaseInsensitive)) {
            break;
        } else if (line.startsWith("##")) {
            inJcampBlock = false;
            continue;
        }

        QStringList tokens = line.split(QRegularExpression("[,\\t\\s;]+"), Qt::SkipEmptyParts);
        if (tokens.size() >= 2) {
            bool okX = false, okY = false;
            double x = tokens[0].toDouble(&okX);
            double y = tokens[1].toDouble(&okY);
            if (okX && okY) {
                experimentalCurvePoints.append(QPointF(x, y));
            }
        }
    }

    if (experimentalCurvePoints.isEmpty()) {
        error = "No valid (X, Y) spectral coordinates found in file.";
        return false;
    }

    hasExperimentalData = true;
    pickPeaks(5.0, 2.0);
    computeSimilarity();
    return true;
}

void SpectrumData::pickPeaks(double threshold, double minDistance) {
    const auto &pts = hasExperimentalData ? experimentalCurvePoints : curvePoints;
    auto &pks = hasExperimentalData ? experimentalPeaks : peaks;

    if (pts.size() < 3) return;
    pks.clear();

    double maxVal = 0.0;
    for (const auto &p : pts) maxVal = std::max(maxVal, p.y());
    if (maxVal <= 0.0) maxVal = 1.0;

    for (int i = 1; i < pts.size() - 1; ++i) {
        double yPrev = pts[i - 1].y();
        double yCurr = pts[i].y();
        double yNext = pts[i + 1].y();

        bool isLocalMax = (yCurr > yPrev && yCurr >= yNext);
        double relInt = (yCurr / maxVal) * 100.0;

        if (isLocalMax && relInt >= threshold) {
            double posX = pts[i].x();
            if (pks.isEmpty() || std::abs(posX - pks.last().position) >= minDistance) {
                SpectrumPeak pk;
                pk.position = posX;
                pk.intensity = relInt;
                pk.multiplicity = "pk";
                pk.assignment = QString("Observed peak @ %1 %2").arg(posX, 0, 'f', 2).arg(xUnits);
                pks.append(pk);
            }
        }
    }
}

double SpectrumData::computeSimilarity() {
    if (curvePoints.isEmpty() || experimentalCurvePoints.isEmpty()) {
        similarityScore = 0.0;
        return 0.0;
    }

    // Cosine similarity between interpolated curves
    double dotProduct = 0.0;
    double normPred = 0.0;
    double normExp = 0.0;

    double sMin = std::max(minX(), experimentalCurvePoints.first().x());
    double sMax = std::min(maxX(), experimentalCurvePoints.last().x());
    if (sMax <= sMin) {
        similarityScore = 50.0;
        return 50.0;
    }

    int steps = 100;
    double dX = (sMax - sMin) / steps;

    auto evalY = [](const QList<QPointF> &curve, double x) -> double {
        if (curve.isEmpty()) return 0.0;
        if (x <= curve.first().x()) return curve.first().y();
        if (x >= curve.last().x()) return curve.last().y();
        for (int i = 0; i < curve.size() - 1; ++i) {
            if (x >= curve[i].x() && x <= curve[i + 1].x()) {
                double t = (x - curve[i].x()) / (curve[i + 1].x() - curve[i].x());
                return curve[i].y() + t * (curve[i + 1].y() - curve[i].y());
            }
        }
        return 0.0;
    };

    for (int i = 0; i <= steps; ++i) {
        double curX = sMin + i * dX;
        double yp = evalY(curvePoints, curX);
        double ye = evalY(experimentalCurvePoints, curX);
        dotProduct += yp * ye;
        normPred += yp * yp;
        normExp += ye * ye;
    }

    if (normPred > 0.0 && normExp > 0.0) {
        double cosSim = dotProduct / (std::sqrt(normPred) * std::sqrt(normExp));
        similarityScore = std::clamp(cosSim * 100.0, 0.0, 100.0);
    } else {
        similarityScore = 0.0;
    }
    return similarityScore;
}

} // namespace MolForge
