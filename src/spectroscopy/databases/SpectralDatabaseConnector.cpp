#include "spectroscopy/databases/SpectralDatabaseConnector.h"
#include "chemistry/ChemistryEngine.h"
#include "spectroscopy/SpectralSimilarityEngine.h"

namespace MolForge {

QList<SpectralRecord> SpectralDatabaseConnector::searchByStructure(const Molecule &mol, SpectrumType type) {
    QString inchiKey = ChemistryEngine::instance().toInChIKey(mol);
    if (!inchiKey.isEmpty()) {
        auto results = searchByInChIKey(inchiKey, type);
        if (!results.isEmpty()) return results;
    }
    QString formula = mol.formula();
    if (!formula.isEmpty()) {
        return searchByFormula(formula, type);
    }
    return {};
}

QList<SpectralRecord> SpectralDatabaseConnector::searchSimilar(const SpectrumData &querySpec, double minScore) {
    // Default implementation can search by formula or name and filter by similarity score
    QList<SpectralRecord> matches;
    if (!querySpec.formula.isEmpty()) {
        auto candidates = searchByFormula(querySpec.formula, querySpec.type);
        for (auto &rec : candidates) {
            double score = SpectralSimilarityEngine::computeSimilarity(querySpec, rec.spectrum);
            if (score >= minScore) {
                rec.matchScore = score;
                matches.append(rec);
            }
        }
    }
    return matches;
}

} // namespace MolForge
