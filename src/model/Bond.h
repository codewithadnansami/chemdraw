#pragma once

#include <QJsonObject>
#include <QColor>
#include <cstdint>

namespace MolForge {

enum class BondOrder {
    Single = 1,
    Double = 2,
    Triple = 3,
    Quadruple = 4,
    Aromatic = 5,
    Dative = 6,
    OneHalf = 7,
    Any = 8,
    SingleOrDouble = 9,
    SingleOrAromatic = 10,
    DoubleOrAromatic = 11
};

enum class BondStyle {
    Plain = 0,
    Wedge = 1,        // Solid stereochemical wedge (Up)
    HashedWedge = 2,  // Hashed stereochemical wedge (Down)
    Dashed = 3,       // Dashed / partial bond
    Wavy = 4,         // Wavy / either configuration
    DoubleCentered = 5, // Symmetric double bond
    DoubleRing = 6,     // Double bond aligned into ring
    DativeArrow = 7,    // Arrowhead pointing to atom2
    Bold = 8,          // Bold bond
    HollowWedge = 9,   // Hollow wedged bond
    Hashed = 10,       // Hashed bond (non-wedged uniform hash)
    DoubleEither = 11   // Double bond either (crossed/wavy)
};

enum class BondStereo {
    None = 0,
    Up = 1,
    Down = 2,
    Either = 3,
    Cis = 4,
    Trans = 5,
    E = 6,
    Z = 7
};

class Bond {
public:
    explicit Bond(uint64_t id = 0, uint64_t atom1 = 0, uint64_t atom2 = 0,
                  BondOrder order = BondOrder::Single, BondStyle style = BondStyle::Plain);

    uint64_t id() const { return m_id; }
    void setId(uint64_t id) { m_id = id; }

    uint64_t atom1Id() const { return m_atom1Id; }
    void setAtom1Id(uint64_t id) { m_atom1Id = id; }

    uint64_t atom2Id() const { return m_atom2Id; }
    void setAtom2Id(uint64_t id) { m_atom2Id = id; }

    BondOrder order() const { return m_order; }
    void setOrder(BondOrder order) { m_order = order; }

    BondStyle style() const { return m_style; }
    void setStyle(BondStyle style) { m_style = style; }

    BondStereo stereo() const { return m_stereo; }
    void setStereo(BondStereo stereo) { m_stereo = stereo; }

    QColor color() const { return m_color; }
    void setColor(const QColor &color) { m_color = color; }

    QColor highlightColor() const { return m_highlightColor; }
    void setHighlightColor(const QColor &color) { m_highlightColor = color; }

    QString topology() const { return m_topology; }
    void setTopology(const QString &topology) { m_topology = topology; }

    QString reactingCenter() const { return m_reactingCenter; }
    void setReactingCenter(const QString &center) { m_reactingCenter = center; }

    QString stereoLabel() const { return m_stereoLabel; }
    void setStereoLabel(const QString &lbl) { m_stereoLabel = lbl; }

    double customThickness() const { return m_customThickness; }
    void setCustomThickness(double t) { m_customThickness = t; }

    bool connects(uint64_t atomId) const { return m_atom1Id == atomId || m_atom2Id == atomId; }
    uint64_t otherAtom(uint64_t atomId) const {
        if (m_atom1Id == atomId) return m_atom2Id;
        if (m_atom2Id == atomId) return m_atom1Id;
        return 0;
    }

    void swapAtoms() {
        uint64_t tmp = m_atom1Id;
        m_atom1Id = m_atom2Id;
        m_atom2Id = tmp;
    }

    int numericOrder() const {
        switch (m_order) {
            case BondOrder::Single: return 1;
            case BondOrder::Double: return 2;
            case BondOrder::Triple: return 3;
            case BondOrder::Quadruple: return 4;
            case BondOrder::Aromatic: return 1; // Counted as 1.5 in valence, handled specifically
            case BondOrder::Dative: return 1;
            case BondOrder::OneHalf: return 1;
            case BondOrder::Any: return 1;
            case BondOrder::SingleOrDouble: return 1;
            case BondOrder::SingleOrAromatic: return 1;
            case BondOrder::DoubleOrAromatic: return 2;
        }
        return 1;
    }

    // Serialization
    QJsonObject toJson() const;
    static Bond fromJson(const QJsonObject &json);

private:
    uint64_t m_id{0};
    uint64_t m_atom1Id{0};
    uint64_t m_atom2Id{0};
    BondOrder m_order{BondOrder::Single};
    BondStyle m_style{BondStyle::Plain};
    BondStereo m_stereo{BondStereo::None};
    QColor m_color{Qt::black};
    QColor m_highlightColor{Qt::transparent};
    QString m_topology{"Unspecified"};
    QString m_reactingCenter{"Unspecified"};
    QString m_stereoLabel;
    double m_customThickness{0.0};
};

} // namespace MolForge
