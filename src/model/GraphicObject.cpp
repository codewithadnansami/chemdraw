#include "GraphicObject.h"
#include <QJsonArray>

namespace MolForge {

QJsonObject TLCSpot::toJson() const {
    QJsonObject obj;
    obj["lane"] = lane;
    obj["rf"] = rf;
    obj["width"] = width;
    obj["height"] = height;
    obj["color"] = color.name();
    obj["tailing"] = tailing;
    obj["uv254"] = visibleUV254;
    obj["uv365"] = visibleUV365;
    return obj;
}

TLCSpot TLCSpot::fromJson(const QJsonObject &json) {
    TLCSpot spot;
    spot.lane = json["lane"].toInt(0);
    spot.rf = json["rf"].toDouble(0.5);
    spot.width = json["width"].toDouble(14.0);
    spot.height = json["height"].toDouble(10.0);
    spot.color = QColor(json["color"].toString("#555555"));
    spot.tailing = json["tailing"].toDouble(0.0);
    spot.visibleUV254 = json["uv254"].toBool(true);
    spot.visibleUV365 = json["uv365"].toBool(false);
    return spot;
}

QJsonObject PlasmidFeature::toJson() const {
    QJsonObject obj;
    obj["name"] = name;
    obj["start"] = startBp;
    obj["end"] = endBp;
    obj["color"] = color.name();
    obj["clockwise"] = clockwise;
    obj["type"] = type;
    return obj;
}

PlasmidFeature PlasmidFeature::fromJson(const QJsonObject &json) {
    PlasmidFeature feat;
    feat.name = json["name"].toString();
    feat.startBp = json["start"].toInt(0);
    feat.endBp = json["end"].toInt(1000);
    feat.color = QColor(json["color"].toString("#3498db"));
    feat.clockwise = json["clockwise"].toBool(true);
    feat.type = json["type"].toString("CDS");
    return feat;
}

QJsonObject RestrictionSite::toJson() const {
    QJsonObject obj;
    obj["enzyme"] = enzyme;
    obj["pos"] = positionBp;
    return obj;
}

RestrictionSite RestrictionSite::fromJson(const QJsonObject &json) {
    RestrictionSite site;
    site.enzyme = json["enzyme"].toString();
    site.positionBp = json["pos"].toInt(0);
    return site;
}

GraphicObject::GraphicObject(uint64_t id, GraphicObjectType type)
    : m_id(id), m_type(type) {
}

QRectF GraphicObject::boundingRect() const {
    switch (m_type) {
        case GraphicObjectType::Text:
            return QRectF(m_pos.x(), m_pos.y(), 220.0,
                          std::max(24.0, m_text.count('\n') * m_fontSize * 1.5 + m_fontSize * 1.8));
        case GraphicObjectType::Bracket:
            return m_rect.translated(m_pos);
        case GraphicObjectType::CurvedArrow: {
            double minX = std::min({m_pos.x(), m_ctrl1.x(), m_ctrl2.x(), m_endPoint.x()});
            double maxX = std::max({m_pos.x(), m_ctrl1.x(), m_ctrl2.x(), m_endPoint.x()});
            double minY = std::min({m_pos.y(), m_ctrl1.y(), m_ctrl2.y(), m_endPoint.y()});
            double maxY = std::max({m_pos.y(), m_ctrl1.y(), m_ctrl2.y(), m_endPoint.y()});
            return QRectF(minX - 5, minY - 5, maxX - minX + 10, maxY - minY + 10);
        }
        case GraphicObjectType::Shape:
            return m_rect.translated(m_pos);
        case GraphicObjectType::TLCPlate:
            return QRectF(m_pos.x(), m_pos.y(), m_rect.width(), m_rect.height());
        case GraphicObjectType::PlasmidMap:
            return QRectF(m_pos.x() - m_plasmidRadius - 40, m_pos.y() - m_plasmidRadius - 40,
                          (m_plasmidRadius + 40) * 2, (m_plasmidRadius + 40) * 2);
        case GraphicObjectType::Orbital:
            return QRectF(m_pos.x() - m_orbitalSize - 5, m_pos.y() - m_orbitalSize - 5,
                          (m_orbitalSize + 5) * 2, (m_orbitalSize + 5) * 2);
        case GraphicObjectType::MassFragmentation:
            return QRectF(m_fragStart, m_fragEnd).normalized().adjusted(-40, -40, 40, 40);
        case GraphicObjectType::PenCurve:
            return m_penPoints.isEmpty() ? QRectF(m_pos, m_pos) : m_penPoints.boundingRect().adjusted(-5, -5, 5, 5);
        case GraphicObjectType::MonomerSequence:
            return QRectF(m_pos.x(), m_pos.y(), std::max(80.0, m_monomers.size() * 55.0), 32.0);
        case GraphicObjectType::QueryAnnotation:
            return QRectF(m_pos.x() - 15, m_pos.y() - 15, 30, 30);
        case GraphicObjectType::TransitionState:
            return m_rect.isEmpty() ? QRectF(m_pos.x() - 40, m_pos.y() - 30, 80, 60) : m_rect.translated(m_pos);
        case GraphicObjectType::LonePair:
            return QRectF(m_pos.x() - 10, m_pos.y() - 10, 20, 20);
        case GraphicObjectType::ReactionPlus:
            return QRectF(m_pos.x() - 15, m_pos.y() - 15, 30, 30);
    }
    return QRectF(m_pos.x(), m_pos.y(), 100, 100);
}

void GraphicObject::translate(const QPointF &delta) {
    m_pos += delta;
    if (m_type == GraphicObjectType::CurvedArrow) {
        m_ctrl1 += delta;
        m_ctrl2 += delta;
        m_endPoint += delta;
    } else if (m_type == GraphicObjectType::MassFragmentation) {
        m_fragStart += delta;
        m_fragEnd += delta;
    } else if (m_type == GraphicObjectType::PenCurve) {
        m_penPoints.translate(delta);
    }
}

QJsonObject GraphicObject::toJson() const {
    QJsonObject obj;
    obj["id"] = static_cast<qint64>(m_id);
    obj["type"] = static_cast<int>(m_type);
    obj["posX"] = m_pos.x();
    obj["posY"] = m_pos.y();
    obj["rectX"] = m_rect.x();
    obj["rectY"] = m_rect.y();
    obj["rectW"] = m_rect.width();
    obj["rectH"] = m_rect.height();
    obj["rotation"] = m_rotation;
    if (!m_visible) obj["visible"] = false;

    // Text
    obj["text"] = m_text;
    obj["richText"] = m_richText;
    obj["textAlignment"] = m_textAlignment;
    obj["fontSize"] = m_fontSize;
    obj["fontFamily"] = m_fontFamily;
    obj["bold"] = m_bold;
    obj["italic"] = m_italic;
    obj["underline"] = m_underline;
    obj["color"] = m_color.name();

    // Bracket
    obj["bracketType"] = static_cast<int>(m_bracketType);
    obj["bracketLabel"] = m_bracketLabel;

    // Curved Arrow
    obj["ctrl1X"] = m_ctrl1.x();
    obj["ctrl1Y"] = m_ctrl1.y();
    obj["ctrl2X"] = m_ctrl2.x();
    obj["ctrl2Y"] = m_ctrl2.y();
    obj["endX"] = m_endPoint.x();
    obj["endY"] = m_endPoint.y();
    obj["singleBarb"] = m_singleBarb;

    // Shape
    obj["shapeType"] = static_cast<int>(m_shapeType);
    obj["fillColor"] = m_fillColor.name(QColor::HexArgb);
    obj["strokeWidth"] = m_strokeWidth;

    // TLC
    obj["tlcLanes"] = m_tlcLanes;
    obj["tlcSolventFront"] = m_tlcSolventFront;
    obj["tlcOrigin"] = m_tlcOrigin;
    obj["tlcUv"] = m_tlcUvMode;
    QJsonArray spotsArr;
    for (const auto &s : m_tlcSpots) spotsArr.append(s.toJson());
    obj["tlcSpots"] = spotsArr;

    // Plasmid
    obj["plasmidTotalBp"] = m_plasmidTotalBp;
    obj["plasmidRadius"] = m_plasmidRadius;
    QJsonArray featsArr;
    for (const auto &f : m_plasmidFeatures) featsArr.append(f.toJson());
    obj["plasmidFeatures"] = featsArr;

    QJsonArray sitesArr;
    for (const auto &s : m_restrictionSites) sitesArr.append(s.toJson());
    obj["restrictionSites"] = sitesArr;

    // Orbital
    obj["orbitalType"] = static_cast<int>(m_orbitalType);
    obj["orbitalAngle"] = m_orbitalAngle;
    obj["orbitalSize"] = m_orbitalSize;
    obj["orbitalPosColor"] = m_orbitalPosColor.name();
    obj["orbitalNegColor"] = m_orbitalNegColor.name();
    obj["showNodalPlane"] = m_showNodalPlane;
    obj["orbitalLabel"] = m_orbitalLabel;
    obj["electronCount"] = m_electronCount;
    obj["is3D"] = m_is3D;

    // Mass Fragmentation
    obj["fragStartX"] = m_fragStart.x();
    obj["fragStartY"] = m_fragStart.y();
    obj["fragEndX"] = m_fragEnd.x();
    obj["fragEndY"] = m_fragEnd.y();
    obj["fragMass1"] = m_fragMass1;
    obj["fragMass2"] = m_fragMass2;
    obj["fragFormula1"] = m_fragFormula1;
    obj["fragFormula2"] = m_fragFormula2;

    // Pen
    QJsonArray penArr;
    for (const auto &pt : m_penPoints) {
        QJsonObject pObj;
        pObj["x"] = pt.x();
        pObj["y"] = pt.y();
        penArr.append(pObj);
    }
    obj["penPoints"] = penArr;
    obj["curveDashed"] = m_curveDashed;
    obj["curveClosed"] = m_curveClosed;
    obj["curveFilled"] = m_curveFilled;
    obj["curveArrowAtStart"] = m_curveArrowAtStart;
    obj["curveArrowAtEnd"] = m_curveArrowAtEnd;

    // Monomer sequence
    QJsonArray monArr;
    for (const auto &m : m_monomers) monArr.append(m);
    obj["monomers"] = monArr;

    // Query annotation
    obj["querySymbol"] = m_querySymbol;

    return obj;
}

GraphicObject GraphicObject::fromJson(const QJsonObject &json) {
    GraphicObject obj(static_cast<uint64_t>(json["id"].toInteger(0)),
                      static_cast<GraphicObjectType>(json["type"].toInt(0)));
    obj.setPosition(QPointF(json["posX"].toDouble(0), json["posY"].toDouble(0)));
    obj.setRect(QRectF(json["rectX"].toDouble(0), json["rectY"].toDouble(0),
                       json["rectW"].toDouble(100), json["rectH"].toDouble(100)));
    obj.setRotation(json["rotation"].toDouble(0.0));
    obj.setVisible(json["visible"].toBool(true));

    obj.setText(json["text"].toString("Text"));
    obj.setRichText(json["richText"].toString());
    obj.setTextAlignment(json["textAlignment"].toInt(0));
    obj.setFontSize(json["fontSize"].toInt(12));
    obj.setFontFamily(json["fontFamily"].toString("Helvetica"));
    obj.setBold(json["bold"].toBool(false));
    obj.setItalic(json["italic"].toBool(false));
    obj.setUnderline(json["underline"].toBool(false));
    obj.setColor(QColor(json["color"].toString("#000000")));

    obj.setBracketType(static_cast<BracketType>(json["bracketType"].toInt(0)));
    obj.setBracketLabel(json["bracketLabel"].toString("n"));

    obj.setControlPoint1(QPointF(json["ctrl1X"].toDouble(20), json["ctrl1Y"].toDouble(-20)));
    obj.setControlPoint2(QPointF(json["ctrl2X"].toDouble(80), json["ctrl2Y"].toDouble(-20)));
    obj.setEndPoint(QPointF(json["endX"].toDouble(100), json["endY"].toDouble(0)));
    obj.setSingleBarb(json["singleBarb"].toBool(false));

    obj.setShapeType(static_cast<ShapeType>(json["shapeType"].toInt(0)));
    obj.setFillColor(QColor(json["fillColor"].toString("#00000000")));
    obj.setStrokeWidth(json["strokeWidth"].toDouble(1.5));

    obj.setTlcLanes(json["tlcLanes"].toInt(4));
    obj.setTlcSolventFront(json["tlcSolventFront"].toDouble(130.0));
    obj.setTlcOrigin(json["tlcOrigin"].toDouble(20.0));
    obj.setTlcUvMode(json["tlcUv"].toBool(false));
    const QJsonArray spotsArr = json["tlcSpots"].toArray();
    for (const auto &v : spotsArr) obj.addTlcSpot(TLCSpot::fromJson(v.toObject()));

    obj.setPlasmidTotalBp(json["plasmidTotalBp"].toInt(4500));
    obj.setPlasmidRadius(json["plasmidRadius"].toDouble(80.0));
    const QJsonArray featsArr = json["plasmidFeatures"].toArray();
    for (const auto &v : featsArr) obj.addPlasmidFeature(PlasmidFeature::fromJson(v.toObject()));

    const QJsonArray sitesArr = json["restrictionSites"].toArray();
    for (const auto &v : sitesArr) obj.addRestrictionSite(RestrictionSite::fromJson(v.toObject()));

    obj.setOrbitalType(static_cast<OrbitalType>(json["orbitalType"].toInt(1)));
    obj.setOrbitalAngle(json["orbitalAngle"].toDouble(0.0));
    obj.setOrbitalSize(json["orbitalSize"].toDouble(22.0));
    obj.setOrbitalPosColor(QColor(json["orbitalPosColor"].toString("#3498db")));
    obj.setOrbitalNegColor(QColor(json["orbitalNegColor"].toString("#f39c12")));
    obj.setShowNodalPlane(json["showNodalPlane"].toBool(false));
    obj.setOrbitalLabel(json["orbitalLabel"].toString());
    obj.setElectronCount(json["electronCount"].toInt(0));
    obj.setIs3D(json["is3D"].toBool(true));

    obj.setFragStart(QPointF(json["fragStartX"].toDouble(0), json["fragStartY"].toDouble(0)));
    obj.setFragEnd(QPointF(json["fragEndX"].toDouble(0), json["fragEndY"].toDouble(0)));
    obj.setFragMass1(json["fragMass1"].toDouble(0.0));
    obj.setFragMass2(json["fragMass2"].toDouble(0.0));
    obj.setFragFormula1(json["fragFormula1"].toString());
    obj.setFragFormula2(json["fragFormula2"].toString());

    if (json.contains("penPoints")) {
        QPolygonF penPts;
        const QJsonArray penArr = json["penPoints"].toArray();
        for (const auto &v : penArr) {
            QJsonObject pObj = v.toObject();
            penPts.append(QPointF(pObj["x"].toDouble(0), pObj["y"].toDouble(0)));
        }
        obj.setPenPoints(penPts);
    }
    obj.setCurveDashed(json["curveDashed"].toBool(false));
    obj.setCurveClosed(json["curveClosed"].toBool(false));
    obj.setCurveFilled(json["curveFilled"].toBool(false));
    obj.setCurveArrowAtStart(json["curveArrowAtStart"].toBool(false));
    obj.setCurveArrowAtEnd(json["curveArrowAtEnd"].toBool(false));

    if (json.contains("monomers")) {
        QStringList mList;
        const QJsonArray monArr = json["monomers"].toArray();
        for (const auto &v : monArr) mList.append(v.toString());
        obj.setMonomers(mList);
    }

    obj.setQuerySymbol(json["querySymbol"].toString());

    return obj;
}

} // namespace MolForge
