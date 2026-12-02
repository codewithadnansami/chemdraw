#include "chemistry/IupacNaming.h"
#include "chemistry/ChemistryEngine.h"
#include "chemistry/OpsinBridge.h"
#include "databases/DatabaseRegistry.h"
#include <QQueue>
#include <QRegularExpression>
#include <QSet>

namespace MolForge {

bool IupacNaming::structureToName(const Molecule &mol, QString &outIupacName, QString &outStatus) {
    outIupacName.clear();
    if (mol.atoms().isEmpty()) {
        outStatus = "Empty structure";
        return false;
    }

    auto &engine = ChemistryEngine::instance();
    const QString smiles = engine.toSMILES(mol);
    const QString inchiKey = engine.toInChIKey(mol);
    if (smiles.isEmpty() || inchiKey.isEmpty()) {
        outStatus = "Could not validate a molecular representation for this structure";
        return false;
    }

    const auto pubchem = DatabaseRegistry::instance().connector("PubChem");
    if (!pubchem) {
        outStatus = "PubChem is unavailable and no local systematic-name generator is configured";
        return false;
    }

    auto findExactRecord = [&](const QList<ChemicalRecord> &records) {
        for (const auto &record : records) {
            if (record.sourceDatabase != "PubChem" || record.systematicName.trimmed().isEmpty()) continue;
            if (!record.inchiKey.isEmpty() && record.inchiKey.compare(inchiKey, Qt::CaseInsensitive) != 0) continue;

            const Molecule candidate = engine.fromSMILES(record.smiles);
            const QString candidateKey = engine.toInChIKey(candidate);
            if (!candidateKey.isEmpty() && inchiKey == candidateKey) {
                outIupacName = record.systematicName.trimmed();
                return true;
            }
        }
        return false;
    };

    const auto keyRecords = pubchem->searchSync(DatabaseQueryType::InChI, inchiKey, 1, 5000);
    if (findExactRecord(keyRecords)) {
        outStatus = "Name verified against the exact PubChem InChIKey record";
        return true;
    }

    const auto structureRecords = pubchem->searchSync(DatabaseQueryType::ExactStructure, smiles, 1, 5000);
    if (findExactRecord(structureRecords)) {
        outStatus = "Name verified against the exact PubChem structure record";
        return true;
    }

    outStatus = "No exact PubChem name was available for this structure. No name was guessed.";
    return false;
}

bool IupacNaming::nameToStructure(const QString &name, Molecule &outMol, QString &outError) {
    QString q = name.trimmed();
    if (q.isEmpty()) {
        outError = "Empty chemical name provided";
        return false;
    }

    auto &engine = ChemistryEngine::instance();
    const auto pubchem = DatabaseRegistry::instance().connector("PubChem");
    if (pubchem) {
        QList<DatabaseQueryType> queryTypes = {DatabaseQueryType::CommonName};
        static const QRegularExpression casPattern(R"(^\d{2,7}-\d{2}-\d$)");
        if (casPattern.match(q).hasMatch()) {
            queryTypes.append(DatabaseQueryType::CasNumber);
        }
        for (DatabaseQueryType type : queryTypes) {
            const auto records = pubchem->searchSync(type, q, 1, 3000);
            QMap<QString, Molecule> verifiedCandidates;
            for (const auto &record : records) {
                if (record.sourceDatabase != "PubChem" || record.smiles.trimmed().isEmpty()) continue;
                Molecule candidate = engine.fromSMILES(record.smiles);
                const QString candidateKey = engine.toInChIKey(candidate);
                if (candidate.isEmpty() || candidateKey.isEmpty()) continue;
                verifiedCandidates.insert(candidateKey, std::move(candidate));
            }
            if (verifiedCandidates.size() == 1) {
                outMol = verifiedCandidates.first();
                outMol.setName(q);
                outError = "Structure resolved by PubChem and validated with RDKit";
                return true;
            }
        }
    }

    static const QRegularExpression zincIdPattern(
        R"(^ZINC\d{6,}$)", QRegularExpression::CaseInsensitiveOption);
    if (zincIdPattern.match(q).hasMatch()) {
        const auto zinc = DatabaseRegistry::instance().connector("ZINC");
        if (zinc) {
            const auto records = zinc->searchSync(DatabaseQueryType::ZincId, q, 1);
            for (const auto &record : records) {
                if (record.sourceDatabase != "ZINC"
                    || record.recordId.compare(q, Qt::CaseInsensitive) != 0
                    || record.smiles.trimmed().isEmpty()) continue;
                Molecule candidate = engine.fromSMILES(record.smiles);
                if (candidate.isEmpty() || engine.toInChIKey(candidate).isEmpty()) continue;
                candidate.setName(q);
                outMol = std::move(candidate);
                outError = "Structure resolved from a ZINC catalog record and validated with RDKit";
                return true;
            }
        }
    }

    QString smiles;
    QString opsinError;
    if (OpsinBridge::instance().nameToSmiles(q, smiles, opsinError)) {
        Molecule candidate = engine.fromSMILES(smiles);
        if (!candidate.isEmpty() && !engine.toInChIKey(candidate).isEmpty()) {
            candidate.setName(q);
            outMol = std::move(candidate);
            outError = "Structure parsed by OPSIN and validated with RDKit";
            return true;
        }
    }

    outMol = Molecule();
    outError = "No validated PubChem or OPSIN structure was found for '" + q + "'. No structure was guessed.";
    return false;
}

QMap<uint64_t, int> IupacNaming::computeIupacAtomNumbering(const Molecule &mol) {
    QMap<uint64_t, int> numbering;
    if (mol.atomCount() == 0) return numbering;

    // BFS ordering starting from highest-seniority atom (Heteroatom or Terminal Functional group)
    uint64_t rootId = mol.atoms().first().id();
    for (const auto &at : mol.atoms()) {
        if (at.element() == "O" || at.element() == "N" || at.element() == "S") {
            rootId = at.id();
            break;
        }
    }

    QQueue<uint64_t> queue;
    QSet<uint64_t> visited;

    queue.enqueue(rootId);
    visited.insert(rootId);

    int idx = 1;
    while (!queue.isEmpty()) {
        uint64_t curr = queue.dequeue();
        numbering[curr] = idx++;

        for (uint64_t neighbor : mol.neighborAtoms(curr)) {
            if (!visited.contains(neighbor)) {
                visited.insert(neighbor);
                queue.enqueue(neighbor);
            }
        }
    }

    // Handle any disconnected components
    for (const auto &at : mol.atoms()) {
        if (!numbering.contains(at.id())) {
            numbering[at.id()] = idx++;
        }
    }

    return numbering;
}

QString IupacNaming::generateStructureCaption(const Molecule &mol) {
    QString name;
    QString status;
    structureToName(mol, name, status);
    if (name.isEmpty()) name = mol.name();
    if (name.isEmpty()) name = "Structure";

    return QString("%1\nFormula: %2 | MW: %3 g/mol")
        .arg(name)
        .arg(mol.formula())
        .arg(mol.molecularWeight(), 0, 'f', 2);
}

} // namespace MolForge
