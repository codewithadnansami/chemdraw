#include "ChemicalAbbreviation.h"
#include "chemistry/PeriodicTable.h"
#include "Molecule.h"
#include "Bond.h"
#include "chemistry/ChemistryEngine.h"
#include <QSettings>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineF>
#include <QRegularExpression>
#include <cmath>

namespace MolForge {

const ChemicalAbbreviationManager& ChemicalAbbreviationManager::instance() {
    static ChemicalAbbreviationManager s_instance;
    return s_instance;
}

ChemicalAbbreviationManager::ChemicalAbbreviationManager() {
    init();
    loadCustomAbbreviations();
}

void ChemicalAbbreviationManager::init() {
    // 1. Standard Chemical Abbreviations
    auto addAbbr = [this](const QString &name, const QString &full, const QString &elem, const QString &rev, bool expand) {
        AbbreviationInfo info{name, full, elem, rev, expand};
        m_abbreviations.insert(name.toLower(), info);
    };

    addAbbr("OMe", "Methoxy", "O", "MeO", true);
    addAbbr("OEt", "Ethoxy", "O", "EtO", true);
    addAbbr("OiPr", "Isopropoxy", "O", "iPrO", true);
    addAbbr("OtBu", "tert-Butoxy", "O", "tBuO", true);
    addAbbr("OBn", "Benzyloxy", "O", "BnO", true);

    addAbbr("COOH", "Carboxylic acid", "C", "HOOC", true);
    addAbbr("CO2H", "Carboxylic acid", "C", "HO2C", true);
    addAbbr("CO2Et", "Ethyl ester", "C", "EtO2C", true);
    addAbbr("COOEt", "Ethyl ester", "C", "EtOOC", true);
    addAbbr("COOMe", "Methyl ester", "C", "MeOOC", true);
    addAbbr("CO2Me", "Methyl ester", "C", "MeO2C", true);
    addAbbr("CHO", "Aldehyde", "C", "OHC", true);

    addAbbr("NO2", "Nitro", "N", "O2N", true);
    addAbbr("NH2", "Amino", "N", "H2N", true);
    addAbbr("OH", "Hydroxy", "O", "HO", true);
    addAbbr("CF3", "Trifluoromethyl", "C", "F3C", true);
    addAbbr("CCl3", "Trichloromethyl", "C", "Cl3C", true);
    addAbbr("SO3H", "Sulfonic acid", "S", "HO3S", true);

    addAbbr("Ph", "Phenyl", "C", "Ph", true);
    addAbbr("Bn", "Benzyl", "C", "Bn", true);
    addAbbr("Bz", "Benzoyl", "C", "Bz", true);
    addAbbr("Boc", "tert-Butoxycarbonyl", "C", "Boc", true);
    addAbbr("NHBoc", "Boc-amino", "N", "BocHN", true);
    addAbbr("Ac", "Acetyl", "C", "Ac", true);
    addAbbr("Me", "Methyl", "C", "Me", true);
    addAbbr("Et", "Ethyl", "C", "Et", true);
    addAbbr("CN", "Cyano", "C", "NC", true);
    addAbbr("NMe2", "Dimethylamino", "N", "Me2N", true);
    addAbbr("NEt2", "Diethylamino", "N", "Et2N", true);

    // Non-expandable safely (retained clearly as abbreviations)
    addAbbr("TMS", "Trimethylsilyl", "Si", "TMS", false);
    addAbbr("TBDMS", "tert-Butyldimethylsilyl", "Si", "TBDMS", false);
    addAbbr("TBS", "tert-Butyldimethylsilyl", "Si", "TBS", false);
    addAbbr("TIPS", "Triisopropylsilyl", "Si", "TIPS", false);
    addAbbr("OTf", "Triflate", "O", "TfO", false);
    addAbbr("OTs", "Tosylate", "O", "TsO", false);
    addAbbr("OMs", "Mesylate", "O", "MsO", false);
    addAbbr("TFA", "Trifluoroacetyl", "C", "TFA", false);

    // 2. Generic R-groups and placeholders
    m_rGroups = {
        "r", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "r8", "r9",
        "r'", "r''", "r*", "ar", "het", "hal", "x", "y", "z"
    };
}

bool ChemicalAbbreviationManager::isKnownAbbreviation(const QString &text) const {
    const QString key = text.trimmed().toLower();
    return m_abbreviations.contains(key) || m_customAbbreviations.contains(key);
}

bool ChemicalAbbreviationManager::isRGroup(const QString &text) const {
    return m_rGroups.contains(text.trimmed().toLower());
}

AtomLabelType ChemicalAbbreviationManager::classifyLabel(const QString &text) const {
    QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) return AtomLabelType::Element;

    // Check periodic table element first
    if (PeriodicTable::instance().isValidElement(trimmed)) {
        return AtomLabelType::Element;
    }

    // Check known abbreviation
    if (isKnownAbbreviation(trimmed)) {
        return AtomLabelType::Abbreviation;
    }

    // Check R-group
    if (isRGroup(trimmed)) {
        return AtomLabelType::RGroup;
    }

    // Otherwise user custom label
    return AtomLabelType::Custom;
}

QString ChemicalAbbreviationManager::reversedLabel(const QString &text) const {
    QString key = text.trimmed().toLower();
    if (m_abbreviations.contains(key)) {
        return m_abbreviations.value(key).reversedName;
    }
    return text;
}

QString ChemicalAbbreviationManager::formattedTypography(const QString &text) const {
    QString res;
    res.reserve(text.length());
    for (int i = 0; i < text.length(); ++i) {
        QChar ch = text[i];
        if (ch.isDigit()) {
            bool afterLetter = false;
            for (int j = i - 1; j >= 0; --j) {
                if (text[j].isLetter()) { afterLetter = true; break; }
                if (!text[j].isDigit()) break;
            }
            if (afterLetter) {
                // Unicode subscript digits: U+2080 to U+2089
                res.append(QChar(0x2080 + ch.digitValue()));
                continue;
            }
        }
        res.append(ch);
    }
    return res;
}

bool ChemicalAbbreviationManager::canExpand(const QString &text) const {
    QString key = text.trimmed().toLower();
    if (m_customAbbreviations.contains(key)) return true;
    if (m_abbreviations.contains(key)) {
        return m_abbreviations.value(key).canExpand;
    }
    return false;
}

void ChemicalAbbreviationManager::loadCustomAbbreviations() const {
    QSettings settings;
    settings.beginGroup("ChemicalAbbreviations");
    const QStringList keys = settings.childKeys();
    for (const QString &key : keys) {
        const QJsonDocument data = QJsonDocument::fromJson(settings.value(key).toByteArray());
        if (!data.isObject()) continue;
        const QJsonObject object = data.object();
        const QString name = object.value("name").toString().trimmed();
        const QString smiles = object.value("smiles").toString().trimmed();
        const int attachmentIndex = object.value("attachmentAtomIndex").toInt(-1);
        if (name.isEmpty() || smiles.isEmpty() || attachmentIndex < 0) continue;
        if (m_abbreviations.contains(key) || m_rGroups.contains(key)) continue;
        m_customAbbreviations.insert(key, {name, smiles, attachmentIndex});
        m_abbreviations.insert(key, {name, name, QString(), name, true});
    }
    settings.endGroup();
}

bool ChemicalAbbreviationManager::registerCustomAbbreviation(const QString &name,
                                                             const QString &smiles,
                                                             int attachmentAtomPosition,
                                                             QString *error) const {
    const QString trimmedName = name.trimmed();
    const QString trimmedSmiles = smiles.trimmed();
    const QString key = trimmedName.toLower();
    if (trimmedName.isEmpty() || trimmedSmiles.isEmpty()) {
        if (error) *error = "Nickname and SMILES must not be empty.";
        return false;
    }
    static const QRegularExpression validNickname("^[A-Za-z][A-Za-z0-9'*-]*$");
    if (!validNickname.match(trimmedName).hasMatch()) {
        if (error) *error = "Use a nickname beginning with a letter and containing only letters, numbers, apostrophes, * or -.";
        return false;
    }
    if (PeriodicTable::instance().isValidElement(trimmedName) ||
        (m_abbreviations.contains(key) && !m_customAbbreviations.contains(key)) ||
        m_rGroups.contains(key)) {
        if (error) *error = "That label is already reserved by an element or built-in abbreviation.";
        return false;
    }

    Molecule parsed = ChemistryEngine::instance().fromSMILES(trimmedSmiles);
    if (parsed.isEmpty() || parsed.atoms().isEmpty()) {
        if (error) *error = "The SMILES string could not be parsed.";
        return false;
    }
    if (attachmentAtomPosition < 1 || attachmentAtomPosition > parsed.atomCount()) {
        if (error) *error = QString("Attachment atom must be from 1 to %1.")
                                .arg(parsed.atomCount());
        return false;
    }
    const int attachmentAtomIndex = attachmentAtomPosition - 1;

    QSettings settings;
    settings.beginGroup("ChemicalAbbreviations");
    QJsonObject object;
    object["name"] = trimmedName;
    object["smiles"] = trimmedSmiles;
    object["attachmentAtomIndex"] = attachmentAtomIndex;
    settings.setValue(key, QJsonDocument(object).toJson(QJsonDocument::Compact));
    settings.endGroup();
    settings.sync();
    if (settings.status() != QSettings::NoError) {
        if (error) *error = "Could not save the custom nickname to application settings.";
        return false;
    }

    m_customAbbreviations.insert(key, {trimmedName, trimmedSmiles, attachmentAtomIndex});
    m_abbreviations.insert(key, {trimmedName, trimmedName, QString(), trimmedName, true});
    return true;
}

bool ChemicalAbbreviationManager::removeCustomAbbreviation(const QString &name) const {
    const QString key = name.trimmed().toLower();
    if (!m_customAbbreviations.contains(key)) return false;
    QSettings settings;
    settings.beginGroup("ChemicalAbbreviations");
    settings.remove(key);
    settings.endGroup();
    settings.sync();
    if (settings.status() != QSettings::NoError) return false;
    m_customAbbreviations.remove(key);
    m_abbreviations.remove(key);
    return true;
}

QStringList ChemicalAbbreviationManager::customAbbreviations() const {
    QStringList names;
    for (const CustomAbbreviation &abbreviation : m_customAbbreviations)
        names.append(abbreviation.name);
    names.sort(Qt::CaseInsensitive);
    return names;
}

bool ChemicalAbbreviationManager::customAbbreviation(const QString &name,
                                                      CustomAbbreviation *result) const {
    if (!result) return false;
    const QString key = name.trimmed().toLower();
    const auto it = m_customAbbreviations.constFind(key);
    if (it == m_customAbbreviations.cend()) return false;
    *result = it.value();
    return true;
}

bool ChemicalAbbreviationManager::expandAbbreviation(Molecule &mol, uint64_t atomId, double bondLength) const {
    Atom *at = mol.atom(atomId);
    if (!at) return false;

    QString label = at->displayLabel();
    QString key = label.trimmed().toLower();
    if (m_customAbbreviations.contains(key)) {
        const CustomAbbreviation abbreviation = m_customAbbreviations.value(key);
        Molecule fragment = ChemistryEngine::instance().fromSMILES(abbreviation.smiles);
        if (fragment.isEmpty() || abbreviation.attachmentAtomIndex < 0 ||
            abbreviation.attachmentAtomIndex >= fragment.atomCount()) return false;
        if (!ChemistryEngine::instance().clean2D(fragment, bondLength)) return false;

        QList<uint64_t> fragmentAtomIds = fragment.atoms().keys();
        const uint64_t attachmentId = fragmentAtomIds.at(abbreviation.attachmentAtomIndex);
        const Atom *attachment = fragment.atom(attachmentId);
        if (!attachment) return false;

        QPointF outward(1.0, 0.0);
        QPointF neighborCenter;
        int externalNeighborCount = 0;
        for (uint64_t bondId : mol.connectedBonds(atomId)) {
            const Bond *bond = mol.bond(bondId);
            if (!bond) continue;
            const Atom *neighbor = mol.atom(bond->otherAtom(atomId));
            if (!neighbor) continue;
            neighborCenter += neighbor->position();
            ++externalNeighborCount;
        }
        if (externalNeighborCount > 0) {
            outward = at->position() - neighborCenter / externalNeighborCount;
            if (QLineF(QPointF(), outward).length() < 1e-6) outward = QPointF(1.0, 0.0);
        }

        QPointF templateDirection(1.0, 0.0);
        const QList<uint64_t> neighbors = fragment.neighborAtoms(attachmentId);
        if (!neighbors.isEmpty()) {
            const Atom *neighbor = fragment.atom(neighbors.first());
            if (neighbor) templateDirection = neighbor->position() - attachment->position();
        }
        const double rotation = std::atan2(outward.y(), outward.x()) -
                                std::atan2(templateDirection.y(), templateDirection.x());
        const double cosAngle = std::cos(rotation);
        const double sinAngle = std::sin(rotation);
        const QPointF anchorPosition = at->position();

        QMap<uint64_t, uint64_t> idMap;
        Atom replacement = *attachment;
        replacement.setId(atomId);
        replacement.setPosition(anchorPosition);
        *at = replacement;
        idMap.insert(attachmentId, atomId);

        for (uint64_t fragmentId : fragmentAtomIds) {
            if (fragmentId == attachmentId) continue;
            Atom copy = *fragment.atom(fragmentId);
            copy.setId(0);
            const QPointF relative = copy.position() - attachment->position();
            copy.setPosition(anchorPosition + QPointF(relative.x() * cosAngle - relative.y() * sinAngle,
                                                       relative.x() * sinAngle + relative.y() * cosAngle));
            idMap.insert(fragmentId, mol.addAtom(copy));
        }
        for (const Bond &bond : fragment.bonds()) {
            Bond copy = bond;
            copy.setId(0);
            copy.setAtom1Id(idMap.value(bond.atom1Id()));
            copy.setAtom2Id(idMap.value(bond.atom2Id()));
            mol.addBond(copy);
        }
        return true;
    }
    if (!m_abbreviations.contains(key)) return false;

    const AbbreviationInfo &info = m_abbreviations.value(key);
    if (!info.canExpand) return false;

    // Determine incoming bond direction from parent atom
    double angle = 0.0;
    auto connBonds = mol.connectedBonds(atomId);
    if (!connBonds.isEmpty()) {
        const Bond *b = mol.bond(connBonds.first());
        if (b) {
            uint64_t parentId = (b->atom1Id() == atomId) ? b->atom2Id() : b->atom1Id();
            const Atom *pAt = mol.atom(parentId);
            if (pAt) {
                QPointF diff = at->position() - pAt->position();
                angle = std::atan2(diff.y(), diff.x());
            }
        }
    }

    QPointF pos = at->position();
    double L = bondLength;

    if (key == "ome") {
        // -O-CH3
        at->setElement("O");
        at->setAtomicNumber(8);
        at->setCustomLabel("");
        at->setLabelType(AtomLabelType::Element);

        double angC = angle + M_PI / 6.0;
        QPointF posC = pos + QPointF(std::cos(angC) * L, std::sin(angC) * L);
        uint64_t cId = mol.addAtom(Atom(0, "C", posC));
        mol.addBond(Bond(0, atomId, cId, BondOrder::Single));
        return true;
    } else if (key == "oet") {
        // -O-CH2-CH3
        at->setElement("O");
        at->setAtomicNumber(8);
        at->setCustomLabel("");
        at->setLabelType(AtomLabelType::Element);

        double angC1 = angle + M_PI / 6.0;
        QPointF posC1 = pos + QPointF(std::cos(angC1) * L, std::sin(angC1) * L);
        uint64_t c1Id = mol.addAtom(Atom(0, "C", posC1));
        mol.addBond(Bond(0, atomId, c1Id, BondOrder::Single));

        double angC2 = angle;
        QPointF posC2 = posC1 + QPointF(std::cos(angC2) * L, std::sin(angC2) * L);
        uint64_t c2Id = mol.addAtom(Atom(0, "C", posC2));
        mol.addBond(Bond(0, c1Id, c2Id, BondOrder::Single));
        return true;
    } else if (key == "cooh" || key == "co2h") {
        // -C(=O)OH
        at->setElement("C");
        at->setAtomicNumber(6);
        at->setCustomLabel("");
        at->setLabelType(AtomLabelType::Element);

        double angO1 = angle - M_PI / 3.0;
        double angO2 = angle + M_PI / 3.0;
        QPointF posO1 = pos + QPointF(std::cos(angO1) * L, std::sin(angO1) * L);
        QPointF posO2 = pos + QPointF(std::cos(angO2) * L, std::sin(angO2) * L);

        uint64_t o1Id = mol.addAtom(Atom(0, "O", posO1));
        uint64_t o2Id = mol.addAtom(Atom(0, "O", posO2));

        mol.addBond(Bond(0, atomId, o1Id, BondOrder::Double));
        mol.addBond(Bond(0, atomId, o2Id, BondOrder::Single));
        return true;
    } else if (key == "co2et" || key == "cooet") {
        // -C(=O)OCH2CH3
        at->setElement("C");
        at->setAtomicNumber(6);
        at->setCustomLabel("");
        at->setLabelType(AtomLabelType::Element);

        double angO1 = angle - M_PI / 3.0;
        double angO2 = angle + M_PI / 3.0;
        QPointF posO1 = pos + QPointF(std::cos(angO1) * L, std::sin(angO1) * L);
        QPointF posO2 = pos + QPointF(std::cos(angO2) * L, std::sin(angO2) * L);

        uint64_t o1Id = mol.addAtom(Atom(0, "O", posO1));
        uint64_t o2Id = mol.addAtom(Atom(0, "O", posO2));

        mol.addBond(Bond(0, atomId, o1Id, BondOrder::Double));
        mol.addBond(Bond(0, atomId, o2Id, BondOrder::Single));

        QPointF posC1 = posO2 + QPointF(std::cos(angle) * L, std::sin(angle) * L);
        uint64_t c1Id = mol.addAtom(Atom(0, "C", posC1));
        mol.addBond(Bond(0, o2Id, c1Id, BondOrder::Single));

        QPointF posC2 = posC1 + QPointF(std::cos(angle + M_PI / 3.0) * L, std::sin(angle + M_PI / 3.0) * L);
        uint64_t c2Id = mol.addAtom(Atom(0, "C", posC2));
        mol.addBond(Bond(0, c1Id, c2Id, BondOrder::Single));
        return true;
    } else if (key == "cho") {
        // -CH=O
        at->setElement("C");
        at->setAtomicNumber(6);
        at->setCustomLabel("");
        at->setLabelType(AtomLabelType::Element);

        double angO = angle - M_PI / 3.0;
        QPointF posO = pos + QPointF(std::cos(angO) * L, std::sin(angO) * L);
        uint64_t oId = mol.addAtom(Atom(0, "O", posO));
        mol.addBond(Bond(0, atomId, oId, BondOrder::Double));
        return true;
    } else if (key == "no2") {
        // -N(=O)=O
        at->setElement("N");
        at->setAtomicNumber(7);
        at->setCustomLabel("");
        at->setLabelType(AtomLabelType::Element);

        double angO1 = angle - M_PI / 3.0;
        double angO2 = angle + M_PI / 3.0;
        QPointF posO1 = pos + QPointF(std::cos(angO1) * L, std::sin(angO1) * L);
        QPointF posO2 = pos + QPointF(std::cos(angO2) * L, std::sin(angO2) * L);

        uint64_t o1Id = mol.addAtom(Atom(0, "O", posO1));
        uint64_t o2Id = mol.addAtom(Atom(0, "O", posO2));

        mol.addBond(Bond(0, atomId, o1Id, BondOrder::Double));
        mol.addBond(Bond(0, atomId, o2Id, BondOrder::Double));
        return true;
    } else if (key == "nh2") {
        // -NH2 (implicit hydrogens on N)
        at->setElement("N");
        at->setAtomicNumber(7);
        at->setCustomLabel("");
        at->setLabelType(AtomLabelType::Element);
        return true;
    } else if (key == "oh") {
        // -OH (implicit hydrogen on O)
        at->setElement("O");
        at->setAtomicNumber(8);
        at->setCustomLabel("");
        at->setLabelType(AtomLabelType::Element);
        return true;
    } else if (key == "cf3") {
        // -C(F)3
        at->setElement("C");
        at->setAtomicNumber(6);
        at->setCustomLabel("");
        at->setLabelType(AtomLabelType::Element);

        double angF1 = angle - M_PI / 3.0;
        double angF2 = angle;
        double angF3 = angle + M_PI / 3.0;

        uint64_t f1Id = mol.addAtom(Atom(0, "F", pos + QPointF(std::cos(angF1) * L, std::sin(angF1) * L)));
        uint64_t f2Id = mol.addAtom(Atom(0, "F", pos + QPointF(std::cos(angF2) * L, std::sin(angF2) * L)));
        uint64_t f3Id = mol.addAtom(Atom(0, "F", pos + QPointF(std::cos(angF3) * L, std::sin(angF3) * L)));

        mol.addBond(Bond(0, atomId, f1Id, BondOrder::Single));
        mol.addBond(Bond(0, atomId, f2Id, BondOrder::Single));
        mol.addBond(Bond(0, atomId, f3Id, BondOrder::Single));
        return true;
    } else if (key == "so3h") {
        // -S(=O)2(OH)
        at->setElement("S");
        at->setAtomicNumber(16);
        at->setCustomLabel("");
        at->setLabelType(AtomLabelType::Element);

        double angO1 = angle - M_PI / 3.0;
        double angO2 = angle + M_PI / 3.0;
        double angO3 = angle;

        uint64_t o1Id = mol.addAtom(Atom(0, "O", pos + QPointF(std::cos(angO1) * L, std::sin(angO1) * L)));
        uint64_t o2Id = mol.addAtom(Atom(0, "O", pos + QPointF(std::cos(angO2) * L, std::sin(angO2) * L)));
        uint64_t o3Id = mol.addAtom(Atom(0, "O", pos + QPointF(std::cos(angO3) * L, std::sin(angO3) * L)));

        mol.addBond(Bond(0, atomId, o1Id, BondOrder::Double));
        mol.addBond(Bond(0, atomId, o2Id, BondOrder::Double));
        mol.addBond(Bond(0, atomId, o3Id, BondOrder::Single));
        return true;
    } else if (key == "ph") {
        // Phenyl ring: 6-membered aromatic ring with attachment at atomId
        at->setElement("C");
        at->setAtomicNumber(6);
        at->setCustomLabel("");
        at->setLabelType(AtomLabelType::Element);

        // Center of phenyl ring
        QPointF center = pos + QPointF(std::cos(angle) * L, std::sin(angle) * L);

        // Atoms C2..C6
        QList<uint64_t> ringAtoms;
        ringAtoms.append(atomId); // C1

        for (int k = 1; k < 6; ++k) {
            double a = angle + M_PI + k * (M_PI / 3.0);
            QPointF p = center + QPointF(std::cos(a) * L, std::sin(a) * L);
            uint64_t newC = mol.addAtom(Atom(0, "C", p));
            ringAtoms.append(newC);
        }

        // Add alternating double and single bonds
        for (int i = 0; i < 6; ++i) {
            uint64_t a1 = ringAtoms[i];
            uint64_t a2 = ringAtoms[(i + 1) % 6];
            BondOrder bo = (i % 2 == 0) ? BondOrder::Double : BondOrder::Single;
            mol.addBond(Bond(0, a1, a2, bo));
        }
        return true;
    } else if (key == "me") {
        at->setElement("C");
        at->setAtomicNumber(6);
        at->setCustomLabel("");
        at->setLabelType(AtomLabelType::Element);
        return true;
    } else if (key == "et") {
        at->setElement("C");
        at->setAtomicNumber(6);
        at->setCustomLabel("");
        at->setLabelType(AtomLabelType::Element);

        QPointF posC = pos + QPointF(std::cos(angle) * L, std::sin(angle) * L);
        uint64_t cId = mol.addAtom(Atom(0, "C", posC));
        mol.addBond(Bond(0, atomId, cId, BondOrder::Single));
        return true;
    } else if (key == "ac") {
        at->setElement("C");
        at->setAtomicNumber(6);
        at->setCustomLabel("");
        at->setLabelType(AtomLabelType::Element);

        double angO = angle - M_PI / 3.0;
        double angMe = angle + M_PI / 3.0;
        uint64_t oId = mol.addAtom(Atom(0, "O", pos + QPointF(std::cos(angO) * L, std::sin(angO) * L)));
        uint64_t meId = mol.addAtom(Atom(0, "C", pos + QPointF(std::cos(angMe) * L, std::sin(angMe) * L)));

        mol.addBond(Bond(0, atomId, oId, BondOrder::Double));
        mol.addBond(Bond(0, atomId, meId, BondOrder::Single));
        return true;
    }

    return false;
}

} // namespace MolForge
