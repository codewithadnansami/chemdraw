#pragma once

#include "Molecule.h"
#include "Reaction.h"
#include "GraphicObject.h"
#include <QMap>
#include <QString>
#include <QRectF>
#include <QSizeF>
#include <QJsonObject>
#include <QDateTime>

namespace MolForge {

enum class PageFormat {
    A4,
    Letter,
    Custom
};

enum class AtomColorMode {
    Monochrome,
    CPK
};

struct DocumentStyle {
    QString presetName{"ACS Document 1996"};
    double standardBondLength{30.0};
    double bondSpacing{5.4};          // 18% of 30 pt
    double lineWidth{1.2};
    double boldBondWidth{2.6};
    double hashSpacing{2.5};
    QString fontFamily{"Helvetica"};
    int fontSize{10};
    AtomColorMode colorMode{AtomColorMode::Monochrome};

    QJsonObject toJson() const;
    static DocumentStyle fromJson(const QJsonObject &json);
};

struct PageSetup {
    PageFormat format{PageFormat::A4};
    QSizeF customSize{595.28, 841.89}; // A4 in points
    double margin{36.0};               // 0.5 inch
    bool showGrid{true};
    double gridSize{15.0};
    bool snapToGrid{false};
    bool snapToAngle{true};
    double angleSnapIncrement{15.0};

    QSizeF pageSize() const {
        if (format == PageFormat::Letter) return QSizeF(612.0, 792.0);
        if (format == PageFormat::A4) return QSizeF(595.28, 841.89);
        return customSize;
    }

    QJsonObject toJson() const;
    static PageSetup fromJson(const QJsonObject &json);
};

class Document {
public:
    Document();

    QString title() const { return m_title; }
    void setTitle(const QString &title) { m_title = title; }

    QString author() const { return m_author; }
    void setAuthor(const QString &author) { m_author = author; }

    bool isModified() const { return m_isModified; }
    void setModified(bool mod = true) { m_isModified = mod; }

    // Molecules
    uint64_t addMolecule(const Molecule &mol);
    void removeMolecule(uint64_t molId);
    Molecule* molecule(uint64_t molId);
    const Molecule* molecule(uint64_t molId) const;
    const QMap<uint64_t, Molecule>& molecules() const { return m_molecules; }
    QMap<uint64_t, Molecule>& molecules() { return m_molecules; }

    // Reactions
    uint64_t addReaction(const Reaction &rxn);
    void removeReaction(uint64_t rxnId);
    Reaction* reaction(uint64_t rxnId);
    const Reaction* reaction(uint64_t rxnId) const;
    const QMap<uint64_t, Reaction>& reactions() const { return m_reactions; }
    QMap<uint64_t, Reaction>& reactions() { return m_reactions; }

    // Graphic Objects
    uint64_t addGraphicObject(const GraphicObject &obj);
    void removeGraphicObject(uint64_t objId);
    GraphicObject* graphicObject(uint64_t objId);
    const GraphicObject* graphicObject(uint64_t objId) const;
    const QMap<uint64_t, GraphicObject>& graphicObjects() const { return m_graphicObjects; }
    QMap<uint64_t, GraphicObject>& graphicObjects() { return m_graphicObjects; }

    // Lookup
    Atom* findAtom(uint64_t atomId, uint64_t *outMolId = nullptr);
    Bond* findBond(uint64_t bondId, uint64_t *outMolId = nullptr);
    const Atom* findAtom(uint64_t atomId, uint64_t *outMolId = nullptr) const;
    const Bond* findBond(uint64_t bondId, uint64_t *outMolId = nullptr) const;
    bool hasAtom(uint64_t atomId) const { return findAtom(atomId) != nullptr; }
    bool hasBond(uint64_t bondId) const { return findBond(bondId) != nullptr; }

    uint64_t nextAtomId() const;
    uint64_t nextBondId() const;

    // Style & Page
    DocumentStyle& style() { return m_style; }
    const DocumentStyle& style() const { return m_style; }
    void setStyle(const DocumentStyle &style) { m_style = style; }

    PageSetup& pageSetup() { return m_pageSetup; }
    const PageSetup& pageSetup() const { return m_pageSetup; }
    void setPageSetup(const PageSetup &ps) { m_pageSetup = ps; }

    void clear();
    bool isEmpty() const;
    QRectF boundingRect() const;

    // Serialization
    QJsonObject toJson() const;
    static Document fromJson(const QJsonObject &json);

private:
    QString m_title{"Untitled"};
    QString m_author;
    QDateTime m_created;
    QDateTime m_modified;
    bool m_isModified{false};

    QMap<uint64_t, Molecule> m_molecules;
    QMap<uint64_t, Reaction> m_reactions;
    QMap<uint64_t, GraphicObject> m_graphicObjects;

    DocumentStyle m_style;
    PageSetup m_pageSetup;

    uint64_t m_nextMolId{1};
    uint64_t m_nextRxnId{1};
    uint64_t m_nextObjId{1};
    mutable uint64_t m_nextAtomId{1};
    mutable uint64_t m_nextBondId{1};
};

} // namespace MolForge
