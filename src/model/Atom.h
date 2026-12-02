#pragma once

#include <QString>
#include <QPointF>
#include <QColor>
#include <QJsonObject>
#include <cstdint>

namespace MolForge {

enum class RadicalType {
    None = 0,
    Monoradical = 1,       // Single radical electron (•)
    DiradicalTriplet = 2,  // Two unpaired electrons (: or ••)
    DiradicalSinglet = 3
};

enum class AtomLabelAlignment {
    Auto = 0,
    Left,
    Right,
    Center
};

enum class AtomLabelType {
    Element = 0,        // Standard periodic table element (C, N, O, S, Cl, etc.)
    Abbreviation = 1,   // Chemical abbreviation (OMe, Ph, Boc, COOH, NO2, etc.)
    RGroup = 2,         // Generic R-group / substituent (R, R1, R2, Ar, etc.)
    Custom = 3          // User-defined text label
};

class Atom {
public:
    explicit Atom(uint64_t id = 0, const QString &element = "C", const QPointF &pos = QPointF(0, 0));

    uint64_t id() const { return m_id; }
    void setId(uint64_t id) { m_id = id; }

    QString element() const { return m_element; }
    void setElement(const QString &element);

    int atomicNumber() const { return m_atomicNumber; }
    void setAtomicNumber(int num) { m_atomicNumber = num; }

    int isotope() const { return m_isotope; }
    void setIsotope(int isotope) { m_isotope = isotope; }

    int formalCharge() const { return m_formalCharge; }
    void setFormalCharge(int charge) { m_formalCharge = charge; }

    RadicalType radical() const { return m_radical; }
    void setRadical(RadicalType radical) { m_radical = radical; }

    int lonePairs() const { return m_lonePairs; }
    void setLonePairs(int count) { m_lonePairs = count; }

    QPointF position() const { return m_pos; }
    void setPosition(const QPointF &pos) { m_pos = pos; }

    double z() const { return m_z; }
    void setZ(double z) { m_z = z; }

    int atomMap() const { return m_atomMap; }
    void setAtomMap(int map) { m_atomMap = map; }

    AtomLabelAlignment labelAlignment() const { return m_alignment; }
    void setLabelAlignment(AtomLabelAlignment align) { m_alignment = align; }

    AtomLabelType labelType() const { return m_labelType; }
    void setLabelType(AtomLabelType type) { m_labelType = type; }

    QString displayLabel() const {
        if (!m_customLabel.isEmpty()) return m_customLabel;
        return m_element;
    }

    bool isAbbreviation() const { return m_labelType == AtomLabelType::Abbreviation; }
    bool isRGroup() const { return m_labelType == AtomLabelType::RGroup; }
    bool isPeriodicElement() const { return m_labelType == AtomLabelType::Element && m_atomicNumber > 0; }

    QColor color() const { return m_color; }
    void setColor(const QColor &color) { m_color = color; }

    QColor highlightColor() const { return m_highlightColor; }
    void setHighlightColor(const QColor &color) { m_highlightColor = color; }

    QString customLabel() const { return m_customLabel; }
    void setCustomLabel(const QString &lbl) { m_customLabel = lbl; }

    QString stereoLabel() const { return m_stereoLabel; }
    void setStereoLabel(const QString &lbl) { m_stereoLabel = lbl; }

    QString stereoConfiguration() const { return m_stereoConfiguration; }
    void setStereoConfiguration(const QString &configuration) { m_stereoConfiguration = configuration; }

    bool isExplicitHydrogen() const { return m_element == "H" && m_labelType == AtomLabelType::Element; }
    bool isCarbon() const { return m_element == "C" && m_labelType == AtomLabelType::Element && m_customLabel.isEmpty(); }
    bool isHeteroatom() const { return m_labelType == AtomLabelType::Element && m_element != "C" && m_element != "H"; }

    // Serialization
    QJsonObject toJson() const;
    static Atom fromJson(const QJsonObject &json);

private:
    uint64_t m_id{0};
    QString m_element{"C"};
    int m_atomicNumber{6};
    int m_isotope{0};        // 0 = standard mass
    int m_formalCharge{0};   // e.g. -1, 0, +1
    RadicalType m_radical{RadicalType::None};
    int m_lonePairs{0};
    QPointF m_pos{0.0, 0.0};
    double m_z{0.0};
    int m_atomMap{0};
    AtomLabelAlignment m_alignment{AtomLabelAlignment::Auto};
    AtomLabelType m_labelType{AtomLabelType::Element};
    QColor m_color{Qt::black};
    QColor m_highlightColor{Qt::transparent};
    QString m_customLabel;
    QString m_stereoLabel;
    QString m_stereoConfiguration;
};

} // namespace MolForge
