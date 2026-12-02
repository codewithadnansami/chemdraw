#include "Bond.h"

namespace MolForge {

Bond::Bond(uint64_t id, uint64_t atom1, uint64_t atom2, BondOrder order, BondStyle style)
    : m_id(id), m_atom1Id(atom1), m_atom2Id(atom2), m_order(order), m_style(style) {
}

QJsonObject Bond::toJson() const {
    QJsonObject obj;
    obj["id"] = static_cast<qint64>(m_id);
    obj["atom1Id"] = static_cast<qint64>(m_atom1Id);
    obj["atom2Id"] = static_cast<qint64>(m_atom2Id);
    obj["order"] = static_cast<int>(m_order);
    obj["style"] = static_cast<int>(m_style);
    if (m_stereo != BondStereo::None) obj["stereo"] = static_cast<int>(m_stereo);
    if (m_color != Qt::black) obj["color"] = m_color.name(QColor::HexArgb);
    if (m_highlightColor.isValid() && m_highlightColor != Qt::transparent) obj["highlight"] = m_highlightColor.name(QColor::HexArgb);
    if (m_topology != "Unspecified") obj["topology"] = m_topology;
    if (m_reactingCenter != "Unspecified") obj["reactingCenter"] = m_reactingCenter;
    if (!m_stereoLabel.isEmpty()) obj["stereoLabel"] = m_stereoLabel;
    if (m_customThickness > 0.0) obj["thickness"] = m_customThickness;
    return obj;
}

Bond Bond::fromJson(const QJsonObject &json) {
    Bond bond;
    bond.setId(static_cast<uint64_t>(json["id"].toInteger(0)));
    bond.setAtom1Id(static_cast<uint64_t>(json["atom1Id"].toInteger(0)));
    bond.setAtom2Id(static_cast<uint64_t>(json["atom2Id"].toInteger(0)));
    bond.setOrder(static_cast<BondOrder>(json["order"].toInt(1)));
    bond.setStyle(static_cast<BondStyle>(json["style"].toInt(0)));
    bond.setStereo(static_cast<BondStereo>(json["stereo"].toInt(0)));
    if (json.contains("color")) bond.setColor(QColor(json["color"].toString()));
    if (json.contains("highlight")) bond.setHighlightColor(QColor(json["highlight"].toString()));
    if (json.contains("topology")) bond.setTopology(json["topology"].toString());
    if (json.contains("reactingCenter")) bond.setReactingCenter(json["reactingCenter"].toString());
    if (json.contains("stereoLabel")) bond.setStereoLabel(json["stereoLabel"].toString());
    if (json.contains("thickness")) bond.setCustomThickness(json["thickness"].toDouble());
    return bond;
}

} // namespace MolForge
