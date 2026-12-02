#include "Document.h"
#include <QJsonArray>

namespace MolForge {

QJsonObject DocumentStyle::toJson() const {
    QJsonObject obj;
    obj["preset"] = presetName;
    obj["bondLength"] = standardBondLength;
    obj["bondSpacing"] = bondSpacing;
    obj["lineWidth"] = lineWidth;
    obj["boldBondWidth"] = boldBondWidth;
    obj["hashSpacing"] = hashSpacing;
    obj["fontFamily"] = fontFamily;
    obj["fontSize"] = fontSize;
    obj["colorMode"] = static_cast<int>(colorMode);
    return obj;
}

DocumentStyle DocumentStyle::fromJson(const QJsonObject &json) {
    DocumentStyle style;
    style.presetName = json["preset"].toString("ACS Document 1996");
    style.standardBondLength = json["bondLength"].toDouble(30.0);
    style.bondSpacing = json["bondSpacing"].toDouble(5.4);
    style.lineWidth = json["lineWidth"].toDouble(1.2);
    style.boldBondWidth = json["boldBondWidth"].toDouble(2.6);
    style.hashSpacing = json["hashSpacing"].toDouble(2.5);
    style.fontFamily = json["fontFamily"].toString("Helvetica");
    style.fontSize = json["fontSize"].toInt(10);
    style.colorMode = static_cast<AtomColorMode>(json["colorMode"].toInt(0));
    return style;
}

QJsonObject PageSetup::toJson() const {
    QJsonObject obj;
    obj["format"] = static_cast<int>(format);
    obj["customW"] = customSize.width();
    obj["customH"] = customSize.height();
    obj["margin"] = margin;
    obj["showGrid"] = showGrid;
    obj["gridSize"] = gridSize;
    obj["snapToGrid"] = snapToGrid;
    obj["snapToAngle"] = snapToAngle;
    obj["angleIncrement"] = angleSnapIncrement;
    return obj;
}

PageSetup PageSetup::fromJson(const QJsonObject &json) {
    PageSetup ps;
    ps.format = static_cast<PageFormat>(json["format"].toInt(0));
    ps.customSize = QSizeF(json["customW"].toDouble(595.28), json["customH"].toDouble(841.89));
    ps.margin = json["margin"].toDouble(36.0);
    ps.showGrid = json["showGrid"].toBool(true);
    ps.gridSize = json["gridSize"].toDouble(15.0);
    ps.snapToGrid = json["snapToGrid"].toBool(false);
    ps.snapToAngle = json["snapToAngle"].toBool(true);
    ps.angleSnapIncrement = json["angleIncrement"].toDouble(15.0);
    return ps;
}

Document::Document()
    : m_created(QDateTime::currentDateTime()), m_modified(QDateTime::currentDateTime()) {
}

uint64_t Document::addMolecule(const Molecule &mol) {
    uint64_t id = mol.id();
    if (id == 0 || m_molecules.contains(id)) {
        while (m_molecules.contains(m_nextMolId)) m_nextMolId++;
        id = m_nextMolId++;
    } else if (id >= m_nextMolId) {
        m_nextMolId = id + 1;
    }
    Molecule copy = mol;
    copy.setId(id);

    // Prevent atom and bond ID collisions across molecules in the document
    QSet<uint64_t> existingAtomIds;
    QSet<uint64_t> existingBondIds;
    for (auto it = m_molecules.begin(); it != m_molecules.end(); ++it) {
        if (it.key() == id) continue; // replace during edit
        for (auto atIt = it.value().atoms().begin(); atIt != it.value().atoms().end(); ++atIt) {
            existingAtomIds.insert(atIt.key());
        }
        for (auto bIt = it.value().bonds().begin(); bIt != it.value().bonds().end(); ++bIt) {
            existingBondIds.insert(bIt.key());
        }
    }

    bool collision = false;
    for (const auto &at : copy.atoms()) {
        if (at.id() == 0 || existingAtomIds.contains(at.id())) {
            collision = true;
            break;
        }
    }
    if (!collision) {
        for (const auto &b : copy.bonds()) {
            if (b.id() == 0 || existingBondIds.contains(b.id())) {
                collision = true;
                break;
            }
        }
    }

    if (collision) {
        uint64_t currentMaxAtom = 0;
        for (uint64_t aId : existingAtomIds) if (aId > currentMaxAtom) currentMaxAtom = aId;
        for (const auto &at : copy.atoms()) if (at.id() > currentMaxAtom) currentMaxAtom = at.id();

        uint64_t currentMaxBond = 0;
        for (uint64_t bId : existingBondIds) if (bId > currentMaxBond) currentMaxBond = bId;
        for (const auto &b : copy.bonds()) if (b.id() > currentMaxBond) currentMaxBond = b.id();

        QMap<uint64_t, uint64_t> atomIdMap;
        QMap<uint64_t, Atom> newAtoms;
        for (const auto &at : copy.atoms()) {
            uint64_t oldId = at.id();
            uint64_t newId = oldId;
            if (newId == 0 || existingAtomIds.contains(newId)) {
                newId = ++currentMaxAtom;
            }
            atomIdMap[oldId] = newId;
            Atom newAt = at;
            newAt.setId(newId);
            newAtoms.insert(newId, newAt);
        }

        QMap<uint64_t, Bond> newBonds;
        for (const auto &b : copy.bonds()) {
            uint64_t oldBId = b.id();
            uint64_t newBId = oldBId;
            if (newBId == 0 || existingBondIds.contains(newBId)) {
                newBId = ++currentMaxBond;
            }
            uint64_t newA1 = atomIdMap.value(b.atom1Id(), b.atom1Id());
            uint64_t newA2 = atomIdMap.value(b.atom2Id(), b.atom2Id());
            Bond newB(newBId, newA1, newA2, b.order(), b.style());
            newB.setStereoLabel(b.stereoLabel());
            newBonds.insert(newBId, newB);
        }

        copy.clear();
        for (const auto &at : newAtoms) copy.addAtom(at);
        for (const auto &b : newBonds) copy.addBond(b);
    }

    for (const auto &at : copy.atoms()) {
        if (at.id() >= m_nextAtomId) m_nextAtomId = at.id() + 1;
    }
    for (const auto &b : copy.bonds()) {
        if (b.id() >= m_nextBondId) m_nextBondId = b.id() + 1;
    }

    m_molecules.insert(id, copy);
    m_isModified = true;
    return id;
}

void Document::removeMolecule(uint64_t molId) {
    if (m_molecules.remove(molId) > 0) {
        m_isModified = true;
    }
}

Molecule* Document::molecule(uint64_t molId) {
    auto it = m_molecules.find(molId);
    return (it != m_molecules.end()) ? &it.value() : nullptr;
}

const Molecule* Document::molecule(uint64_t molId) const {
    auto it = m_molecules.find(molId);
    return (it != m_molecules.end()) ? &it.value() : nullptr;
}

uint64_t Document::addReaction(const Reaction &rxn) {
    uint64_t id = rxn.id();
    if (id == 0 || m_reactions.contains(id)) {
        while (m_reactions.contains(m_nextRxnId)) m_nextRxnId++;
        id = m_nextRxnId++;
    } else if (id >= m_nextRxnId) {
        m_nextRxnId = id + 1;
    }
    Reaction copy = rxn;
    copy.setId(id);
    m_reactions.insert(id, copy);
    m_isModified = true;
    return id;
}

void Document::removeReaction(uint64_t rxnId) {
    if (m_reactions.remove(rxnId) > 0) {
        m_isModified = true;
    }
}

Reaction* Document::reaction(uint64_t rxnId) {
    auto it = m_reactions.find(rxnId);
    return (it != m_reactions.end()) ? &it.value() : nullptr;
}

const Reaction* Document::reaction(uint64_t rxnId) const {
    auto it = m_reactions.find(rxnId);
    return (it != m_reactions.end()) ? &it.value() : nullptr;
}

uint64_t Document::addGraphicObject(const GraphicObject &obj) {
    uint64_t id = obj.id();
    if (id == 0 || m_graphicObjects.contains(id)) {
        while (m_graphicObjects.contains(m_nextObjId)) m_nextObjId++;
        id = m_nextObjId++;
    } else if (id >= m_nextObjId) {
        m_nextObjId = id + 1;
    }
    GraphicObject copy = obj;
    copy.setId(id);
    m_graphicObjects.insert(id, copy);
    m_isModified = true;
    return id;
}

void Document::removeGraphicObject(uint64_t objId) {
    if (m_graphicObjects.remove(objId) > 0) {
        m_isModified = true;
    }
}

GraphicObject* Document::graphicObject(uint64_t objId) {
    auto it = m_graphicObjects.find(objId);
    return (it != m_graphicObjects.end()) ? &it.value() : nullptr;
}

const GraphicObject* Document::graphicObject(uint64_t objId) const {
    auto it = m_graphicObjects.find(objId);
    return (it != m_graphicObjects.end()) ? &it.value() : nullptr;
}

Atom* Document::findAtom(uint64_t atomId, uint64_t *outMolId) {
    for (auto it = m_molecules.begin(); it != m_molecules.end(); ++it) {
        if (it.value().hasAtom(atomId)) {
            if (outMolId) *outMolId = it.key();
            return it.value().atom(atomId);
        }
    }
    return nullptr;
}

const Atom* Document::findAtom(uint64_t atomId, uint64_t *outMolId) const {
    for (auto it = m_molecules.begin(); it != m_molecules.end(); ++it) {
        if (it.value().hasAtom(atomId)) {
            if (outMolId) *outMolId = it.key();
            return it.value().atom(atomId);
        }
    }
    return nullptr;
}

Bond* Document::findBond(uint64_t bondId, uint64_t *outMolId) {
    for (auto it = m_molecules.begin(); it != m_molecules.end(); ++it) {
        if (it.value().hasBond(bondId)) {
            if (outMolId) *outMolId = it.key();
            return it.value().bond(bondId);
        }
    }
    return nullptr;
}

const Bond* Document::findBond(uint64_t bondId, uint64_t *outMolId) const {
    for (auto it = m_molecules.begin(); it != m_molecules.end(); ++it) {
        if (it.value().hasBond(bondId)) {
            if (outMolId) *outMolId = it.key();
            return it.value().bond(bondId);
        }
    }
    return nullptr;
}

uint64_t Document::nextAtomId() const {
    uint64_t maxId = 0;
    for (const auto &m : m_molecules) {
        for (const auto &at : m.atoms()) {
            if (at.id() > maxId) maxId = at.id();
        }
    }
    if (m_nextAtomId <= maxId) m_nextAtomId = maxId + 1;
    return m_nextAtomId++;
}

uint64_t Document::nextBondId() const {
    uint64_t maxId = 0;
    for (const auto &m : m_molecules) {
        for (const auto &b : m.bonds()) {
            if (b.id() > maxId) maxId = b.id();
        }
    }
    if (m_nextBondId <= maxId) m_nextBondId = maxId + 1;
    return m_nextBondId++;
}

void Document::clear() {
    m_molecules.clear();
    m_reactions.clear();
    m_graphicObjects.clear();
    m_isModified = false;
    m_nextMolId = 1;
    m_nextRxnId = 1;
    m_nextObjId = 1;
    m_nextAtomId = 1;
    m_nextBondId = 1;
}

bool Document::isEmpty() const {
    return m_molecules.isEmpty() && m_reactions.isEmpty() && m_graphicObjects.isEmpty();
}

QRectF Document::boundingRect() const {
    QRectF rect;
    for (const auto &m : m_molecules) {
        if (!m.isVisible()) continue;
        rect = rect.united(m.boundingRect());
    }
    for (const auto &g : m_graphicObjects) {
        if (!g.isVisible()) continue;
        rect = rect.united(g.boundingRect());
    }
    return rect;
}

QJsonObject Document::toJson() const {
    QJsonObject obj;
    obj["formatVersion"] = 1;
    obj["title"] = m_title;
    obj["author"] = m_author;
    obj["created"] = m_created.toString(Qt::ISODate);
    obj["modified"] = QDateTime::currentDateTime().toString(Qt::ISODate);

    obj["style"] = m_style.toJson();
    obj["pageSetup"] = m_pageSetup.toJson();

    QJsonArray molArr;
    for (const auto &m : m_molecules) molArr.append(m.toJson());
    obj["molecules"] = molArr;

    QJsonArray rxnArr;
    for (const auto &r : m_reactions) rxnArr.append(r.toJson());
    obj["reactions"] = rxnArr;

    QJsonArray grArr;
    for (const auto &g : m_graphicObjects) grArr.append(g.toJson());
    obj["graphicObjects"] = grArr;

    return obj;
}

Document Document::fromJson(const QJsonObject &json) {
    Document doc;
    doc.setTitle(json["title"].toString("Untitled"));
    doc.setAuthor(json["author"].toString());
    doc.setStyle(DocumentStyle::fromJson(json["style"].toObject()));
    doc.setPageSetup(PageSetup::fromJson(json["pageSetup"].toObject()));

    const QJsonArray molArr = json["molecules"].toArray();
    for (const auto &v : molArr) doc.addMolecule(Molecule::fromJson(v.toObject()));

    const QJsonArray rxnArr = json["reactions"].toArray();
    for (const auto &v : rxnArr) doc.addReaction(Reaction::fromJson(v.toObject()));

    const QJsonArray grArr = json["graphicObjects"].toArray();
    for (const auto &v : grArr) doc.addGraphicObject(GraphicObject::fromJson(v.toObject()));

    doc.setModified(false);
    return doc;
}

} // namespace MolForge
