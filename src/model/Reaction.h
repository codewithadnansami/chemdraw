#pragma once

#include <QString>
#include <QPointF>
#include <QJsonObject>
#include <QList>
#include <cstdint>

namespace MolForge {

enum class ReactionArrowType {
    Forward = 0,         // Normal reaction arrow (-->)
    Equilibrium = 1,     // Two opposing half-barb arrows
    Resonance = 2,       // Double-headed arrow (<-->)
    Retrosynthetic = 3,  // Wide hollow arrow (==>)
    Reversible = 4,      // Two opposing arrows
    NoReaction = 5,      // Arrow with slash through it
    CurvedArc = 6        // Curved reaction arc
};

enum class ComponentRole {
    Reactant = 0,
    Product = 1,
    Agent = 2            // Catalyst, solvent, condition above/below arrow
};

class ReactionArrow {
public:
    explicit ReactionArrow(uint64_t id = 0,
                           ReactionArrowType type = ReactionArrowType::Forward,
                           const QPointF &start = QPointF(0, 0),
                           const QPointF &end = QPointF(100, 0));

    uint64_t id() const { return m_id; }
    void setId(uint64_t id) { m_id = id; }

    ReactionArrowType type() const { return m_type; }
    void setType(ReactionArrowType type) { m_type = type; }

    QPointF start() const { return m_start; }
    void setStart(const QPointF &p) { m_start = p; }

    QPointF end() const { return m_end; }
    void setEnd(const QPointF &p) { m_end = p; }

    QString conditionsAbove() const { return m_conditionsAbove; }
    void setConditionsAbove(const QString &text) { m_conditionsAbove = text; }

    QString conditionsBelow() const { return m_conditionsBelow; }
    void setConditionsBelow(const QString &text) { m_conditionsBelow = text; }

    // Serialization
    QJsonObject toJson() const;
    static ReactionArrow fromJson(const QJsonObject &json);

private:
    uint64_t m_id{0};
    ReactionArrowType m_type{ReactionArrowType::Forward};
    QPointF m_start{0, 0};
    QPointF m_end{100, 0};
    QString m_conditionsAbove;
    QString m_conditionsBelow;
};

class Reaction {
public:
    explicit Reaction(uint64_t id = 0, const QString &name = "");

    uint64_t id() const { return m_id; }
    void setId(uint64_t id) { m_id = id; }

    QString name() const { return m_name; }
    void setName(const QString &name) { m_name = name; }

    ReactionArrow arrow() const { return m_arrow; }
    void setArrow(const ReactionArrow &arrow) { m_arrow = arrow; }

    QList<uint64_t> reactantMoleculeIds() const { return m_reactantIds; }
    void addReactant(uint64_t molId) { if (!m_reactantIds.contains(molId)) m_reactantIds.append(molId); }
    void removeReactant(uint64_t molId) { m_reactantIds.removeAll(molId); }

    QList<uint64_t> productMoleculeIds() const { return m_productIds; }
    void addProduct(uint64_t molId) { if (!m_productIds.contains(molId)) m_productIds.append(molId); }
    void removeProduct(uint64_t molId) { m_productIds.removeAll(molId); }

    QJsonObject toJson() const;
    static Reaction fromJson(const QJsonObject &json);

private:
    uint64_t m_id{0};
    QString m_name;
    ReactionArrow m_arrow;
    QList<uint64_t> m_reactantIds;
    QList<uint64_t> m_productIds;
};

} // namespace MolForge
