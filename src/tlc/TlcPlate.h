#pragma once

#include <QColor>
#include <QList>
#include <QPointF>
#include <QRectF>
#include <QJsonObject>
#include <QJsonArray>
#include <QPainter>
#include <QStringList>
#include <QImage>

namespace MolForge {

enum class TlcSpotShape {
    Oval = 0,
    Crescent = 1,
    Tailing = 2,
    Smear = 3
};

enum class TlcVisualization {
    Daylight = 0,
    UV_254nm = 1, // Fluorescent green silica plate with dark quenching spots
    UV_365nm = 2  // Dark blue/violet background with glowing fluorescent spots
};

enum class TlcStain {
    None = 0,
    Iodine = 1,             // Brown / amber spots
    PAnisaldehyde = 2,      // Pink / purple / violet spots
    KMnO4 = 3,              // Yellow spots on purple background
    Ninhydrin = 4,          // Purple / Ruhemann's purple (amino acids)
    PhosphomolybdicAcid = 5 // Deep blue/green spots
};

struct TlcSpot {
    int lane{0};
    double rf{0.5}; // 0.0 at origin line to 1.0 at solvent front
    double width{12.0};
    double height{16.0};
    QColor color{QColor(0x8d, 0x6e, 0x63)}; // Iodine amber default
    TlcSpotShape shape{TlcSpotShape::Oval};
    QString sampleName; // Name of compound or analyte

    QJsonObject toJson() const {
        QJsonObject obj;
        obj["lane"] = lane;
        obj["rf"] = rf;
        obj["width"] = width;
        obj["height"] = height;
        obj["color"] = color.name(QColor::HexArgb);
        obj["shape"] = static_cast<int>(shape);
        obj["sampleName"] = sampleName;
        return obj;
    }

    static TlcSpot fromJson(const QJsonObject &json) {
        TlcSpot s;
        s.lane = json["lane"].toInt(0);
        s.rf = json["rf"].toDouble(0.5);
        s.width = json["width"].toDouble(12.0);
        s.height = json["height"].toDouble(16.0);
        if (json.contains("color")) s.color = QColor(json["color"].toString());
        s.shape = static_cast<TlcSpotShape>(json["shape"].toInt(0));
        s.sampleName = json["sampleName"].toString();
        return s;
    }
};

class TlcPlate {
public:
    double width{180.0};
    double height{240.0};
    int laneCount{3};
    QStringList laneLabels{"1", "2", "3"};
    double originOffset{30.0};       // Distance from bottom to origin line
    double solventFrontOffset{25.0}; // Distance from top to solvent front
    bool showRfLabels{true};
    TlcVisualization visualization{TlcVisualization::Daylight};
    TlcStain stain{TlcStain::None};
    QList<TlcSpot> spots;

    // Scanned Plate Image Overlay
    bool hasOverlayImage{false};
    QImage overlayImage;
    double overlayOpacity{0.5};

    double travelDistance() const {
        return height - (originOffset + solventFrontOffset);
    }

    double rfToY(double rf) const {
        double travel = travelDistance();
        double originY = height - originOffset;
        return originY - (rf * travel);
    }

    double yToRf(double y) const {
        double travel = travelDistance();
        if (travel <= 0.0) return 0.0;
        double originY = height - originOffset;
        double rf = (originY - y) / travel;
        return std::clamp(rf, 0.0, 1.0);
    }

    double laneToX(int lane) const {
        if (laneCount <= 0) return width / 2.0;
        double margin = 25.0;
        double usableWidth = width - 2.0 * margin;
        if (laneCount == 1) return width / 2.0;
        return margin + (lane / static_cast<double>(laneCount - 1)) * usableWidth;
    }

    QString laneLabel(int lane) const {
        if (lane >= 0 && lane < laneLabels.size()) return laneLabels[lane];
        return QString::number(lane + 1);
    }

    void setLaneLabel(int lane, const QString &lbl) {
        while (laneLabels.size() <= lane) laneLabels.append(QString::number(laneLabels.size() + 1));
        laneLabels[lane] = lbl;
    }

    void addLane(const QString &label = "");
    void removeLane(int idx);
    void duplicateLane(int idx);
    void moveLane(int fromIdx, int toIdx);
    void removeSpot(int spotIdx);
    void duplicateSpot(int spotIdx);

    void render(QPainter *painter, const QPointF &topLeft) const;

    QJsonObject toJson() const;
    static TlcPlate fromJson(const QJsonObject &json);
};

} // namespace MolForge
