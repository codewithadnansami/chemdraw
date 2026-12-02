#include "tlc/TlcPlate.h"
#include <QPainter>
#include <QPainterPath>
#include <algorithm>

namespace MolForge {

void TlcPlate::addLane(const QString &label) {
    laneCount++;
    laneLabels.append(label.isEmpty() ? QString::number(laneCount) : label);
}

void TlcPlate::removeLane(int idx) {
    if (laneCount <= 1 || idx < 0 || idx >= laneCount) return;
    spots.removeIf([idx](const TlcSpot &s) { return s.lane == idx; });
    for (auto &s : spots) {
        if (s.lane > idx) s.lane--;
    }
    if (idx < laneLabels.size()) laneLabels.removeAt(idx);
    laneCount--;
}

void TlcPlate::duplicateLane(int idx) {
    if (idx < 0 || idx >= laneCount) return;
    int newLane = laneCount;
    laneCount++;
    QString newLabel = laneLabel(idx) + " (copy)";
    laneLabels.append(newLabel);

    QList<TlcSpot> cloned;
    for (const auto &s : spots) {
        if (s.lane == idx) {
            TlcSpot c = s;
            c.lane = newLane;
            cloned.append(c);
        }
    }
    spots.append(cloned);
}

void TlcPlate::moveLane(int fromIdx, int toIdx) {
    if (fromIdx < 0 || fromIdx >= laneCount || toIdx < 0 || toIdx >= laneCount || fromIdx == toIdx) return;
    if (fromIdx < laneLabels.size() && toIdx < laneLabels.size()) {
        laneLabels.swapItemsAt(fromIdx, toIdx);
    }
    for (auto &s : spots) {
        if (s.lane == fromIdx) s.lane = toIdx;
        else if (s.lane == toIdx) s.lane = fromIdx;
    }
}

void TlcPlate::removeSpot(int spotIdx) {
    if (spotIdx >= 0 && spotIdx < spots.size()) {
        spots.removeAt(spotIdx);
    }
}

void TlcPlate::duplicateSpot(int spotIdx) {
    if (spotIdx >= 0 && spotIdx < spots.size()) {
        TlcSpot sp = spots[spotIdx];
        sp.rf = std::clamp(sp.rf + 0.05, 0.0, 1.0);
        spots.append(sp);
    }
}

void TlcPlate::render(QPainter *painter, const QPointF &topLeft) const {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    QRectF plateRect(topLeft.x(), topLeft.y(), width, height);

    // 1. Plate silica background based on visualization mode
    QColor plateBg = QColor(0xfc, 0xfc, 0xfc);
    QColor borderCol = QColor(0xaa, 0xaa, 0xaa);
    QColor pencilCol = QColor(0x66, 0x66, 0x66);

    if (visualization == TlcVisualization::UV_254nm) {
        // UV 254 nm: Fluorescent F254 silica indicator (vibrant emerald green, Image 3a, 5, 7b)
        plateBg = QColor(0x38, 0xef, 0x7d);
        borderCol = QColor(0x11, 0x99, 0x8e);
        pencilCol = QColor(0x0a, 0x5c, 0x54);
    } else if (visualization == TlcVisualization::UV_365nm) {
        // UV 365 nm: Dark blue/violet transilluminator background (Image 2, 7c)
        plateBg = QColor(0x0f, 0x0f, 0x2d);
        borderCol = QColor(0x16, 0x21, 0x3e);
        pencilCol = QColor(0x5c, 0x62, 0x8c);
    } else if (stain == TlcStain::PAnisaldehyde) {
        plateBg = QColor(0xff, 0xfd, 0xeb); // Warm cream
    } else if (stain == TlcStain::Iodine) {
        plateBg = QColor(0xfc, 0xf7, 0xe8); // Faint yellowish silica
    } else if (stain == TlcStain::KMnO4) {
        plateBg = QColor(0xf3, 0xe5, 0xf5); // Faint purple background
    }

    // Plate shadow & fill
    painter->fillRect(plateRect.translated(3, 3), QColor(0, 0, 0, 40));
    painter->fillRect(plateRect, plateBg);

    // Scanned Plate Image Overlay
    if (hasOverlayImage && !overlayImage.isNull()) {
        painter->save();
        painter->setOpacity(overlayOpacity);
        painter->drawImage(plateRect, overlayImage);
        painter->restore();
    }

    painter->setPen(QPen(borderCol, 1.2));
    painter->drawRect(plateRect);

    // 2. Solvent front line (top)
    double frontY = topLeft.y() + solventFrontOffset;
    painter->setPen(QPen(pencilCol, 1.0, Qt::DashLine));
    painter->drawLine(QPointF(topLeft.x() + 5, frontY), QPointF(topLeft.x() + width - 5, frontY));

    // Solvent front label
    QFont f = painter->font();
    f.setPixelSize(9);
    f.setBold(true);
    painter->setFont(f);
    painter->setPen(pencilCol);
    painter->drawText(QPointF(topLeft.x() + 8, frontY - 4), "Solvent Front (Rf = 1.00)");

    // 3. Origin line (bottom)
    double origY = topLeft.y() + height - originOffset;
    painter->setPen(QPen(pencilCol, 1.0, Qt::SolidLine));
    painter->drawLine(QPointF(topLeft.x() + 5, origY), QPointF(topLeft.x() + width - 5, origY));
    painter->drawText(QPointF(topLeft.x() + 8, origY + 14), "Origin Line (Rf = 0.00)");

    // Lane origin tick marks & sample labels (matching Image 2 & 4)
    QFont laneFont = painter->font();
    laneFont.setPixelSize(9);
    laneFont.setBold(false);
    painter->setFont(laneFont);

    for (int l = 0; l < laneCount; ++l) {
        double lx = topLeft.x() + laneToX(l);
        painter->setPen(QPen(pencilCol, 1.0));
        painter->drawLine(QPointF(lx, origY - 3), QPointF(lx, origY + 3));

        // Display sample name or lane number
        QString lbl = laneLabel(l);
        painter->drawText(QRectF(lx - 25, origY + 4, 50, 14), Qt::AlignCenter, lbl);
    }

    // 4. Render Spots
    for (const auto &sp : spots) {
        if (sp.lane < 0 || sp.lane >= laneCount) continue;
        double sx = topLeft.x() + laneToX(sp.lane);
        double sy = topLeft.y() + rfToY(sp.rf);

        QColor spotColor = sp.color;
        if (visualization == TlcVisualization::UV_254nm) {
            // UV 254nm quenching: conjugated rings/analytes absorb UV and extinguish green fluorescence -> dark black/purple (Image 3a, 5, 7b)
            spotColor = QColor(0x1a, 0x05, 0x26, 235);
        } else if (visualization == TlcVisualization::UV_365nm) {
            // UV 365nm emission: fluorophores glow bright electric cyan / orange / yellow (Image 2, 7c)
            spotColor = (sp.color == QColor(0x8d, 0x6e, 0x63)) ? QColor(0x00, 0xf2, 0xfe, 240) : sp.color;
        } else if (stain == TlcStain::Iodine) {
            spotColor = QColor(0xb5, 0x70, 0x22, 230); // Warm iodine amber
        } else if (stain == TlcStain::PAnisaldehyde) {
            spotColor = QColor(0xc2, 0x18, 0x5b, 220); // Hot pink / violet
        } else if (stain == TlcStain::Ninhydrin) {
            spotColor = QColor(0x4a, 0x14, 0x8c, 230); // Ruhemann's purple
        } else if (stain == TlcStain::KMnO4) {
            spotColor = QColor(0xfd, 0xd8, 0x35, 230); // Oxidized yellow spot
        }

        QRectF spotRect(sx - sp.width / 2.0, sy - sp.height / 2.0, sp.width, sp.height);
        painter->setPen(Qt::NoPen);
        painter->setBrush(spotColor);

        if (sp.shape == TlcSpotShape::Oval) {
            painter->drawEllipse(spotRect);
        } else if (sp.shape == TlcSpotShape::Crescent) {
            QPainterPath path;
            path.moveTo(spotRect.left(), spotRect.center().y());
            path.quadTo(spotRect.center().x(), spotRect.top() - 3, spotRect.right(), spotRect.center().y());
            path.quadTo(spotRect.center().x(), spotRect.bottom(), spotRect.left(), spotRect.center().y());
            painter->drawPath(path);
        } else if (sp.shape == TlcSpotShape::Tailing) {
            // Authentic tailing: pear shape tapering down towards origin (Image 1)
            QPainterPath tailPath;
            tailPath.moveTo(spotRect.left() + 2, spotRect.center().y());
            tailPath.quadTo(spotRect.center().x(), spotRect.top() - 2, spotRect.right() - 2, spotRect.center().y());
            tailPath.quadTo(spotRect.center().x(), spotRect.bottom() + 8, spotRect.left() + 2, spotRect.center().y());
            painter->drawPath(tailPath);
        } else {
            // Smear
            painter->drawRoundedRect(spotRect.adjusted(-2, 0, 2, 8), 4, 4);
        }

        // Rf numeric label & horizontal guide line (matching Image 1 & 4)
        if (showRfLabels) {
            painter->setPen(QPen(pencilCol, 0.7, Qt::DotLine));
            painter->drawLine(QPointF(spotRect.right(), sy), QPointF(spotRect.right() + 12, sy));

            painter->setPen(pencilCol);
            QFont rfFont = painter->font();
            rfFont.setPixelSize(8);
            rfFont.setBold(true);
            painter->setFont(rfFont);
            QString rfStr = QString("Rf %1").arg(sp.rf, 0, 'f', 2);
            if (!sp.sampleName.isEmpty()) rfStr += " (" + sp.sampleName + ")";
            painter->drawText(QPointF(spotRect.right() + 14, sy + 3), rfStr);
        }
    }

    painter->restore();
}

QJsonObject TlcPlate::toJson() const {
    QJsonObject obj;
    obj["width"] = width;
    obj["height"] = height;
    obj["laneCount"] = laneCount;
    obj["originOffset"] = originOffset;
    obj["solventFrontOffset"] = solventFrontOffset;
    obj["showRfLabels"] = showRfLabels;
    obj["visualization"] = static_cast<int>(visualization);
    obj["stain"] = static_cast<int>(stain);

    QJsonArray labelsArr;
    for (const auto &lbl : laneLabels) labelsArr.append(lbl);
    obj["laneLabels"] = labelsArr;

    QJsonArray arr;
    for (const auto &sp : spots) {
        arr.append(sp.toJson());
    }
    obj["spots"] = arr;
    return obj;
}

TlcPlate TlcPlate::fromJson(const QJsonObject &json) {
    TlcPlate p;
    p.width = json["width"].toDouble(180.0);
    p.height = json["height"].toDouble(240.0);
    p.laneCount = json["laneCount"].toInt(3);
    p.originOffset = json["originOffset"].toDouble(30.0);
    p.solventFrontOffset = json["solventFrontOffset"].toDouble(25.0);
    p.showRfLabels = json["showRfLabels"].toBool(true);
    p.visualization = static_cast<TlcVisualization>(json["visualization"].toInt(0));
    p.stain = static_cast<TlcStain>(json["stain"].toInt(0));

    if (json.contains("laneLabels")) {
        p.laneLabels.clear();
        for (const auto &v : json["laneLabels"].toArray()) p.laneLabels.append(v.toString());
    }

    if (json.contains("spots")) {
        for (const auto &val : json["spots"].toArray()) {
            p.spots.append(TlcSpot::fromJson(val.toObject()));
        }
    }
    return p;
}

} // namespace MolForge
