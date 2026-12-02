#include "dialogs/SpectroscopyDialog.h"
#include "spectroscopy/SpectrumPredictor.h"
#include "spectroscopy/SpectralSimilarityEngine.h"
#include "spectroscopy/databases/SpectralFederationEngine.h"
#include "chemistry/ChemistryEngine.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QHeaderView>
#include <QFileDialog>
#include <QMessageBox>
#include <QClipboard>
#include <QApplication>
#include <QMouseEvent>
#include <QDesktopServices>
#include <QUrl>
#include <QGroupBox>

namespace MolForge {

// =================================================================
// SPECTRUM PLOT WIDGET
// =================================================================
SpectrumPlotWidget::SpectrumPlotWidget(QWidget *parent)
    : QWidget(parent) {
    setMouseTracking(true);
    setMinimumHeight(320);
    setStyleSheet("background-color: white;");
}

void SpectrumPlotWidget::setSpectrum(const SpectrumData &data) {
    m_data = data;
    resetZoom();
    update();
}

void SpectrumPlotWidget::resetZoom() {
    m_hasCustomZoom = false;
    m_zoomMinX = m_data.minX();
    m_zoomMaxX = m_data.maxX();
    m_zoomMaxY = m_data.maxY();
    if (m_zoomMaxY <= 0.0) m_zoomMaxY = 100.0;
    update();
}

void SpectrumPlotWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        m_isSelectingZoom = true;
        m_zoomStart = event->pos();
        m_zoomEnd = event->pos();
    }
}

void SpectrumPlotWidget::mouseMoveEvent(QMouseEvent *event) {
    m_cursorPos = event->pos();
    m_hasCursor = true;

    if (m_isSelectingZoom) {
        m_zoomEnd = event->pos();
        update();
        return;
    }

    QRect plotRect = rect().adjusted(60, 25, -25, -45);
    if (plotRect.contains(m_cursorPos)) {
        if (m_data.type == SpectrumType::TwoD_NMR) {
            double fracX = static_cast<double>(m_cursorPos.x() - plotRect.left()) / plotRect.width();
            double f2 = m_data.f2Max - fracX * (m_data.f2Max - m_data.f2Min);
            double fracY = static_cast<double>(m_cursorPos.y() - plotRect.top()) / plotRect.height();
            double f1 = m_data.f1Max - fracY * (m_data.f1Max - m_data.f1Min);
            emit cursorHover(f2, f1);
            update();
            return;
        }

        double minX = m_hasCustomZoom ? m_zoomMinX : m_data.minX();
        double maxX = m_hasCustomZoom ? m_zoomMaxX : m_data.maxX();
        bool isInverted = (m_data.type == SpectrumType::ProtonNMR ||
                           m_data.type == SpectrumType::Carbon13NMR ||
                           m_data.type == SpectrumType::Infrared);

        double fracX = static_cast<double>(m_cursorPos.x() - plotRect.left()) / plotRect.width();
        double xVal = isInverted ? (maxX - fracX * (maxX - minX)) : (minX + fracX * (maxX - minX));

        if (m_data.type == SpectrumType::Esr) {
            double maxAbsY = std::max(std::abs(m_data.minY()), std::abs(m_data.maxY()));
            if (maxAbsY <= 0.0) maxAbsY = 100.0;
            double fracY = static_cast<double>(plotRect.center().y() - m_cursorPos.y()) / (plotRect.height() / 2.0);
            double yVal = fracY * maxAbsY;
            emit cursorHover(xVal, yVal);
            update();
            return;
        }

        double maxY = m_hasCustomZoom ? m_zoomMaxY : m_data.maxY();
        if (maxY <= 0.0) maxY = 100.0;
        double fracY = static_cast<double>(plotRect.bottom() - m_cursorPos.y()) / plotRect.height();
        double yVal = fracY * maxY;

        emit cursorHover(xVal, yVal);
    }
    update();
}

void SpectrumPlotWidget::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton && m_isSelectingZoom) {
        m_isSelectingZoom = false;
        QRect plotRect = rect().adjusted(60, 25, -25, -45);
        int dx = std::abs(m_zoomEnd.x() - m_zoomStart.x());
        if (dx > 10) {
            int x1 = std::clamp(std::min(m_zoomStart.x(), m_zoomEnd.x()), plotRect.left(), plotRect.right());
            int x2 = std::clamp(std::max(m_zoomStart.x(), m_zoomEnd.x()), plotRect.left(), plotRect.right());

            double minX = m_hasCustomZoom ? m_zoomMinX : m_data.minX();
            double maxX = m_hasCustomZoom ? m_zoomMaxX : m_data.maxX();
            bool isInverted = (m_data.type == SpectrumType::ProtonNMR ||
                               m_data.type == SpectrumType::Carbon13NMR ||
                               m_data.type == SpectrumType::Infrared);

            double f1 = static_cast<double>(x1 - plotRect.left()) / plotRect.width();
            double f2 = static_cast<double>(x2 - plotRect.left()) / plotRect.width();

            double newMinX = isInverted ? (maxX - f2 * (maxX - minX)) : (minX + f1 * (maxX - minX));
            double newMaxX = isInverted ? (maxX - f1 * (maxX - minX)) : (minX + f2 * (maxX - minX));

            m_zoomMinX = std::min(newMinX, newMaxX);
            m_zoomMaxX = std::max(newMinX, newMaxX);
            m_hasCustomZoom = true;
        }
        update();
    }
}

void SpectrumPlotWidget::mouseDoubleClickEvent(QMouseEvent *) {
    resetZoom();
}

void SpectrumPlotWidget::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    QRect plotRect = rect().adjusted(60, 25, -25, -45);
    p.fillRect(rect(), Qt::white);
    p.setPen(QPen(QColor(0x33, 0x33, 0x33), 1.2));
    p.drawRect(plotRect);

    if (m_data.curvePoints.isEmpty() && m_data.peaks.isEmpty() && m_data.twoDPeaks.isEmpty()) {
        p.setPen(Qt::gray);
        p.drawText(plotRect, Qt::AlignCenter, "No Spectrum Data Available");
        return;
    }

    // =================================================================
    // 2D NMR CONTOUR PLOT (COSY, HSQC, HMBC, NOESY)
    // =================================================================
    if (m_data.type == SpectrumType::TwoD_NMR) {
        double f2Min = m_data.f2Min;
        double f2Max = m_data.f2Max;
        double f1Min = m_data.f1Min;
        double f1Max = m_data.f1Max;

        auto to2DX = [&](double f2) -> double {
            double norm = (f2Max - f2) / (f2Max - f2Min);
            return plotRect.left() + norm * plotRect.width();
        };
        auto to2DY = [&](double f1) -> double {
            double norm = (f1Max - f1) / (f1Max - f1Min);
            return plotRect.top() + norm * plotRect.height();
        };

        // F2 Grid & Ticks (Horizontal, right-to-left)
        p.setPen(QPen(QColor(0xee, 0xee, 0xee), 1, Qt::DashLine));
        int f2Ticks = 8;
        for (int i = 0; i <= f2Ticks; ++i) {
            double val = f2Min + (i / static_cast<double>(f2Ticks)) * (f2Max - f2Min);
            double sx = to2DX(val);
            p.drawLine(QPointF(sx, plotRect.top()), QPointF(sx, plotRect.bottom()));

            p.setPen(QColor(0x22, 0x22, 0x22));
            QFont f("Helvetica", 9);
            p.setFont(f);
            p.drawText(QRectF(sx - 20, plotRect.bottom() + 4, 40, 16), Qt::AlignCenter, QString::number(val, 'f', 1));
            p.setPen(QPen(QColor(0xee, 0xee, 0xee), 1, Qt::DashLine));
        }

        // F1 Grid & Ticks (Vertical, top-to-bottom)
        int f1Ticks = 8;
        for (int i = 0; i <= f1Ticks; ++i) {
            double val = f1Min + (i / static_cast<double>(f1Ticks)) * (f1Max - f1Min);
            double sy = to2DY(val);
            p.drawLine(QPointF(plotRect.left(), sy), QPointF(plotRect.right(), sy));

            p.setPen(QColor(0x22, 0x22, 0x22));
            QFont f("Helvetica", 9);
            p.setFont(f);
            QString vStr = (f1Max > 20.0) ? QString::number(std::round(val)) : QString::number(val, 'f', 1);
            p.drawText(QRectF(plotRect.left() - 40, sy - 8, 35, 16), Qt::AlignRight | Qt::AlignVCenter, vStr);
            p.setPen(QPen(QColor(0xee, 0xee, 0xee), 1, Qt::DashLine));
        }

        // Axis Titles
        p.save();
        p.translate(16, plotRect.center().y());
        p.rotate(-90);
        QFont yFont("Helvetica", 10, QFont::Bold);
        p.setFont(yFont);
        p.setPen(QColor(0x11, 0x11, 0x11));
        p.drawText(QRectF(-120, -10, 240, 20), Qt::AlignCenter, m_data.yUnits);
        p.restore();

        p.setPen(QColor(0x11, 0x11, 0x11));
        QFont axFont("Helvetica", 10, QFont::Bold);
        p.setFont(axFont);
        p.drawText(QRectF(plotRect.left(), plotRect.bottom() + 22, plotRect.width(), 20), Qt::AlignCenter, m_data.xUnits);

        // Diagonal line for COSY / NOESY
        if (m_data.twoDType == TwoDNmrType::COSY || m_data.twoDType == TwoDNmrType::NOESY) {
            p.setPen(QPen(QColor(0xbd, 0xc3, 0xc7), 1, Qt::DashLine));
            p.drawLine(QPointF(to2DX(f2Max), to2DY(f1Max)), QPointF(to2DX(f2Min), to2DY(f1Min)));
        }

        // Draw 2D Peaks with concentric contour rings
        for (const auto &tpk : m_data.twoDPeaks) {
            double sx = to2DX(tpk.f2);
            double sy = to2DY(tpk.f1);

            if (tpk.isDiagonal) {
                p.setPen(QPen(QColor(0x00, 0x78, 0xd4, 180), 1.2));
                p.drawEllipse(QPointF(sx, sy), 3, 3);
                p.drawEllipse(QPointF(sx, sy), 7, 7);
                p.drawEllipse(QPointF(sx, sy), 11, 11);
            } else {
                p.setPen(QPen(QColor(0xe7, 0x4c, 0x3c, 220), 1.3));
                p.drawEllipse(QPointF(sx, sy), 3, 3);
                p.drawEllipse(QPointF(sx, sy), 6, 6);
                p.drawEllipse(QPointF(sx, sy), 10, 10);
                p.drawEllipse(QPointF(sx, sy), 14, 14);

                p.setPen(QPen(QColor(0xc0, 0x39, 0x2b), 1));
                p.drawLine(QPointF(sx - 3, sy), QPointF(sx + 3, sy));
                p.drawLine(QPointF(sx, sy - 3), QPointF(sx, sy + 3));

                QFont pf("Helvetica", 7);
                p.setFont(pf);
                p.setPen(QColor(0x33, 0x33, 0x33));
                QString tag = QString("(%1, %2)").arg(tpk.f2, 0, 'f', 1).arg(tpk.f1, 0, 'f', 1);
                p.drawText(QPointF(sx + 8, sy - 4), tag);
            }
        }

        if (m_hasCursor && plotRect.contains(m_cursorPos)) {
            p.setPen(QPen(QColor(0x99, 0x99, 0x99), 1, Qt::DashLine));
            p.drawLine(m_cursorPos.x(), plotRect.top(), m_cursorPos.x(), plotRect.bottom());
            p.drawLine(plotRect.left(), m_cursorPos.y(), plotRect.right(), m_cursorPos.y());
        }
        return;
    }

    // =================================================================
    // ESR / EPR FIRST-DERIVATIVE PLOT (CENTERED BASELINE AT Y=0)
    // =================================================================
    if (m_data.type == SpectrumType::Esr) {
        double minX = m_hasCustomZoom ? m_zoomMinX : m_data.minX();
        double maxX = m_hasCustomZoom ? m_zoomMaxX : m_data.maxX();
        if (std::abs(maxX - minX) < 1e-4) maxX = minX + 50.0;

        double maxAbsY = std::max(std::abs(m_data.minY()), std::abs(m_data.maxY()));
        if (maxAbsY <= 0.0) maxAbsY = 100.0;

        auto toEsrX = [&](double x) -> double {
            return plotRect.left() + ((x - minX) / (maxX - minX)) * plotRect.width();
        };
        auto toEsrY = [&](double y) -> double {
            return plotRect.center().y() - (y / maxAbsY) * (plotRect.height() / 2.0);
        };

        // Center Baseline (y = 0)
        p.setPen(QPen(QColor(0x7f, 0x8c, 0x8d), 1, Qt::DashLine));
        p.drawLine(QPointF(plotRect.left(), plotRect.center().y()), QPointF(plotRect.right(), plotRect.center().y()));

        // Grid lines X
        int xTicks = 8;
        for (int i = 0; i <= xTicks; ++i) {
            double val = minX + (i / static_cast<double>(xTicks)) * (maxX - minX);
            double sx = toEsrX(val);
            p.setPen(QPen(QColor(0xee, 0xee, 0xee), 1, Qt::DashLine));
            p.drawLine(QPointF(sx, plotRect.top()), QPointF(sx, plotRect.bottom()));

            p.setPen(QColor(0x22, 0x22, 0x22));
            QFont f("Helvetica", 9);
            p.setFont(f);
            p.drawText(QRectF(sx - 25, plotRect.bottom() + 4, 50, 16), Qt::AlignCenter, QString::number(std::round(val)));
        }

        // Y Ticks (+100, +50, 0, -50, -100)
        for (int yVal : {100, 50, 0, -50, -100}) {
            double sy = toEsrY(yVal);
            p.setPen(QPen(QColor(0xee, 0xee, 0xee), 1, Qt::DashLine));
            p.drawLine(QPointF(plotRect.left(), sy), QPointF(plotRect.right(), sy));

            p.setPen(QColor(0x22, 0x22, 0x22));
            QFont f("Helvetica", 9);
            p.setFont(f);
            p.drawText(QRectF(plotRect.left() - 40, sy - 8, 35, 16), Qt::AlignRight | Qt::AlignVCenter, QString::number(yVal));
        }

        // Titles
        p.save();
        p.translate(16, plotRect.center().y());
        p.rotate(-90);
        QFont yFont("Helvetica", 11, QFont::Bold);
        p.setFont(yFont);
        p.setPen(QColor(0x11, 0x11, 0x11));
        p.drawText(QRectF(-120, -10, 240, 20), Qt::AlignCenter, "dχ''/dB (First Derivative)");
        p.restore();

        p.setPen(QColor(0x11, 0x11, 0x11));
        QFont axFont("Helvetica", 11, QFont::Bold);
        p.setFont(axFont);
        p.drawText(QRectF(plotRect.left(), plotRect.bottom() + 22, plotRect.width(), 20), Qt::AlignCenter, "Magnetic Field B (Gauss)");

        // Derivative Curve
        if (!m_data.curvePoints.isEmpty()) {
            QPolygonF poly;
            for (const auto &pt : m_data.curvePoints) {
                if (pt.x() >= minX && pt.x() <= maxX) {
                    poly.append(QPointF(toEsrX(pt.x()), toEsrY(pt.y())));
                }
            }
            p.setPen(QPen(QColor(0x00, 0x89, 0x7b), 1.8));
            p.drawPolyline(poly);
        }

        // g-Factor Badge
        p.save();
        p.setBrush(QColor(255, 255, 255, 230));
        p.setPen(QPen(QColor(0x00, 0x89, 0x7b), 1.2));
        QRectF badgeRect(plotRect.right() - 280, plotRect.top() + 10, 270, 52);
        p.drawRoundedRect(badgeRect, 5, 5);

        QFont bFont("Helvetica", 9, QFont::Bold);
        p.setFont(bFont);
        p.setPen(QColor(0x00, 0x69, 0x5c));
        p.drawText(QPointF(badgeRect.left() + 8, badgeRect.top() + 18),
                   QString("EPR g-Factor: %1").arg(m_data.gFactor, 0, 'f', 4));

        QFont sFont("Helvetica", 8);
        p.setFont(sFont);
        p.setPen(QColor(0x33, 0x33, 0x33));
        p.drawText(QPointF(badgeRect.left() + 8, badgeRect.top() + 32),
                   QString("Species: %1").arg(m_data.radicalSpecies));
        p.drawText(QPointF(badgeRect.left() + 8, badgeRect.top() + 46),
                   QString("Microwave: %1 GHz | Lines: %2").arg(m_data.microwaveFreqGHz, 0, 'f', 2).arg(m_data.hyperfineSplittings.size()));
        p.restore();

        if (m_hasCursor && plotRect.contains(m_cursorPos)) {
            p.setPen(QPen(QColor(0x99, 0x99, 0x99), 1, Qt::DashLine));
            p.drawLine(m_cursorPos.x(), plotRect.top(), m_cursorPos.x(), plotRect.bottom());
            p.drawLine(plotRect.left(), m_cursorPos.y(), plotRect.right(), m_cursorPos.y());
        }
        return;
    }

    // =================================================================
    // 1D SPECTRA (MS, Tandem MS, FTIR, Raman, 1H-NMR, 13C-NMR, UV-Vis)
    // =================================================================
    double minX = m_hasCustomZoom ? m_zoomMinX : m_data.minX();
    double maxX = m_hasCustomZoom ? m_zoomMaxX : m_data.maxX();
    if (std::abs(maxX - minX) < 1e-4) maxX = minX + 10.0;

    double maxY = m_hasCustomZoom ? m_zoomMaxY : m_data.maxY();
    if (maxY <= 0.0) maxY = 100.0;

    bool isInvertedX = (m_data.type == SpectrumType::ProtonNMR ||
                        m_data.type == SpectrumType::Carbon13NMR ||
                        m_data.type == SpectrumType::Infrared);

    auto toScreenX = [&](double x) -> double {
        double norm = (x - minX) / (maxX - minX);
        if (isInvertedX) norm = 1.0 - norm;
        return plotRect.left() + norm * plotRect.width();
    };

    auto toScreenY = [&](double y) -> double {
        double norm = y / maxY;
        return plotRect.bottom() - norm * plotRect.height();
    };

    // Draw grid lines
    p.setPen(QPen(QColor(0xee, 0xee, 0xee), 1, Qt::DashLine));
    int xTicks = 10;
    for (int i = 0; i <= xTicks; ++i) {
        double val = minX + (i / static_cast<double>(xTicks)) * (maxX - minX);
        double sx = toScreenX(val);
        p.drawLine(QPointF(sx, plotRect.top()), QPointF(sx, plotRect.bottom()));

        // Tick text
        p.setPen(QColor(0x22, 0x22, 0x22));
        QFont f("Helvetica", 9);
        p.setFont(f);
        QString tickStr;
        if (maxX - minX < 15.0) {
            tickStr = QString::number(val, 'f', 1);
        } else {
            tickStr = QString::number(std::round(val));
        }
        p.drawText(QRectF(sx - 25, plotRect.bottom() + 4, 50, 16), Qt::AlignCenter, tickStr);
        p.setPen(QPen(QColor(0xee, 0xee, 0xee), 1, Qt::DashLine));
    }

    // Y Ticks (0, 20, 40, 60, 80, 100)
    for (int yVal = 0; yVal <= 100; yVal += 20) {
        double sy = toScreenY(yVal);
        p.setPen(QPen(QColor(0xee, 0xee, 0xee), 1, Qt::DashLine));
        p.drawLine(QPointF(plotRect.left(), sy), QPointF(plotRect.right(), sy));

        p.setPen(QColor(0x22, 0x22, 0x22));
        QFont f("Helvetica", 9);
        p.setFont(f);
        p.drawText(QRectF(plotRect.left() - 40, sy - 8, 35, 16), Qt::AlignRight | Qt::AlignVCenter, QString::number(yVal));
    }

    // Y-Axis label
    p.save();
    p.translate(16, plotRect.center().y());
    p.rotate(-90);
    QFont yFont("Helvetica", 11, QFont::Bold);
    p.setFont(yFont);
    p.setPen(QColor(0x11, 0x11, 0x11));
    QString yLabel = (m_data.type == SpectrumType::MassSpec || m_data.type == SpectrumType::TandemMS) ? "Relative Abundance" :
                     (m_data.type == SpectrumType::Infrared) ? (m_data.isTransmittanceMode ? "% Transmittance" : "Absorbance") :
                     (m_data.type == SpectrumType::UvVis) ? "Absorbance" :
                     (m_data.type == SpectrumType::Raman) ? "Raman Intensity" : "Relative Intensity";
    p.drawText(QRectF(-100, -10, 200, 20), Qt::AlignCenter, yLabel);
    p.restore();

    // X-Axis label
    p.setPen(QColor(0x11, 0x11, 0x11));
    QFont axFont("Helvetica", 11, QFont::Bold);
    if (m_data.type == SpectrumType::MassSpec || m_data.type == SpectrumType::TandemMS) {
        axFont.setItalic(true);
    }
    p.setFont(axFont);
    QString xTitle = (m_data.type == SpectrumType::MassSpec || m_data.type == SpectrumType::TandemMS) ? "m/z" :
                     (m_data.type == SpectrumType::Infrared) ? "Wavenumber (cm⁻¹)" :
                     (m_data.type == SpectrumType::Raman) ? "Raman Shift Δcm⁻¹" :
                     (m_data.type == SpectrumType::ProtonNMR) ? "¹H Chemical Shift δ (ppm)" :
                     (m_data.type == SpectrumType::Carbon13NMR) ? "¹³C Chemical Shift δ (ppm)" : "Wavelength (nm)";
    p.drawText(QRectF(plotRect.left(), plotRect.bottom() + 22, plotRect.width(), 20), Qt::AlignCenter, xTitle);

    // Draw continuous curve if present (IR, UV, NMR, Raman)
    if (!m_data.curvePoints.isEmpty()) {
        QPolygonF poly;
        for (const auto &pt : m_data.curvePoints) {
            if (pt.x() >= minX && pt.x() <= maxX) {
                poly.append(QPointF(toScreenX(pt.x()), toScreenY(pt.y())));
            }
        }
        QColor strokeColor = (m_data.type == SpectrumType::Infrared) ? QColor(0xc0, 0x39, 0x2b) :
                             (m_data.type == SpectrumType::UvVis) ? QColor(0x8e, 0x44, 0xad) :
                             (m_data.type == SpectrumType::Raman) ? QColor(0x16, 0xa0, 0x85) : QColor(0x00, 0x78, 0xd4);
        p.setPen(QPen(strokeColor, 1.4));
        p.drawPolyline(poly);
    }

    // High-Resolution Mass Spectrometry Peak Drawing (IMAGE 3 EXACT PARITY & MS/MS)
    if (m_data.type == SpectrumType::MassSpec || m_data.type == SpectrumType::TandemMS) {
        for (const auto &pk : m_data.peaks) {
            if (pk.position < minX || pk.position > maxX) continue;

            double sx = toScreenX(pk.position);
            double sy = toScreenY(pk.intensity);
            double stemHeight = plotRect.bottom() - sy;

            if (pk.intensity >= 18.0) {
                double redCapHeight = std::min(stemHeight * 0.20, 18.0);
                double breakY = sy + redCapHeight;

                p.setPen(QPen(QColor(0x22, 0x22, 0x22), 1.3));
                p.drawLine(QPointF(sx, plotRect.bottom()), QPointF(sx, breakY));

                p.setPen(QPen(QColor(0xd9, 0x1e, 0x18), 1.5));
                p.drawLine(QPointF(sx, breakY), QPointF(sx, sy));

                p.save();
                QFont lblFont("Helvetica", 8);
                p.setFont(lblFont);
                p.setPen(QColor(0x11, 0x11, 0x11));

                QString mzStr;
                double fracPart = pk.position - std::floor(pk.position);
                if (fracPart > 0.001) {
                    mzStr = QString::number(pk.position, 'f', 4);
                    while (mzStr.endsWith('0')) mzStr.chop(1);
                    if (mzStr.endsWith('.')) mzStr.chop(1);
                } else {
                    mzStr = QString::number(std::round(pk.position));
                }

                p.translate(sx, sy - 4);
                p.rotate(-90);
                p.drawText(QPointF(0, 3), mzStr);
                p.restore();
            } else {
                p.setPen(QPen(QColor(0x44, 0x44, 0x44), 1.1));
                p.drawLine(QPointF(sx, plotRect.bottom()), QPointF(sx, sy));
            }
        }

        if (m_data.type == SpectrumType::TandemMS) {
            p.save();
            p.setBrush(QColor(255, 255, 255, 230));
            p.setPen(QPen(QColor(0xd9, 0x1e, 0x18), 1.2));
            QRectF cidRect(plotRect.right() - 250, plotRect.top() + 10, 240, 42);
            p.drawRoundedRect(cidRect, 4, 4);
            p.setFont(QFont("Helvetica", 8, QFont::Bold));
            p.setPen(QColor(0xb7, 0x1c, 0x1c));
            p.drawText(QPointF(cidRect.left() + 8, cidRect.top() + 16),
                       QString("ESI-MS/MS CID (%1 eV)").arg(m_data.collisionEnergy, 0, 'f', 0));
            p.setFont(QFont("Helvetica", 8));
            p.setPen(QColor(0x33, 0x33, 0x33));
            p.drawText(QPointF(cidRect.left() + 8, cidRect.top() + 32),
                       QString("Tree Nodes: %1 | Neutral Losses: %2").arg(m_data.fragmentationTree.size()).arg(m_data.neutralLosses.size()));
            p.restore();
        }
    } else if (m_data.type == SpectrumType::Raman) {
        // Draw sharp Raman peak sticks & wavenumber labels
        for (const auto &pk : m_data.peaks) {
            if (pk.position < minX || pk.position > maxX) continue;
            double sx = toScreenX(pk.position);
            double sy = toScreenY(pk.intensity);

            p.setPen(QPen(QColor(0x16, 0xa0, 0x85), 1.4));
            p.drawLine(QPointF(sx, plotRect.bottom()), QPointF(sx, sy));

            QFont lblFont("Helvetica", 8, QFont::Bold);
            p.setFont(lblFont);
            p.setPen(QColor(0x0e, 0x62, 0x51));
            p.drawText(QPointF(sx - 12, sy - 4), QString::number(std::round(pk.position)));
        }
    } else if (m_data.type == SpectrumType::ProtonNMR || m_data.type == SpectrumType::Carbon13NMR) {
        // Draw NMR peak sticks & integrals
        for (const auto &pk : m_data.peaks) {
            if (pk.position < minX || pk.position > maxX) continue;
            double sx = toScreenX(pk.position);
            double sy = toScreenY(pk.intensity);

            p.setPen(QPen(QColor(0x00, 0x78, 0xd4), 1.4));
            p.drawLine(QPointF(sx, plotRect.bottom()), QPointF(sx, sy));

            QFont lblFont("Helvetica", 8, QFont::Bold);
            p.setFont(lblFont);
            p.setPen(QColor(0x02, 0x77, 0xbd));
            p.drawText(QPointF(sx - 12, sy - 4), QString::number(pk.position, 'f', 2));
        }
    }

    // Dual-Trace Experimental / Reference Overlay
    if (m_data.hasExperimentalData) {
        if (!m_data.experimentalCurvePoints.isEmpty()) {
            QPolygonF expPoly;
            for (const auto &pt : m_data.experimentalCurvePoints) {
                if (pt.x() >= minX && pt.x() <= maxX) {
                    expPoly.append(QPointF(toScreenX(pt.x()), toScreenY(pt.y())));
                }
            }
            p.setPen(QPen(QColor(0xe7, 0x4c, 0x3c), 1.3, Qt::DashLine));
            p.drawPolyline(expPoly);
        } else if (!m_data.experimentalPeaks.isEmpty()) {
            p.setPen(QPen(QColor(0xe7, 0x4c, 0x3c), 1.4));
            for (const auto &pk : m_data.experimentalPeaks) {
                if (pk.position < minX || pk.position > maxX) continue;
                double sx = toScreenX(pk.position);
                double sy = toScreenY(pk.intensity);
                p.drawLine(QPointF(sx + 2, plotRect.bottom()), QPointF(sx + 2, sy));
            }
        }

        // Overlay Legend & Similarity Score
        p.save();
        p.setBrush(QColor(255, 255, 255, 220));
        p.setPen(QPen(QColor(0xaa, 0xaa, 0xaa), 1));
        QRectF legendRect(plotRect.right() - 250, plotRect.top() + 10, 240, 50);
        p.drawRoundedRect(legendRect, 4, 4);

        QFont legFont("Helvetica", 8);
        p.setFont(legFont);
        p.setPen(QColor(0x00, 0x78, 0xd4));
        p.drawText(QPointF(legendRect.left() + 10, legendRect.top() + 18), "— Query Spectrum (MolForge)");

        p.setPen(QColor(0xe7, 0x4c, 0x3c));
        p.drawText(QPointF(legendRect.left() + 10, legendRect.top() + 32), "--- Reference: " + m_data.experimentalSource);

        p.setPen(QColor(0x27, 0xae, 0x60));
        QFont matchFont("Helvetica", 8, QFont::Bold);
        p.setFont(matchFont);
        p.drawText(QPointF(legendRect.left() + 10, legendRect.top() + 45),
                   QString("Similarity Score: %1%").arg(m_data.similarityScore, 0, 'f', 1));
        p.restore();
    }

    // Zoom Selection Box
    if (m_isSelectingZoom) {
        int x1 = std::min(m_zoomStart.x(), m_zoomEnd.x());
        int x2 = std::max(m_zoomStart.x(), m_zoomEnd.x());
        QRectF zoomRect(x1, plotRect.top(), x2 - x1, plotRect.height());
        p.setPen(QPen(QColor(0x00, 0x78, 0xd4), 1, Qt::DashLine));
        p.setBrush(QColor(0x00, 0x78, 0xd4, 40));
        p.drawRect(zoomRect);
    }

    // Interactive cursor
    if (m_hasCursor && plotRect.contains(m_cursorPos)) {
        p.setPen(QPen(QColor(0x99, 0x99, 0x99), 1, Qt::DashLine));
        p.drawLine(m_cursorPos.x(), plotRect.top(), m_cursorPos.x(), plotRect.bottom());
        p.drawLine(plotRect.left(), m_cursorPos.y(), plotRect.right(), m_cursorPos.y());
    }
}

// =================================================================
// SPECTROSCOPY DIALOG
// =================================================================
SpectroscopyDialog::SpectroscopyDialog(const Molecule &mol, QWidget *parent)
    : QDialog(parent), m_mol(mol) {
    setWindowTitle("MolForge Spectroscopy Studio — Multi-Database Analysis & Reference Federation");
    resize(1200, 800);
    computeAllPredictions();
    setupUi();
    updateViewForCurrentTab();
    executeDatabaseSearch(); // Automatically search databases on open
}

void SpectroscopyDialog::computeAllPredictions() {
    m_massSpec = SpectrumPredictor::predictMassSpec(m_mol);
    m_tandemMs = SpectrumPredictor::predictTandemMS(m_mol, 30.0);
    m_infrared = SpectrumPredictor::predictInfrared(m_mol);
    m_raman = SpectrumPredictor::predictRaman(m_mol);
    m_nmr1H = SpectrumPredictor::predictProtonNmr(m_mol);
    m_nmr13C = SpectrumPredictor::predictCarbon13Nmr(m_mol);
    m_twoDNmr = SpectrumPredictor::predict2DNmr(m_mol, TwoDNmrType::COSY);
    m_uvVis = SpectrumPredictor::predictUvVis(m_mol);
    m_esr = SpectrumPredictor::predictEsr(m_mol, 9.5);
}

SpectrumData& SpectroscopyDialog::currentSpectrumData() {
    int idx = m_tabWidget ? m_tabWidget->currentIndex() : 0;
    switch (idx) {
        case 0: return m_massSpec;
        case 1: return m_tandemMs;
        case 2: return m_infrared;
        case 3: return m_raman;
        case 4: return m_nmr1H;
        case 5: return m_nmr13C;
        case 6: return m_twoDNmr;
        case 7: return m_uvVis;
        case 8: return m_esr;
        default: return m_massSpec;
    }
}

void SpectroscopyDialog::setupUi() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(6);

    // Technique Tabs
    m_tabWidget = new QTabWidget(this);
    m_tabWidget->addTab(new QWidget(), "Mass Spectrometry (EI-MS)");
    m_tabWidget->addTab(new QWidget(), "Tandem MS / MS-MS (CID & Frag Trees)");
    m_tabWidget->addTab(new QWidget(), "Infrared (FTIR)");
    m_tabWidget->addTab(new QWidget(), "Raman Spectroscopy");
    m_tabWidget->addTab(new QWidget(), "¹H-NMR (Proton)");
    m_tabWidget->addTab(new QWidget(), "¹³C-NMR (Carbon-13)");
    m_tabWidget->addTab(new QWidget(), "2D NMR (COSY / HSQC / HMBC / NOESY)");
    m_tabWidget->addTab(new QWidget(), "UV-Visible");
    m_tabWidget->addTab(new QWidget(), "ESR / EPR (Radicals & Spins)");
    connect(m_tabWidget, &QTabWidget::currentChanged, this, &SpectroscopyDialog::onTabChanged);
    mainLayout->addWidget(m_tabWidget);

    // Spectrum Status & Cursor Bar
    auto *statusBar = new QHBoxLayout();
    m_statusBadge = new QLabel(this);
    m_statusBadge->setStyleSheet("font-weight: bold; padding: 4px 10px; border-radius: 4px;");
    statusBar->addWidget(m_statusBadge);

    // Contextual Sub-Controls
    m_twoDTypeCombo = new QComboBox(this);
    m_twoDTypeCombo->addItem("COSY (¹H-¹H Scalar Correlation)", static_cast<int>(TwoDNmrType::COSY));
    m_twoDTypeCombo->addItem("HSQC (¹H-¹³C Direct 1-Bond ¹J_CH)", static_cast<int>(TwoDNmrType::HSQC));
    m_twoDTypeCombo->addItem("HMBC (¹H-¹³C Long-Range ²J/³J_CH)", static_cast<int>(TwoDNmrType::HMBC));
    m_twoDTypeCombo->addItem("NOESY (¹H-¹H Spatial Through-Space < 5 Å)", static_cast<int>(TwoDNmrType::NOESY));
    m_twoDTypeCombo->setVisible(false);
    connect(m_twoDTypeCombo, &QComboBox::currentIndexChanged, this, &SpectroscopyDialog::onTwoDTypeChanged);
    statusBar->addWidget(m_twoDTypeCombo);

    m_irModeCombo = new QComboBox(this);
    m_irModeCombo->addItem("Absorbance Mode (Upright, Image 2)", 0);
    m_irModeCombo->addItem("% Transmittance Mode (Downward)", 1);
    m_irModeCombo->setVisible(false);
    connect(m_irModeCombo, &QComboBox::currentIndexChanged, this, &SpectroscopyDialog::onIrModeChanged);
    statusBar->addWidget(m_irModeCombo);

    m_techniqueDetailLabel = new QLabel(this);
    m_techniqueDetailLabel->setStyleSheet("color: #444; font-size: 11px; padding: 2px 6px;");
    statusBar->addWidget(m_techniqueDetailLabel);

    statusBar->addStretch();

    auto *zoomHintLbl = new QLabel("Tip: Click & drag to zoom | Double-click to reset", this);
    zoomHintLbl->setStyleSheet("color: #777; font-size: 11px;");
    statusBar->addWidget(zoomHintLbl);

    m_cursorLabel = new QLabel("Cursor: -", this);
    m_cursorLabel->setStyleSheet("color: #333; font-family: Monospace; font-size: 11px;");
    statusBar->addWidget(m_cursorLabel);

    mainLayout->addLayout(statusBar);

    // Main Splitter (Left: Plot + Peak Table | Right: Spectral Database Federation)
    auto *splitter = new QSplitter(Qt::Horizontal, this);

    // Left Container
    auto *leftContainer = new QWidget();
    auto *leftLayout = new QVBoxLayout(leftContainer);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(6);

    m_plotWidget = new SpectrumPlotWidget(this);
    connect(m_plotWidget, &SpectrumPlotWidget::cursorHover, this, [this](double x, double y) {
        const auto &spec = currentSpectrumData();
        if (spec.type == SpectrumType::TwoD_NMR) {
            m_cursorLabel->setText(QString("Cursor: F2 = %1 ppm (¹H) | F1 = %2 ppm (%3)")
                                   .arg(x, 0, 'f', 2).arg(y, 0, 'f', 2)
                                   .arg((spec.twoDType == TwoDNmrType::COSY || spec.twoDType == TwoDNmrType::NOESY) ? "¹H" : "¹³C"));
        } else {
            m_cursorLabel->setText(QString("Cursor: %1 %2 | %3 %4")
                                   .arg(x, 0, 'f', 2).arg(spec.xUnits)
                                   .arg(y, 0, 'f', 1).arg(spec.yUnits));
        }
    });
    leftLayout->addWidget(m_plotWidget, 3);

    m_peakTable = new QTableWidget(this);
    m_peakTable->setMaximumHeight(150);
    m_peakTable->setColumnCount(5);
    m_peakTable->setHorizontalHeaderLabels({"Position", "Intensity", "Multiplicity", "Integration", "Assignment"});
    m_peakTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_peakTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_peakTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_peakTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_peakTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    leftLayout->addWidget(m_peakTable, 1);

    splitter->addWidget(leftContainer);

    // Right Container: Spectral Reference Databases Federation
    auto *rightContainer = new QWidget();
    auto *rightLayout = new QVBoxLayout(rightContainer);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(6);

    auto *dbGroup = new QGroupBox("Spectral Reference Databases (NIST, MassBank, GNPS, nmrshiftdb2, SDBS)", this);
    auto *dbGroupLayout = new QVBoxLayout(dbGroup);
    dbGroupLayout->setContentsMargins(8, 8, 8, 8);
    dbGroupLayout->setSpacing(6);

    auto *searchControlBar = new QHBoxLayout();
    m_dbSelector = new QComboBox(this);
    m_dbSelector->addItem("All Federated Databases", "all");
    m_dbSelector->addItem("NIST Chemistry WebBook", "nist");
    m_dbSelector->addItem("MassBank High-Res MS", "massbank");
    m_dbSelector->addItem("GNPS Natural Products", "gnps");
    m_dbSelector->addItem("nmrshiftdb2 Open NMR", "nmrshiftdb2");
    m_dbSelector->addItem("SDBS (AIST, Japan)", "sdbs");
    searchControlBar->addWidget(m_dbSelector);

    m_dbQueryInput = new QLineEdit(this);
    m_dbQueryInput->setPlaceholderText("Search InChIKey, Formula, Name or CAS...");
    searchControlBar->addWidget(m_dbQueryInput);

    auto *searchBtn = new QPushButton("Search", this);
    connect(searchBtn, &QPushButton::clicked, this, &SpectroscopyDialog::onSearchDatabaseClicked);
    searchControlBar->addWidget(searchBtn);
    dbGroupLayout->addLayout(searchControlBar);

    // Results Table
    m_dbResultsTable = new QTableWidget(this);
    m_dbResultsTable->setColumnCount(5);
    m_dbResultsTable->setHorizontalHeaderLabels({"Database", "Record ID", "Compound", "Technique", "Match %"});
    m_dbResultsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_dbResultsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_dbResultsTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_dbResultsTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_dbResultsTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_dbResultsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_dbResultsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    connect(m_dbResultsTable, &QTableWidget::itemSelectionChanged, this, &SpectroscopyDialog::onDatabaseResultSelected);
    dbGroupLayout->addWidget(m_dbResultsTable, 2);

    // Metadata & Terms Box
    m_dbMetadataText = new QTextEdit(this);
    m_dbMetadataText->setReadOnly(true);
    m_dbMetadataText->setMaximumHeight(140);
    m_dbMetadataText->setStyleSheet("font-family: monospace; font-size: 11px; background-color: #fafafa;");
    dbGroupLayout->addWidget(m_dbMetadataText, 1);

    // Action Buttons for Reference Overlay
    auto *dbBtnBar = new QHBoxLayout();
    m_overlayBtn = new QPushButton("Overlay on Spectrum (Dual Trace)", this);
    m_overlayBtn->setEnabled(false);
    connect(m_overlayBtn, &QPushButton::clicked, this, &SpectroscopyDialog::onOverlayReferenceClicked);
    dbBtnBar->addWidget(m_overlayBtn);

    m_clearCompBtn = new QPushButton("Clear Comparison", this);
    m_clearCompBtn->setEnabled(false);
    connect(m_clearCompBtn, &QPushButton::clicked, this, &SpectroscopyDialog::onClearComparisonClicked);
    dbBtnBar->addWidget(m_clearCompBtn);

    m_openWebBtn = new QPushButton("View Record in Browser", this);
    m_openWebBtn->setEnabled(false);
    connect(m_openWebBtn, &QPushButton::clicked, this, &SpectroscopyDialog::onOpenWebRecordClicked);
    dbBtnBar->addWidget(m_openWebBtn);

    dbGroupLayout->addLayout(dbBtnBar);
    rightLayout->addWidget(dbGroup);
    splitter->addWidget(rightContainer);

    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    mainLayout->addWidget(splitter);

    // Bottom Action Buttons
    auto *btnBar = new QHBoxLayout();
    auto *importBtn = new QPushButton("Import Experimental File (JCAMP-DX / CSV)...", this);
    connect(importBtn, &QPushButton::clicked, this, &SpectroscopyDialog::onImportExperimentalClicked);
    btnBar->addWidget(importBtn);

    auto *copyPeaksBtn = new QPushButton("Copy Peak Table", this);
    connect(copyPeaksBtn, &QPushButton::clicked, this, &SpectroscopyDialog::onCopyPeaksClicked);
    btnBar->addWidget(copyPeaksBtn);

    btnBar->addStretch();

    auto *exportPlotBtn = new QPushButton("Export Plot Image...", this);
    connect(exportPlotBtn, &QPushButton::clicked, this, &SpectroscopyDialog::onExportPlotClicked);
    btnBar->addWidget(exportPlotBtn);

    auto *exportCsvBtn = new QPushButton("Export Data (CSV)...", this);
    connect(exportCsvBtn, &QPushButton::clicked, this, &SpectroscopyDialog::onExportCsvClicked);
    btnBar->addWidget(exportCsvBtn);

    auto *closeBtn = new QPushButton("Close", this);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    btnBar->addWidget(closeBtn);

    mainLayout->addLayout(btnBar);
}

void SpectroscopyDialog::onTwoDTypeChanged(int index) {
    auto type = static_cast<TwoDNmrType>(m_twoDTypeCombo->itemData(index).toInt());
    m_twoDNmr = SpectrumPredictor::predict2DNmr(m_mol, type);
    updateViewForCurrentTab();
}

void SpectroscopyDialog::onIrModeChanged(int index) {
    m_infrared.isTransmittanceMode = (index == 1);
    m_infrared.yUnits = m_infrared.isTransmittanceMode ? "% Transmittance" : "Absorbance (a.u.)";
    if (m_infrared.isTransmittanceMode) {
        for (auto &pt : m_infrared.curvePoints) {
            pt.setY(std::max(5.0, 100.0 - pt.y()));
        }
    } else {
        m_infrared = SpectrumPredictor::predictInfrared(m_mol);
        m_infrared.isTransmittanceMode = false;
    }
    updateViewForCurrentTab();
}

void SpectroscopyDialog::onTabChanged(int) {
    updateViewForCurrentTab();
    executeDatabaseSearch();
}

void SpectroscopyDialog::updateViewForCurrentTab() {
    int idx = m_tabWidget ? m_tabWidget->currentIndex() : 0;
    const auto &spec = currentSpectrumData();
    m_plotWidget->setSpectrum(spec);

    m_twoDTypeCombo->setVisible(idx == 6);
    m_irModeCombo->setVisible(idx == 2);

    // Status badge clearly separating calculated prediction from experimental measurement
    if (spec.isCalculated && !spec.hasExperimentalData) {
        m_statusBadge->setText("★ THEORETICAL PREDICTION: " + spec.predictionMethod);
        m_statusBadge->setStyleSheet("background-color: #e1f5fe; color: #0277bd; font-weight: bold; border: 1px solid #81d4fa; border-radius: 4px;");
    } else if (spec.hasExperimentalData) {
        m_statusBadge->setText(QString("★ PREDICTED vs. REFERENCE: %1 | Match Score: %2%")
                               .arg(spec.experimentalSource).arg(spec.similarityScore, 0, 'f', 1));
        m_statusBadge->setStyleSheet("background-color: #fef9e7; color: #b7950b; font-weight: bold; border: 1px solid #f9e79f; border-radius: 4px;");
    } else {
        m_statusBadge->setText("● EXPERIMENTAL MEASUREMENT: " + spec.title);
        m_statusBadge->setStyleSheet("background-color: #e8f8f5; color: #27ae60; font-weight: bold; border: 1px solid #a3e4d7; border-radius: 4px;");
    }

    // Diagnostic Detail Label
    if (idx == 0) {
        m_techniqueDetailLabel->setText("EI-MS 70 eV | Monoisotopic mass | Isotope cluster | Image 3 centroid styling");
    } else if (idx == 1) {
        m_techniqueDetailLabel->setText(QString("ESI-MS/MS CID (%1 eV) | %2 Tree Nodes | %3 Neutral Losses | Top Candidate: %4 (%5%)")
            .arg(m_tandemMs.collisionEnergy, 0, 'f', 0)
            .arg(m_tandemMs.fragmentationTree.size())
            .arg(m_tandemMs.neutralLosses.size())
            .arg(m_tandemMs.candidateRankings.isEmpty() ? "-" : m_tandemMs.candidateRankings.first().name)
            .arg(m_tandemMs.candidateRankings.isEmpty() ? 0.0 : m_tandemMs.candidateRankings.first().matchScore, 0, 'f', 1));
    } else if (idx == 2) {
        m_techniqueDetailLabel->setText("FTIR 400-4000 cm⁻¹ | 5 Characteristic Functional Regions | Image 2 Parity");
    } else if (idx == 3) {
        m_techniqueDetailLabel->setText("Laser Raman 785 nm | Polarizability Selection | Aromatic Breathing & Symmetric Modes");
    } else if (idx == 4) {
        m_techniqueDetailLabel->setText(QString("¹H-NMR (400 MHz, %1) | Empirical Shift Increments & J-Coupling").arg(spec.solvent));
    } else if (idx == 5) {
        m_techniqueDetailLabel->setText(QString("¹³C-NMR (100 MHz, %1) | Pretsch Increment Method & Carbon Environments").arg(spec.solvent));
    } else if (idx == 6) {
        QString tName = (m_twoDNmr.twoDType == TwoDNmrType::COSY) ? "COSY (¹H-¹H)" :
                        (m_twoDNmr.twoDType == TwoDNmrType::HSQC) ? "HSQC (¹H-¹³C Direct)" :
                        (m_twoDNmr.twoDType == TwoDNmrType::HMBC) ? "HMBC (¹H-¹³C Long Range)" : "NOESY (¹H-¹H Spatial)";
        m_techniqueDetailLabel->setText(QString("2D NMR Correlation: %1 | %2 Correlation Peaks").arg(tName).arg(m_twoDNmr.twoDPeaks.size()));
    } else if (idx == 7) {
        m_techniqueDetailLabel->setText("UV-Visible 200-800 nm | Woodward-Fieser Chromophore Analysis");
    } else if (idx == 8) {
        m_techniqueDetailLabel->setText(QString("EPR / ESR (X-Band %1 GHz) | g = %2 | Radical: %3 | B₀ = %4 G")
            .arg(m_esr.microwaveFreqGHz, 0, 'f', 2)
            .arg(m_esr.gFactor, 0, 'f', 4)
            .arg(m_esr.radicalSpecies)
            .arg(m_esr.peaks.isEmpty() ? 3388.0 : m_esr.peaks.first().position, 0, 'f', 1));
    }

    // Populate peak table based on technique
    if (spec.type == SpectrumType::TwoD_NMR) {
        m_peakTable->setHorizontalHeaderLabels({"F2 (¹H ppm)", "F1 (¹³C/¹H ppm)", "Intensity", "Type", "Assignment"});
        m_peakTable->setRowCount(spec.twoDPeaks.size());
        for (int r = 0; r < spec.twoDPeaks.size(); ++r) {
            const auto &tpk = spec.twoDPeaks[r];
            m_peakTable->setItem(r, 0, new QTableWidgetItem(QString::number(tpk.f2, 'f', 2) + " ppm"));
            m_peakTable->setItem(r, 1, new QTableWidgetItem(QString::number(tpk.f1, 'f', 2) + " ppm"));
            m_peakTable->setItem(r, 2, new QTableWidgetItem(QString::number(tpk.intensity, 'f', 1)));
            m_peakTable->setItem(r, 3, new QTableWidgetItem(tpk.isDiagonal ? "Diagonal" : "Cross-Peak"));
            m_peakTable->setItem(r, 4, new QTableWidgetItem(tpk.assignmentF1 + " ↔ " + tpk.assignmentF2));
        }
    } else if (spec.type == SpectrumType::TandemMS) {
        m_peakTable->setHorizontalHeaderLabels({"m/z", "Abundance %", "Ion Type", "Loss (Da)", "Mechanism / Node Formula"});
        m_peakTable->setRowCount(spec.fragmentationTree.size());
        for (int r = 0; r < spec.fragmentationTree.size(); ++r) {
            const auto &node = spec.fragmentationTree[r];
            m_peakTable->setItem(r, 0, new QTableWidgetItem(QString::number(node.mz, 'f', 4) + " m/z"));
            m_peakTable->setItem(r, 1, new QTableWidgetItem(QString::number(node.intensity, 'f', 1)));
            m_peakTable->setItem(r, 2, new QTableWidgetItem(node.parentId == -1 ? "Precursor" : "CID Fragment"));
            m_peakTable->setItem(r, 3, new QTableWidgetItem(node.lossFormula));
            m_peakTable->setItem(r, 4, new QTableWidgetItem(node.formula + " — " + node.mechanism));
        }
    } else {
        m_peakTable->setHorizontalHeaderLabels({"Position", "Intensity", "Multiplicity", "Integration", "Assignment"});
        m_peakTable->setRowCount(spec.peaks.size());
        for (int r = 0; r < spec.peaks.size(); ++r) {
            const auto &pk = spec.peaks[r];
            QString posStr;
            if (spec.type == SpectrumType::MassSpec) {
                posStr = QString::number(pk.position, 'f', (pk.position - std::floor(pk.position) > 0.001) ? 4 : 1) + " m/z";
            } else {
                posStr = QString::number(pk.position, 'f', 2) + " " + spec.xUnits;
            }

            m_peakTable->setItem(r, 0, new QTableWidgetItem(posStr));
            m_peakTable->setItem(r, 1, new QTableWidgetItem(QString::number(pk.intensity, 'f', 1)));
            m_peakTable->setItem(r, 2, new QTableWidgetItem(pk.multiplicity.isEmpty() ? "-" : pk.multiplicity));
            m_peakTable->setItem(r, 3, new QTableWidgetItem((pk.integration > 0.0) ? QString::number(pk.integration, 'f', 0) + "H" : "-"));
            m_peakTable->setItem(r, 4, new QTableWidgetItem(pk.assignment));
        }
    }
}

void SpectroscopyDialog::onSearchDatabaseClicked() {
    executeDatabaseSearch(m_dbQueryInput->text().trimmed());
}

void SpectroscopyDialog::executeDatabaseSearch(const QString &queryTerm) {
    const auto &spec = currentSpectrumData();
    auto &engine = SpectralFederationEngine::instance();
    QString targetDb = m_dbSelector->currentData().toString();

    QList<SpectralRecord> records;
    if (!queryTerm.isEmpty()) {
        if (targetDb == "all") {
            records = engine.federatedSearchByName(queryTerm, spec.type);
            if (records.isEmpty()) records = engine.federatedSearchByFormula(queryTerm, spec.type);
            if (records.isEmpty()) records = engine.federatedSearchByInChIKey(queryTerm, spec.type);
        } else {
            auto *conn = engine.connector(targetDb);
            if (conn) {
                records = conn->searchByName(queryTerm, spec.type);
                if (records.isEmpty()) records = conn->searchByFormula(queryTerm, spec.type);
                if (records.isEmpty()) records = conn->searchByInChIKey(queryTerm, spec.type);
            }
        }
    } else {
        if (targetDb == "all") {
            records = engine.federatedSearch(m_mol, spec.type);
            // Also include benchmark Image 3 high-res MS record if MassSpec
            if (spec.type == SpectrumType::MassSpec) {
                auto *mb = engine.connector("massbank");
                if (mb) {
                    auto extra = mb->searchByName("Image 3", spec.type);
                    for (const auto &ex : extra) records.append(ex);
                }
            }
        } else {
            auto *conn = engine.connector(targetDb);
            if (conn) {
                records = conn->searchByStructure(m_mol, spec.type);
            }
        }
    }

    // Compute similarity scores against active spectrum
    for (auto &rec : records) {
        rec.matchScore = SpectralSimilarityEngine::computeSimilarity(spec, rec.spectrum);
    }

    std::sort(records.begin(), records.end(), [](const SpectralRecord &a, const SpectralRecord &b) {
        return a.matchScore > b.matchScore;
    });

    m_currentSearchResults = records;
    m_dbResultsTable->setRowCount(records.size());
    for (int r = 0; r < records.size(); ++r) {
        const auto &rec = records[r];
        m_dbResultsTable->setItem(r, 0, new QTableWidgetItem(rec.databaseSource));
        m_dbResultsTable->setItem(r, 1, new QTableWidgetItem(rec.recordId));
        m_dbResultsTable->setItem(r, 2, new QTableWidgetItem(rec.compoundName));
        m_dbResultsTable->setItem(r, 3, new QTableWidgetItem(rec.instrumentType));
        m_dbResultsTable->setItem(r, 4, new QTableWidgetItem(QString::number(rec.matchScore, 'f', 1) + "%"));
    }

    if (!records.isEmpty()) {
        m_dbResultsTable->selectRow(0);
    } else {
        QString reportText = "========================================================\n"
                             "• IN SILICO INTERPRETATION & CANDIDATE REPORT:\n"
                             "========================================================\n";
        if (!spec.interpretationReport.isEmpty()) {
            reportText += spec.interpretationReport + "\n\n";
        }
        if (!spec.candidateRankings.isEmpty()) {
            reportText += "• CANDIDATE RANKINGS (MS/MS IN SILICO SCORING):\n";
            for (const auto &c : spec.candidateRankings) {
                reportText += QString("  [%1] %2 (%3) — Score: %4%\n      Exact Mass: %5 Da | %6\n")
                              .arg(c.rank).arg(c.name, c.formula)
                              .arg(c.matchScore, 0, 'f', 1)
                              .arg(c.exactMass, 0, 'f', 4)
                              .arg(c.explanation);
            }
        }
        if (!spec.neutralLosses.isEmpty()) {
            reportText += "\n• DIAGNOSTIC NEUTRAL LOSSES DETECTED:\n";
            for (const auto &nl : spec.neutralLosses) {
                reportText += QString("  - %1: %2 m/z → %3 m/z (Δm = %4 Da)\n")
                              .arg(nl.lossName)
                              .arg(nl.precursorMz, 0, 'f', 4)
                              .arg(nl.productMz, 0, 'f', 4)
                              .arg(nl.lossMz, 0, 'f', 4);
            }
        }
        reportText += "\n(No external database records matched query. Supported: NIST Chemistry WebBook, MassBank, GNPS, nmrshiftdb2, SDBS).";
        m_dbMetadataText->setText(reportText);
        m_overlayBtn->setEnabled(false);
        m_openWebBtn->setEnabled(false);
    }
}

void SpectroscopyDialog::onDatabaseResultSelected() {
    int row = m_dbResultsTable->currentRow();
    if (row < 0 || row >= m_currentSearchResults.size()) {
        m_overlayBtn->setEnabled(false);
        m_openWebBtn->setEnabled(false);
        return;
    }

    const auto &rec = m_currentSearchResults[row];
    m_overlayBtn->setEnabled(true);
    m_openWebBtn->setEnabled(!rec.recordUrl.isEmpty());

    QString info;
    info += QString("RECORD: %1 (%2)\n").arg(rec.recordId, rec.databaseSource);
    info += QString("COMPOUND: %1 | FORMULA: %2\n").arg(rec.compoundName, rec.formula);
    info += QString("INCHIKEY: %1\n").arg(rec.inchiKey);
    info += QString("INSTRUMENT: %1\n").arg(rec.instrumentType);
    for (auto it = rec.metadata.constBegin(); it != rec.metadata.constEnd(); ++it) {
        info += QString(" • %1: %2\n").arg(it.key(), it.value());
    }
    info += QString("SIMILARITY MATCH SCORE: %1%\n").arg(rec.matchScore, 0, 'f', 1);
    info += QString("LICENSE: %1\n").arg(rec.license);
    info += QString("REUSE TERMS: %1\n").arg(rec.citation);
    if (!rec.recordUrl.isEmpty()) {
        info += QString("URL: %1\n").arg(rec.recordUrl);
    }

    m_dbMetadataText->setText(info);
}

void SpectroscopyDialog::onOverlayReferenceClicked() {
    int row = m_dbResultsTable->currentRow();
    if (row < 0 || row >= m_currentSearchResults.size()) return;

    const auto &rec = m_currentSearchResults[row];
    auto &spec = currentSpectrumData();

    spec.hasExperimentalData = true;
    spec.experimentalSource = rec.databaseSource + " [" + rec.recordId + "]";
    spec.experimentalPeaks = rec.spectrum.peaks;
    spec.experimentalCurvePoints = rec.spectrum.curvePoints;
    spec.similarityScore = rec.matchScore;

    m_clearCompBtn->setEnabled(true);
    m_plotWidget->setSpectrum(spec);
    updateViewForCurrentTab();
}

void SpectroscopyDialog::onClearComparisonClicked() {
    auto &spec = currentSpectrumData();
    spec.hasExperimentalData = false;
    spec.experimentalPeaks.clear();
    spec.experimentalCurvePoints.clear();
    spec.similarityScore = 0.0;
    m_clearCompBtn->setEnabled(false);
    m_plotWidget->setSpectrum(spec);
    updateViewForCurrentTab();
}

void SpectroscopyDialog::onOpenWebRecordClicked() {
    int row = m_dbResultsTable->currentRow();
    if (row < 0 || row >= m_currentSearchResults.size()) return;
    const auto &rec = m_currentSearchResults[row];
    if (!rec.recordUrl.isEmpty()) {
        QDesktopServices::openUrl(QUrl(rec.recordUrl));
    }
}

void SpectroscopyDialog::onImportExperimentalClicked() {
    QString path = QFileDialog::getOpenFileName(this, "Import Experimental Spectrum", "",
                                                "Spectroscopy Files (*.jdx *.dx *.csv *.txt);;JCAMP-DX (*.jdx *.dx);;CSV Files (*.csv)");
    if (path.isEmpty()) return;

    QString error;
    bool ok = false;
    auto &spec = currentSpectrumData();
    if (path.endsWith(".jdx", Qt::CaseInsensitive) || path.endsWith(".dx", Qt::CaseInsensitive)) {
        ok = spec.loadJcampDx(path, error);
    } else {
        ok = spec.loadCsv(path, error);
    }

    if (ok) {
        updateViewForCurrentTab();
        QMessageBox::information(this, "Import Successful", "Successfully imported experimental spectrum:\n" + path);
    } else {
        QMessageBox::warning(this, "Import Error", "Failed to parse spectrum file:\n" + error);
    }
}

void SpectroscopyDialog::onExportCsvClicked() {
    QString path = QFileDialog::getSaveFileName(this, "Export Spectrum Data", "spectrum_data.csv", "CSV Files (*.csv)");
    if (path.isEmpty()) return;

    if (currentSpectrumData().exportCsv(path)) {
        QMessageBox::information(this, "Export Successful", "Spectrum data exported to:\n" + path);
    }
}

void SpectroscopyDialog::onExportPlotClicked() {
    QString path = QFileDialog::getSaveFileName(this, "Export Spectrum Plot", "spectrum_plot.png", "PNG Images (*.png)");
    if (path.isEmpty()) return;

    QPixmap pix = m_plotWidget->grab();
    pix.save(path);
    QMessageBox::information(this, "Export Successful", "Spectrum plot saved to:\n" + path);
}

void SpectroscopyDialog::onCopyPeaksClicked() {
    QString text;
    const auto &spec = currentSpectrumData();
    text += "# " + spec.title + " Peak Table\n";
    text += "Position\tIntensity\tMultiplicity\tIntegration\tAssignment\n";
    for (const auto &pk : spec.peaks) {
        text += QString("%1\t%2\t%3\t%4\t%5\n")
                .arg(pk.position, 0, 'f', 4)
                .arg(pk.intensity, 0, 'f', 1)
                .arg(pk.multiplicity)
                .arg(pk.integration)
                .arg(pk.assignment);
    }
    QApplication::clipboard()->setText(text);
}

} // namespace MolForge
