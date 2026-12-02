#pragma once

#include <QString>
#include <QStringList>
#include <QList>
#include <QMap>
#include <QColor>
#include <QPointF>
#include <QRectF>
#include "model/Molecule.h"

namespace MolForge {

enum class MonomerCategory {
    Peptide,
    DNA,
    RNA,
    ChemModifier
};

struct MonomerInfo {
    QString oneLetter;
    QString threeLetter;
    QString name;
    MonomerCategory category{MonomerCategory::Peptide};
    QColor color{QColor(0x34, 0x98, 0xdb)};
    QString formula;
    QString smiles;
};

struct BiopolymerBead {
    int id{0};
    QString code;          // 1-letter or abbreviation, e.g. "Q", "H", "L", "C", "dA", "dT"
    QString name;          // Full name, e.g. "Glutamine"
    QColor color{QColor(0x34, 0x98, 0xdb)};
    int chainIndex{0};     // 0 = Chain A, 1 = Chain B, etc.
    int residueIndex{0};   // 1, 2, 3...
    QPointF pos{0.0, 0.0};
    QString linkTag;       // e.g. "C(2,3)" for BILN pairing
};

struct BiopolymerLink {
    int fromBeadId{0};
    int toBeadId{0};
    QString linkType{"Backbone"}; // "Backbone", "Disulfide", "HydrogenBond"
};

struct BiopolymerGraph {
    QList<BiopolymerBead> beads;
    QList<BiopolymerLink> links;
    QString rawSequence;
    QString sequenceType;  // "HELM", "BILN", "FASTA DNA", "FASTA RNA", "FASTA Peptide"
    QRectF bounds;

    QRectF calculateBounds() const;
    BiopolymerBead* findBead(int id);
    const BiopolymerBead* findBead(int id) const;
};

class BiopolymerEngine {
public:
    static BiopolymerEngine& instance();

    // Catalog & palette
    const QMap<QString, MonomerInfo>& monomerCatalog() const { return m_catalog; }
    MonomerInfo getMonomer(const QString &code) const;
    QColor getMonomerColor(const QString &code) const;

    // Sequence Parsers
    BiopolymerGraph parseSequence(const QString &text, const QString &type, bool generateComplementary = false);
    BiopolymerGraph parseHELM(const QString &helm);
    BiopolymerGraph parseBILN(const QString &biln);
    BiopolymerGraph parseFastaPeptide(const QString &fasta);
    BiopolymerGraph parseFastaDNA(const QString &fasta, bool generateComplementary = false);
    BiopolymerGraph parseFastaRNA(const QString &fasta);

    // Chemical Expansion (Sequence Beads -> Full 2D Atom/Bond Molecule)
    Molecule expandToMolecule(const BiopolymerGraph &graph, double bondLength = 35.0);

    // Layout
    void layoutGraph(BiopolymerGraph &graph, const QPointF &origin = QPointF(100.0, 100.0));

    // Preset Sequences
    static QString getPresetInsulinBILN();
    static QString getPresetInsulinHELM();

private:
    BiopolymerEngine();
    void initCatalog();
    QMap<QString, MonomerInfo> m_catalog;
};

} // namespace MolForge
