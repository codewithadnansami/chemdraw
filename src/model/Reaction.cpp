#include "Reaction.h"
#include <QJsonArray>

namespace MolForge {

ReactionArrow::ReactionArrow(uint64_t id, ReactionArrowType type, const QPointF &start, const QPointF &end)
    : m_id(id), m_type(type), m_start(start), m_end(end) {
}

QJsonObject ReactionArrow::toJson() const {
    QJsonObject obj;
    obj["id"] = static_cast<qint64>(m_id);
    obj["type"] = static_cast<int>(m_type);
    obj["startX"] = m_start.x();
    obj["startY"] = m_start.y();
    obj["endX"] = m_end.x();
    obj["endY"] = m_end.y();
    if (!m_conditionsAbove.isEmpty()) obj["above"] = m_conditionsAbove;
    if (!m_conditionsBelow.isEmpty()) obj["below"] = m_conditionsBelow;
    return obj;
}

ReactionArrow ReactionArrow::fromJson(const QJsonObject &json) {
    ReactionArrow arrow;
    arrow.setId(static_cast<uint64_t>(json["id"].toInteger(0)));
    arrow.setType(static_cast<ReactionArrowType>(json["type"].toInt(0)));
    arrow.setStart(QPointF(json["startX"].toDouble(0), json["startY"].toDouble(0)));
    arrow.setEnd(QPointF(json["endX"].toDouble(100), json["endY"].toDouble(0)));
    arrow.setConditionsAbove(json["above"].toString());
    arrow.setConditionsBelow(json["below"].toString());
    return arrow;
}

Reaction::Reaction(uint64_t id, const QString &name)
    : m_id(id), m_name(name) {
}

QJsonObject Reaction::toJson() const {
    QJsonObject obj;
    obj["id"] = static_cast<qint64>(m_id);
    obj["name"] = m_name;
    obj["arrow"] = m_arrow.toJson();

    QJsonArray rArr;
    for (uint64_t rId : m_reactantIds) rArr.append(static_cast<qint64>(rId));
    obj["reactants"] = rArr;

    QJsonArray pArr;
    for (uint64_t pId : m_productIds) pArr.append(static_cast<qint64>(pId));
    obj["products"] = pArr;

    return obj;
}

Reaction Reaction::fromJson(const QJsonObject &json) {
    Reaction rxn(static_cast<uint64_t>(json["id"].toInteger(0)), json["name"].toString());
    rxn.setArrow(ReactionArrow::fromJson(json["arrow"].toObject()));

    const QJsonArray rArr = json["reactants"].toArray();
    for (const auto &v : rArr) rxn.addReactant(static_cast<uint64_t>(v.toInteger()));

    const QJsonArray pArr = json["products"].toArray();
    for (const auto &v : pArr) rxn.addProduct(static_cast<uint64_t>(v.toInteger()));

    return rxn;
}

} // namespace MolForge
