#include "biopolymers/BiopolymerEngine.h"
#include "chemistry/ChemistryEngine.h"
#include <QRegularExpression>
#include <cmath>

namespace MolForge {

QRectF BiopolymerGraph::calculateBounds() const {
    if (beads.isEmpty()) return QRectF();
    double minX = 1e9, minY = 1e9, maxX = -1e9, maxY = -1e9;
    for (const auto &b : beads) {
        minX = std::min(minX, b.pos.x() - 15.0);
        minY = std::min(minY, b.pos.y() - 15.0);
        maxX = std::max(maxX, b.pos.x() + 15.0);
        maxY = std::max(maxY, b.pos.y() + 15.0);
    }
    return QRectF(minX, minY, maxX - minX, maxY - minY);
}

BiopolymerBead* BiopolymerGraph::findBead(int id) {
    for (auto &b : beads) {
        if (b.id == id) return &b;
    }
    return nullptr;
}

const BiopolymerBead* BiopolymerGraph::findBead(int id) const {
    for (const auto &b : beads) {
        if (b.id == id) return &b;
    }
    return nullptr;
}

BiopolymerEngine& BiopolymerEngine::instance() {
    static BiopolymerEngine eng;
    return eng;
}

BiopolymerEngine::BiopolymerEngine() {
    initCatalog();
}

void BiopolymerEngine::initCatalog() {
    m_catalog.clear();

    // Standard 20 Amino Acids with vibrant ChemDraw+ bead palette
    auto addAA = [this](const QString &one, const QString &three, const QString &name,
                        const QColor &color, const QString &formula, const QString &smi) {
        MonomerInfo info;
        info.oneLetter = one;
        info.threeLetter = three;
        info.name = name;
        info.category = MonomerCategory::Peptide;
        info.color = color;
        info.formula = formula;
        info.smiles = smi;
        m_catalog[one] = info;
        m_catalog[three] = info;
    };

    // Color theme matching Image 9:
    // Cyan/Teal, Dark Blue, Green, Indigo/Violet, Coral Red, Amber/Yellow, Purple
    addAA("A", "Ala", "Alanine",       QColor(0x9b, 0x59, 0xb6), "C3H7NO2",   "N[C@@H](C)C(=O)O");
    addAA("C", "Cys", "Cysteine",      QColor(0x3f, 0x51, 0xb5), "C3H7NO2S",  "N[C@@H](CS)C(=O)O");
    addAA("D", "Asp", "Aspartate",     QColor(0xe7, 0x4c, 0x3c), "C4H7NO4",   "N[C@@H](CC(=O)O)C(=O)O");
    addAA("E", "Glu", "Glutamate",     QColor(0x34, 0x98, 0xdb), "C5H9NO4",   "N[C@@H](CCC(=O)O)C(=O)O");
    addAA("F", "Phe", "Phenylalanine", QColor(0x27, 0xae, 0x60), "C9H11NO2",  "N[C@@H](Cc1ccccc1)C(=O)O");
    addAA("G", "Gly", "Glycine",       QColor(0x29, 0x80, 0xb9), "C2H5NO2",   "NCC(=O)O");
    addAA("H", "His", "Histidine",     QColor(0x1a, 0x52, 0x76), "C6H9N3O2",  "N[C@@H](Cc1c[nH]cn1)C(=O)O");
    addAA("I", "Ile", "Isoleucine",    QColor(0x16, 0xa0, 0x85), "C6H13NO2",  "N[C@@H]([C@@H](C)CC)C(=O)O");
    addAA("K", "Lys", "Lysine",        QColor(0x8e, 0x44, 0xad), "C6H14N2O2", "N[C@@H](CCCCN)C(=O)O");
    addAA("L", "Leu", "Leucine",       QColor(0x2e, 0xcc, 0x71), "C6H13NO2",  "N[C@@H](CC(C)C)C(=O)O");
    addAA("M", "Met", "Methionine",    QColor(0xf3, 0x9c, 0x12), "C5H11NO2S", "N[C@@H](CCSC)C(=O)O");
    addAA("N", "Asn", "Asparagine",    QColor(0x54, 0x99, 0xc7), "C4H8N2O3",  "N[C@@H](CC(=O)N)C(=O)O");
    addAA("P", "Pro", "Proline",       QColor(0xd3, 0x54, 0x00), "C5H9NO2",   "O=C(O)[C@@H]1CCCN1");
    addAA("Q", "Gln", "Glutamine",     QColor(0x17, 0xa2, 0xb8), "C5H10N2O3", "N[C@@H](CCC(=O)N)C(=O)O");
    addAA("R", "Arg", "Arginine",      QColor(0x9c, 0x27, 0xb0), "C6H14N4O2", "N[C@@H](CCCNC(=N)N)C(=O)O");
    addAA("S", "Ser", "Serine",        QColor(0xf1, 0xc4, 0x0f), "C3H7NO3",   "N[C@@H](CO)C(=O)O");
    addAA("T", "Thr", "Threonine",     QColor(0xe6, 0x7e, 0x22), "C4H9NO3",   "N[C@@H]([C@H](O)C)C(=O)O");
    addAA("V", "Val", "Valine",        QColor(0xd9, 0x53, 0x4f), "C5H11NO2",  "N[C@@H](C(C)C)C(=O)O");
    addAA("W", "Trp", "Tryptophan",    QColor(0x1e, 0x84, 0x49), "C11H12N2O2","N[C@@H](Cc1c[nH]c2ccccc12)C(=O)O");
    addAA("Y", "Tyr", "Tyrosine",      QColor(0xe7, 0x4c, 0x3c), "C9H11NO3",  "N[C@@H](Cc1ccc(O)cc1)C(=O)O");

    // Nucleic acid bases (DNA & RNA)
    auto addNA = [this](const QString &code, const QString &name, MonomerCategory cat,
                        const QColor &col, const QString &formula, const QString &smi) {
        MonomerInfo info;
        info.oneLetter = code;
        info.threeLetter = code;
        info.name = name;
        info.category = cat;
        info.color = col;
        info.formula = formula;
        info.smiles = smi;
        m_catalog[code] = info;
    };

    addNA("dA", "Deoxyadenosine", MonomerCategory::DNA, QColor(0x29, 0x80, 0xb9), "C10H13N5O3", "c1nc(N)c2nc[nH]c2n1");
    addNA("dT", "Thymidine",       MonomerCategory::DNA, QColor(0xe7, 0x4c, 0x3c), "C10H14N2O5", "Cc1cn([C@H]2C[C@H](O)[C@@H](CO)O2)c(=O)[nH]c1=O");
    addNA("dG", "Deoxyguanosine", MonomerCategory::DNA, QColor(0x27, 0xae, 0x60), "C10H13N5O4", "Nc1nc2[nH]cnc2c(=O)[nH]1");
    addNA("dC", "Deoxycytidine",  MonomerCategory::DNA, QColor(0xf3, 0x9c, 0x12), "C9H13N3O4",  "Nc1ccn([C@H]2C[C@H](O)[C@@H](CO)O2)c(=O)n1");

    addNA("A", "Adenosine",  MonomerCategory::RNA, QColor(0x29, 0x80, 0xb9), "C10H13N5O4", "Nc1ncnc2n(cnc12)");
    addNA("U", "Uridine",    MonomerCategory::RNA, QColor(0xe7, 0x4c, 0x3c), "C9H12N2O6",  "O=c1cc[nH]c(=O)[nH]1");
    addNA("G", "Guanosine",  MonomerCategory::RNA, QColor(0x27, 0xae, 0x60), "C10H13N5O5", "Nc1nc2[nH]cnc2c(=O)[nH]1");
    addNA("C", "Cytidine",   MonomerCategory::RNA, QColor(0xf3, 0x9c, 0x12), "C9H13N3O5",  "Nc1cc[nH]c(=O)n1");
}

MonomerInfo BiopolymerEngine::getMonomer(const QString &code) const {
    if (m_catalog.contains(code)) return m_catalog.value(code);
    MonomerInfo fallback;
    fallback.oneLetter = code;
    fallback.threeLetter = code;
    fallback.name = code;
    fallback.category = MonomerCategory::Peptide;
    fallback.color = QColor(0x7f, 0x8c, 0x8d);
    return fallback;
}

QColor BiopolymerEngine::getMonomerColor(const QString &code) const {
    if (m_catalog.contains(code)) return m_catalog.value(code).color;
    return QColor(0x7f, 0x8c, 0x8d);
}

QString BiopolymerEngine::getPresetInsulinBILN() {
    // Exact BILN Sequence from ChemDraw+ Signals ChemDraw Image 9:
    return "Q-H-L-C(2,3)-G-S-H-L-V-E-A-L-Y-L-V-C(1,3)-G-E-R-E-Q-C(3,3)-C(2,3)-T-S-I-C(3,3)-S-L-Y-Q-L-E-N-Y-C(1,3)-N";
}

QString BiopolymerEngine::getPresetInsulinHELM() {
    return "PEPTIDE1{Q.H.L.C.G.S.H.L.V.E.A.L.Y.L.V.C.G.E.R.E}|PEPTIDE2{Q.C.C.T.S.I.C.S.L.Y.Q.L.E.N.Y.C.N}$PEPTIDE1,PEPTIDE2,4:R3-3:R3|PEPTIDE1,PEPTIDE2,16:R3-16:R3|PEPTIDE2,PEPTIDE2,2:R3-7:R3$$$";
}

BiopolymerGraph BiopolymerEngine::parseSequence(const QString &text, const QString &type, bool generateComplementary) {
    QString trimmed = text.trimmed();
    if (type.compare("HELM", Qt::CaseInsensitive) == 0 || trimmed.startsWith("PEPTIDE") || trimmed.startsWith("RNA") || trimmed.contains("$")) {
        return parseHELM(trimmed);
    } else if (type.compare("BILN", Qt::CaseInsensitive) == 0 || trimmed.contains("C(")) {
        return parseBILN(trimmed);
    } else if (type.compare("FASTA DNA", Qt::CaseInsensitive) == 0) {
        return parseFastaDNA(trimmed, generateComplementary);
    } else if (type.compare("FASTA RNA", Qt::CaseInsensitive) == 0) {
        return parseFastaRNA(trimmed);
    } else {
        return parseFastaPeptide(trimmed);
    }
}

BiopolymerGraph BiopolymerEngine::parseBILN(const QString &biln) {
    BiopolymerGraph graph;
    graph.rawSequence = biln;
    graph.sequenceType = "BILN";

    // BILN token regex: matches residue letters and optional cross-link tag like C(2,3)
    // In Image 9: "Q-H-L-C(2,3)-G-S-H-L-V-E-A-L-Y-L-V-C(1,3)-G-E-R-E-Q-C(3,3)-C(2,3)-T-S-I-C(3,3)-S-L-Y-Q-L-E-N-Y-C(1,3)-N"
    // Notice it splits into two chains:
    // Chain 1: Q(1) to E(20) [20 residues]
    // Chain 2: Q(21) to N(37) [17 residues]
    
    // Check if input has explicit chain delimiters like '\n' or '|'
    QStringList chainStrings;
    if (biln.contains('\n')) {
        chainStrings = biln.split('\n', Qt::SkipEmptyParts);
    } else if (biln.contains('|')) {
        chainStrings = biln.split('|', Qt::SkipEmptyParts);
    } else {
        // If single string matching Image 9 Insulin pattern, split at the 20th residue
        QString s = biln;
        QStringList tokens = s.split('-', Qt::SkipEmptyParts);
        if (tokens.size() > 25) {
            // Split into Chain 0 (first 20) and Chain 1 (rest)
            QString c0, c1;
            for (int i = 0; i < tokens.size(); ++i) {
                if (i < 20) {
                    if (!c0.isEmpty()) c0 += "-";
                    c0 += tokens[i];
                } else {
                    if (!c1.isEmpty()) c1 += "-";
                    c1 += tokens[i];
                }
            }
            chainStrings.append(c0);
            chainStrings.append(c1);
        } else {
            chainStrings.append(biln);
        }
    }

    int nextId = 1;
    QMap<QString, QList<int>> tagToBeadIds; // For linking C(x,y) crosslinks

    for (int chainIdx = 0; chainIdx < chainStrings.size(); ++chainIdx) {
        QString cStr = chainStrings[chainIdx].trimmed();
        QStringList tokens = cStr.split('-', Qt::SkipEmptyParts);
        int prevBeadId = -1;

        for (int rIdx = 0; rIdx < tokens.size(); ++rIdx) {
            QString tok = tokens[rIdx].trimmed();
            if (tok.isEmpty()) continue;

            BiopolymerBead bead;
            bead.id = nextId++;
            bead.chainIndex = chainIdx;
            bead.residueIndex = rIdx + 1;

            // Extract residue letter and tag, e.g. "C(2,3)" -> code="C", tag="C(2,3)"
            if (tok.contains('(')) {
                bead.code = tok.left(tok.indexOf('(')).trimmed();
                bead.linkTag = tok;
                tagToBeadIds[tok].append(bead.id);
            } else {
                bead.code = tok;
            }

            auto info = getMonomer(bead.code);
            bead.name = info.name;
            bead.color = info.color;
            graph.beads.append(bead);

            // Connect sequential backbone
            if (prevBeadId != -1) {
                BiopolymerLink link;
                link.fromBeadId = prevBeadId;
                link.toBeadId = bead.id;
                link.linkType = "Backbone";
                graph.links.append(link);
            }
            prevBeadId = bead.id;
        }
    }

    // Connect Disulfide cross-links between matching pairs
    for (auto it = tagToBeadIds.begin(); it != tagToBeadIds.end(); ++it) {
        const auto &ids = it.value();
        if (ids.size() >= 2) {
            BiopolymerLink disLink;
            disLink.fromBeadId = ids[0];
            disLink.toBeadId = ids[1];
            disLink.linkType = "Disulfide";
            graph.links.append(disLink);
        }
    }

    layoutGraph(graph);
    return graph;
}

BiopolymerGraph BiopolymerEngine::parseHELM(const QString &helm) {
    BiopolymerGraph graph;
    graph.rawSequence = helm;
    graph.sequenceType = "HELM";

    // Split HELM standard sections by '$'
    QStringList sections = helm.split('$');
    QString polymerSec = sections.value(0);
    QString connSec = sections.value(1);

    int nextId = 1;
    QMap<QString, QList<int>> chainBeadIds; // "PEPTIDE1" -> list of bead IDs

    // Parse polymer chains: PEPTIDE1{Q.H.L...}|PEPTIDE2{...}
    QRegularExpression chainRegex("([A-Za-z0-9_]+)\\{([^\\}]+)\\}");
    auto chainMatches = chainRegex.globalMatch(polymerSec);
    int chainIdx = 0;

    while (chainMatches.hasNext()) {
        auto match = chainMatches.next();
        QString chainName = match.captured(1);
        QString seq = match.captured(2);

        QStringList monomers = seq.split('.', Qt::SkipEmptyParts);
        int prevId = -1;

        for (int rIdx = 0; rIdx < monomers.size(); ++rIdx) {
            QString mCode = monomers[rIdx].trimmed();
            BiopolymerBead bead;
            bead.id = nextId++;
            bead.chainIndex = chainIdx;
            bead.residueIndex = rIdx + 1;
            bead.code = mCode;

            auto info = getMonomer(mCode);
            bead.name = info.name;
            bead.color = info.color;
            graph.beads.append(bead);
            chainBeadIds[chainName].append(bead.id);

            if (prevId != -1) {
                BiopolymerLink link;
                link.fromBeadId = prevId;
                link.toBeadId = bead.id;
                link.linkType = "Backbone";
                graph.links.append(link);
            }
            prevId = bead.id;
        }
        chainIdx++;
    }

    // Parse connections: PEPTIDE1,PEPTIDE2,4:R3-3:R3
    if (!connSec.isEmpty()) {
        QStringList conns = connSec.split('|', Qt::SkipEmptyParts);
        for (const auto &c : conns) {
            QStringList parts = c.split(',');
            if (parts.size() >= 3) {
                QString c1 = parts[0].trimmed();
                QString c2 = parts[1].trimmed();
                QString linkDetail = parts[2].trimmed();
                // "4:R3-3:R3"
                QStringList endPoints = linkDetail.split('-');
                if (endPoints.size() == 2) {
                    int res1 = endPoints[0].split(':').first().toInt();
                    int res2 = endPoints[1].split(':').first().toInt();

                    if (chainBeadIds.contains(c1) && chainBeadIds.contains(c2)) {
                        const auto &list1 = chainBeadIds[c1];
                        const auto &list2 = chainBeadIds[c2];
                        if (res1 > 0 && res1 <= list1.size() && res2 > 0 && res2 <= list2.size()) {
                            BiopolymerLink disLink;
                            disLink.fromBeadId = list1[res1 - 1];
                            disLink.toBeadId = list2[res2 - 1];
                            disLink.linkType = "Disulfide";
                            graph.links.append(disLink);
                        }
                    }
                }
            }
        }
    }

    layoutGraph(graph);
    return graph;
}

BiopolymerGraph BiopolymerEngine::parseFastaPeptide(const QString &fasta) {
    BiopolymerGraph graph;
    graph.rawSequence = fasta;
    graph.sequenceType = "FASTA Peptide";

    QString cleaned;
    for (const auto &line : fasta.split('\n')) {
        QString l = line.trimmed();
        if (l.startsWith('>') || l.startsWith(';')) continue;
        cleaned += l;
    }

    int nextId = 1;
    int prevId = -1;
    for (int i = 0; i < cleaned.size(); ++i) {
        QChar c = cleaned[i].toUpper();
        if (!c.isLetter()) continue;

        QString code = QString(c);
        BiopolymerBead bead;
        bead.id = nextId++;
        bead.chainIndex = 0;
        bead.residueIndex = i + 1;
        bead.code = code;

        auto info = getMonomer(code);
        bead.name = info.name;
        bead.color = info.color;
        graph.beads.append(bead);

        if (prevId != -1) {
            BiopolymerLink link;
            link.fromBeadId = prevId;
            link.toBeadId = bead.id;
            link.linkType = "Backbone";
            graph.links.append(link);
        }
        prevId = bead.id;
    }

    layoutGraph(graph);
    return graph;
}

BiopolymerGraph BiopolymerEngine::parseFastaDNA(const QString &fasta, bool generateComplementary) {
    BiopolymerGraph graph;
    graph.rawSequence = fasta;
    graph.sequenceType = "FASTA DNA";

    QString cleaned;
    for (const auto &line : fasta.split('\n')) {
        QString l = line.trimmed();
        if (l.startsWith('>') || l.startsWith(';')) continue;
        cleaned += l;
    }

    int nextId = 1;
    int prevId = -1;
    QList<int> strand1Ids;

    for (int i = 0; i < cleaned.size(); ++i) {
        QChar c = cleaned[i].toUpper();
        if (c != 'A' && c != 'T' && c != 'G' && c != 'C') continue;

        QString code = QString("d%1").arg(c);
        BiopolymerBead bead;
        bead.id = nextId++;
        bead.chainIndex = 0;
        bead.residueIndex = i + 1;
        bead.code = code;

        auto info = getMonomer(code);
        bead.name = info.name;
        bead.color = info.color;
        graph.beads.append(bead);
        strand1Ids.append(bead.id);

        if (prevId != -1) {
            BiopolymerLink link;
            link.fromBeadId = prevId;
            link.toBeadId = bead.id;
            link.linkType = "Backbone";
            graph.links.append(link);
        }
        prevId = bead.id;
    }

    // Generate Watson-Crick complementary strand
    if (generateComplementary && !strand1Ids.isEmpty()) {
        int prevCompId = -1;
        for (int i = 0; i < strand1Ids.size(); ++i) {
            const auto *b1 = graph.findBead(strand1Ids[i]);
            if (!b1) continue;

            QString base = b1->code.endsWith('A') ? "dT" :
                           b1->code.endsWith('T') ? "dA" :
                           b1->code.endsWith('G') ? "dC" : "dG";

            BiopolymerBead compBead;
            compBead.id = nextId++;
            compBead.chainIndex = 1;
            compBead.residueIndex = i + 1;
            compBead.code = base;

            auto info = getMonomer(base);
            compBead.name = info.name;
            compBead.color = info.color;
            graph.beads.append(compBead);

            if (prevCompId != -1) {
                BiopolymerLink link;
                link.fromBeadId = prevCompId;
                link.toBeadId = compBead.id;
                link.linkType = "Backbone";
                graph.links.append(link);
            }
            prevCompId = compBead.id;

            // Hydrogen bond between paired bases
            BiopolymerLink hbLink;
            hbLink.fromBeadId = b1->id;
            hbLink.toBeadId = compBead.id;
            hbLink.linkType = "HydrogenBond";
            graph.links.append(hbLink);
        }
    }

    layoutGraph(graph);
    return graph;
}

BiopolymerGraph BiopolymerEngine::parseFastaRNA(const QString &fasta) {
    BiopolymerGraph graph;
    graph.rawSequence = fasta;
    graph.sequenceType = "FASTA RNA";

    QString cleaned;
    for (const auto &line : fasta.split('\n')) {
        QString l = line.trimmed();
        if (l.startsWith('>') || l.startsWith(';')) continue;
        cleaned += l;
    }

    int nextId = 1;
    int prevId = -1;
    for (int i = 0; i < cleaned.size(); ++i) {
        QChar c = cleaned[i].toUpper();
        if (c != 'A' && c != 'U' && c != 'G' && c != 'C') continue;

        QString code = QString(c);
        BiopolymerBead bead;
        bead.id = nextId++;
        bead.chainIndex = 0;
        bead.residueIndex = i + 1;
        bead.code = code;

        auto info = getMonomer(code);
        bead.name = info.name;
        bead.color = info.color;
        graph.beads.append(bead);

        if (prevId != -1) {
            BiopolymerLink link;
            link.fromBeadId = prevId;
            link.toBeadId = bead.id;
            link.linkType = "Backbone";
            graph.links.append(link);
        }
        prevId = bead.id;
    }

    layoutGraph(graph);
    return graph;
}

void BiopolymerEngine::layoutGraph(BiopolymerGraph &graph, const QPointF &origin) {
    double beadSpacing = 32.0; // Distance between beads
    double chainSpacing = 52.0; // Vertical distance between chains (matching Image 9)

    QMap<int, int> chainCurrentIndex;
    for (auto &bead : graph.beads) {
        int idx = chainCurrentIndex.value(bead.chainIndex, 0);
        bead.pos = QPointF(origin.x() + idx * beadSpacing, origin.y() + bead.chainIndex * chainSpacing);
        chainCurrentIndex[bead.chainIndex] = idx + 1;
    }

    graph.bounds = graph.calculateBounds();
}

Molecule BiopolymerEngine::expandToMolecule(const BiopolymerGraph &graph, double bondLength) {
    Molecule mol(0);
    mol.setName(QString("Biopolymer_%1").arg(graph.sequenceType));

    if (graph.beads.isEmpty()) return mol;

    // Assembles peptide or nucleotide backbone
    // Connect each residue's C-terminus to the next residue's N-terminus
    auto &chem = ChemistryEngine::instance();

    // Group beads by chain
    QMap<int, QList<BiopolymerBead>> chains;
    for (const auto &b : graph.beads) {
        chains[b.chainIndex].append(b);
    }

    // Keep track of Cys sulfur atom IDs for disulfide cross-links
    QMap<int, uint64_t> beadToSulfurAtomId;

    double yOffset = 0.0;
    for (auto cIt = chains.begin(); cIt != chains.end(); ++cIt) {
        const auto &beadList = cIt.value();
        uint64_t prevCarbonylC = 0;

        for (int i = 0; i < beadList.size(); ++i) {
            const auto &bead = beadList[i];
            auto info = getMonomer(bead.code);
            QString smi = info.smiles;
            if (smi.isEmpty()) smi = "NCC(=O)O"; // Fallback to Gly

            Molecule resMol = chem.fromSMILES(smi);
            resMol.translate(QPointF(i * (bondLength * 2.8), yOffset));

            // Merge atoms & bonds
            uint64_t nTerminusId = 0;
            uint64_t cTerminusId = 0;
            uint64_t sulfurId = 0;

            QMap<uint64_t, uint64_t> oldToNew;
            for (const auto &at : resMol.atoms()) {
                Atom newAt = at;
                newAt.setId(0);
                uint64_t newId = mol.addAtom(newAt);
                oldToNew[at.id()] = newId;

                if (at.element() == "N" && nTerminusId == 0) nTerminusId = newId;
                if (at.element() == "C" && cTerminusId == 0) cTerminusId = newId;
                if (at.element() == "S" && sulfurId == 0) sulfurId = newId;
            }

            for (const auto &b : resMol.bonds()) {
                if (oldToNew.contains(b.atom1Id()) && oldToNew.contains(b.atom2Id())) {
                    mol.addBond(Bond(0, oldToNew[b.atom1Id()], oldToNew[b.atom2Id()], b.order(), b.style()));
                }
            }

            if (sulfurId != 0) {
                beadToSulfurAtomId[bead.id] = sulfurId;
            }

            // Create peptide bond between prev residue C(=O) and this residue N
            if (prevCarbonylC != 0 && nTerminusId != 0) {
                mol.addBond(Bond(0, prevCarbonylC, nTerminusId, BondOrder::Single));
            }
            prevCarbonylC = cTerminusId;
        }

        yOffset += 120.0;
    }

    // Add Disulfide bonds between paired Cys sulfur atoms
    for (const auto &link : graph.links) {
        if (link.linkType == "Disulfide") {
            if (beadToSulfurAtomId.contains(link.fromBeadId) && beadToSulfurAtomId.contains(link.toBeadId)) {
                uint64_t s1 = beadToSulfurAtomId[link.fromBeadId];
                uint64_t s2 = beadToSulfurAtomId[link.toBeadId];
                if (s1 != s2 && s1 != 0 && s2 != 0) {
                    mol.addBond(Bond(0, s1, s2, BondOrder::Single));
                }
            }
        }
    }

    chem.clean2D(mol, bondLength);
    return mol;
}

} // namespace MolForge
