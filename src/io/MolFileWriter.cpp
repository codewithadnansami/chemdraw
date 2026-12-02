#include "MolFileWriter.h"
#include "model/ChemicalAbbreviation.h"
#include <QFile>
#include <QTextStream>
#include <QStringList>

namespace MolForge {

QString MolFileWriter::writeMolString(const Molecule &mol) {
    QString out;
    QTextStream ts(&out);

    // Header block
    ts << (mol.name().isEmpty() ? "Untitled" : mol.name()) << "\n";
    ts << "  MolForge 1.0.0 2D\n\n";

    // Counts line
    int numAtoms = mol.atomCount();
    int numBonds = mol.bondCount();
    ts << QString("%1%2  0  0  0  0  0  0  0  0999 V2000\n")
              .arg(numAtoms, 3)
              .arg(numBonds, 3);

    // Atom block: map atom ID to 1-based index
    QHash<uint64_t, int> idToIndex;
    int idx = 1;
    for (const auto &at : mol.atoms()) {
        idToIndex[at.id()] = idx++;
        // MDL coordinates: y is inverted
        double x = at.position().x() / 30.0;
        double y = -at.position().y() / 30.0;
        double z = at.z() / 30.0;

        int chargeCode = 0;
        if (at.formalCharge() == 3) chargeCode = 1;
        else if (at.formalCharge() == 2) chargeCode = 2;
        else if (at.formalCharge() == 1) chargeCode = 3;
        else if (at.formalCharge() == -1) chargeCode = 5;
        else if (at.formalCharge() == -2) chargeCode = 6;
        else if (at.formalCharge() == -3) chargeCode = 7;

        QString sym = at.element();
        if (at.isRGroup()) {
            sym = "R#";
        } else if (sym.length() > 3) {
            sym = sym.left(3);
        }

        ts << QString("%1%2%3 %4  0  %5  0  0  0  0  0  0  0  0  0\n")
                  .arg(x, 10, 'f', 4)
                  .arg(y, 10, 'f', 4)
                  .arg(z, 10, 'f', 4)
                  .arg(sym, -3)
                  .arg(chargeCode, 1);
    }

    // Bond block
    for (const auto &b : mol.bonds()) {
        int i1 = idToIndex.value(b.atom1Id(), 0);
        int i2 = idToIndex.value(b.atom2Id(), 0);
        if (i1 == 0 || i2 == 0) continue;

        int orderCode = 1;
        if (b.order() == BondOrder::Double) orderCode = 2;
        else if (b.order() == BondOrder::Triple) orderCode = 3;
        else if (b.order() == BondOrder::Aromatic) orderCode = 4;

        int stereoCode = 0;
        if (b.style() == BondStyle::Wedge) stereoCode = 1;        // Up
        else if (b.style() == BondStyle::HashedWedge) stereoCode = 6; // Down
        else if (b.style() == BondStyle::Wavy) stereoCode = 4;        // Either

        ts << QString("%1%2%3%4  0  0  0\n")
                  .arg(i1, 3)
                  .arg(i2, 3)
                  .arg(orderCode, 3)
                  .arg(stereoCode, 3);
    }

    // Atom alias block for custom labels and abbreviations
    for (const auto &at : mol.atoms()) {
        if (!at.customLabel().isEmpty()) {
            int atIdx = idToIndex.value(at.id(), 0);
            if (atIdx > 0) {
                ts << QString("A  %1\n%2\n").arg(atIdx, 3).arg(at.customLabel());
            }
        }
    }

    ts << "M  END\n";
    return out;
}

bool MolFileWriter::writeMolFile(const Molecule &mol, const QString &filePath) {
    QFile f(filePath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return false;
    QTextStream out(&f);
    out << writeMolString(mol);
    return true;
}

Molecule MolFileWriter::readMolString(const QString &molContent) {
    QStringList lines = molContent.split('\n');
    Molecule mol;
    if (lines.size() < 4) return mol;

    mol.setName(lines[0].trimmed());

    // Counts line is line 3 (0-indexed)
    QString countsLine = lines[3];
    if (countsLine.length() < 6) return mol;

    int numAtoms = countsLine.mid(0, 3).trimmed().toInt();
    int numBonds = countsLine.mid(3, 3).trimmed().toInt();

    int lineIdx = 4;
    QHash<int, uint64_t> indexToId;

    for (int i = 0; i < numAtoms && lineIdx < lines.size(); ++i, ++lineIdx) {
        QString line = lines[lineIdx];
        if (line.length() < 34) continue;

        double x = line.mid(0, 10).trimmed().toDouble() * 30.0;
        double y = -line.mid(10, 10).trimmed().toDouble() * 30.0;
        double z = line.mid(20, 10).trimmed().toDouble() * 30.0;
        QString sym = line.mid(31, 3).trimmed();

        Atom at(i + 1, sym, QPointF(x, y));
        at.setZ(z);

        if (line.length() >= 39) {
            int chgCode = line.mid(36, 3).trimmed().toInt();
            if (chgCode == 1) at.setFormalCharge(3);
            else if (chgCode == 2) at.setFormalCharge(2);
            else if (chgCode == 3) at.setFormalCharge(1);
            else if (chgCode == 5) at.setFormalCharge(-1);
            else if (chgCode == 6) at.setFormalCharge(-2);
            else if (chgCode == 7) at.setFormalCharge(-3);
        }

        uint64_t id = mol.addAtom(at);
        indexToId[i + 1] = id;
    }

    for (int i = 0; i < numBonds && lineIdx < lines.size(); ++i, ++lineIdx) {
        QString line = lines[lineIdx];
        if (line.length() < 6) continue;

        int i1 = line.mid(0, 3).trimmed().toInt();
        int i2 = line.mid(3, 3).trimmed().toInt();
        int ord = line.length() >= 9 ? line.mid(6, 3).trimmed().toInt() : 1;
        int stereo = line.length() >= 12 ? line.mid(9, 3).trimmed().toInt() : 0;

        if (!indexToId.contains(i1) || !indexToId.contains(i2)) continue;

        BondOrder bo = BondOrder::Single;
        if (ord == 2) bo = BondOrder::Double;
        else if (ord == 3) bo = BondOrder::Triple;
        else if (ord == 4) bo = BondOrder::Aromatic;

        BondStyle bs = BondStyle::Plain;
        if (stereo == 1) bs = BondStyle::Wedge;
        else if (stereo == 6) bs = BondStyle::HashedWedge;
        else if (stereo == 4) bs = BondStyle::Wavy;

        mol.addBond(Bond(i + 1, indexToId[i1], indexToId[i2], bo, bs));
    }

    // Parse alias lines (A  <atom_idx>\n<alias>)
    while (lineIdx < lines.size()) {
        QString line = lines[lineIdx];
        if (line.startsWith("A  ")) {
            int atomIdx = line.mid(3).trimmed().toInt();
            lineIdx++;
            if (lineIdx < lines.size() && indexToId.contains(atomIdx)) {
                QString alias = lines[lineIdx].trimmed();
                Atom *at = mol.atom(indexToId[atomIdx]);
                if (at) {
                    at->setCustomLabel(alias);
                    at->setLabelType(ChemicalAbbreviationManager::instance().classifyLabel(alias));
                    if (at->labelType() != AtomLabelType::Element) {
                        at->setAtomicNumber(0);
                    }
                }
            }
        } else if (line.startsWith("M  END")) {
            break;
        }
        lineIdx++;
    }

    return mol;
}

Molecule MolFileWriter::readMolFile(const QString &filePath) {
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return Molecule();
    QTextStream in(&f);
    return readMolString(in.readAll());
}

} // namespace MolForge
