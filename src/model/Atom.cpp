#include "Atom.h"
#include "ChemicalAbbreviation.h"
#include "chemistry/PeriodicTable.h"
#include <QJsonValue>

namespace MolForge {

namespace {
int atomicNumberFromSymbol(const QString &sym) {
    static const QHash<QString, int> table = {
        {"H", 1},   {"He", 2},  {"Li", 3},  {"Be", 4},  {"B", 5},   {"C", 6},   {"N", 7},   {"O", 8},
        {"F", 9},   {"Ne", 10}, {"Na", 11}, {"Mg", 12}, {"Al", 13}, {"Si", 14}, {"P", 15},  {"S", 16},
        {"Cl", 17}, {"Ar", 18}, {"K", 19},  {"Ca", 20}, {"Sc", 21}, {"Ti", 22}, {"V", 23},  {"Cr", 24},
        {"Mn", 25}, {"Fe", 26}, {"Co", 27}, {"Ni", 28}, {"Cu", 29}, {"Zn", 30}, {"Ga", 31}, {"Ge", 32},
        {"As", 33}, {"Se", 34}, {"Br", 35}, {"Kr", 36}, {"Rb", 37}, {"Sr", 38}, {"Y", 39},  {"Zr", 40},
        {"Nb", 41}, {"Mo", 42}, {"Tc", 43}, {"Ru", 44}, {"Rh", 45}, {"Pd", 46}, {"Ag", 47}, {"Cd", 48},
        {"In", 49}, {"Sn", 50}, {"Sb", 51}, {"Te", 52}, {"I", 53},  {"Xe", 54}, {"Cs", 55}, {"Ba", 56},
        {"La", 57}, {"Pt", 78}, {"Au", 79}, {"Hg", 80}, {"Pb", 82}, {"Bi", 83}, {"U", 92}
    };
    return table.value(sym, 6);
}
} // namespace

Atom::Atom(uint64_t id, const QString &element, const QPointF &pos)
    : m_id(id), m_pos(pos) {
    setElement(element);
}

void Atom::setElement(const QString &element) {
    m_element = element;
    if (PeriodicTable::instance().isValidElement(element)) {
        const auto *info = PeriodicTable::instance().get(element);
        m_atomicNumber = info ? info->atomicNumber : atomicNumberFromSymbol(element);
        m_labelType = AtomLabelType::Element;
    } else {
        m_labelType = ChemicalAbbreviationManager::instance().classifyLabel(element);
        m_atomicNumber = 0;
        if (m_labelType != AtomLabelType::Element && m_customLabel.isEmpty()) {
            m_customLabel = element;
        }
    }
}

QJsonObject Atom::toJson() const {
    QJsonObject obj;
    obj["id"] = static_cast<qint64>(m_id);
    obj["element"] = m_element;
    obj["atomicNumber"] = m_atomicNumber;
    obj["x"] = m_pos.x();
    obj["y"] = m_pos.y();
    if (m_z != 0.0) obj["z"] = m_z;
    if (m_isotope != 0) obj["isotope"] = m_isotope;
    if (m_formalCharge != 0) obj["formalCharge"] = m_formalCharge;
    if (m_radical != RadicalType::None) obj["radical"] = static_cast<int>(m_radical);
    if (m_lonePairs != 0) obj["lonePairs"] = m_lonePairs;
    if (m_atomMap != 0) obj["atomMap"] = m_atomMap;
    if (m_alignment != AtomLabelAlignment::Auto) obj["alignment"] = static_cast<int>(m_alignment);
    if (m_labelType != AtomLabelType::Element) obj["labelType"] = static_cast<int>(m_labelType);
    if (m_color != Qt::black) obj["color"] = m_color.name(QColor::HexArgb);
    if (m_highlightColor.isValid() && m_highlightColor != Qt::transparent) obj["highlight"] = m_highlightColor.name(QColor::HexArgb);
    if (!m_customLabel.isEmpty()) obj["customLabel"] = m_customLabel;
    if (!m_stereoLabel.isEmpty()) obj["stereoLabel"] = m_stereoLabel;
    if (!m_stereoConfiguration.isEmpty()) obj["stereoConfiguration"] = m_stereoConfiguration;
    return obj;
}

Atom Atom::fromJson(const QJsonObject &json) {
    Atom atom;
    atom.setId(static_cast<uint64_t>(json["id"].toInteger(0)));
    atom.setPosition(QPointF(json["x"].toDouble(0.0), json["y"].toDouble(0.0)));
    atom.setZ(json["z"].toDouble(0.0));
    atom.setIsotope(json["isotope"].toInt(0));
    atom.setFormalCharge(json["formalCharge"].toInt(0));
    atom.setRadical(static_cast<RadicalType>(json["radical"].toInt(0)));
    atom.setLonePairs(json["lonePairs"].toInt(0));
    atom.setAtomMap(json["atomMap"].toInt(0));
    atom.setCustomLabel(json["customLabel"].toString());
    atom.setStereoLabel(json["stereoLabel"].toString());
    atom.setStereoConfiguration(json["stereoConfiguration"].toString());
    atom.setLabelAlignment(static_cast<AtomLabelAlignment>(json["alignment"].toInt(0)));
    atom.setElement(json["element"].toString("C"));
    if (json.contains("labelType")) {
        atom.setLabelType(static_cast<AtomLabelType>(json["labelType"].toInt(0)));
    } else if (!atom.customLabel().isEmpty()) {
        atom.setLabelType(ChemicalAbbreviationManager::instance().classifyLabel(atom.customLabel()));
    }
    if (atom.labelType() != AtomLabelType::Element) {
        atom.setAtomicNumber(0);
    }
    if (json.contains("color")) atom.setColor(QColor(json["color"].toString()));
    if (json.contains("highlight")) atom.setHighlightColor(QColor(json["highlight"].toString()));
    return atom;
}

} // namespace MolForge
