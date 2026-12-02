#pragma once

#include "model/Molecule.h"
#include <QString>
#include <QList>
#include <QMap>
#include <cstdint>

namespace MolForge {

enum class ComputationEngineType {
    SIRIUS,       // MS/MS fragmentation trees & formula workflows (Böcker lab)
    RDKit,        // Chemoinformatics, conformers, descriptors & force fields
    NmrShiftDb2,  // HOSE-code empirical & database NMR shift prediction
    Xtb,          // GFN2-xTB semiempirical quantum chemistry (Grimme group)
    Psi4,         // Ab initio DFT, excited states & vibrational spectra (Sherrill group)
    Nwchem        // High-performance ab initio electronic structure & NMR (PNNL)
};

enum class ComputationTask {
    GeometryOptimization,     // Molecular structure relaxation (MMFF94 / GFN2-xTB / DFT)
    VibrationalFrequencies,   // Harmonic normal modes, IR & Raman spectra
    ExcitedStates_UVVis,      // Electronic transitions, UV-Vis absorption (TD-DFT / sTDA)
    NmrShielding,             // Isotropic shielding constants & chemical shifts (HOSE / DFT)
    MsMsFragmentation,        // Fragmentation tree decomposition & formula ranking (SIRIUS)
    MolecularDescriptors,     // 200+ topological, physicochemical & electronic descriptors
    ConformerSearch           // Rotamer ensemble & energy ranking (ETKDGv3 + force field)
};

struct CalculationParameters {
    ComputationEngineType engine{ComputationEngineType::Xtb};
    ComputationTask task{ComputationTask::VibrationalFrequencies};
    QString method{"GFN2-xTB"};         // e.g. B3LYP, PBE0, wB97X-D, HF, MP2, GFN2-xTB, GFN-FF, HOSE, SIRIUS-Tree
    QString basisSet{"6-31G*"};         // e.g. STO-3G, 6-31G*, def2-SVP, def2-TZVP
    int totalCharge{0};
    int multiplicity{1};                // 2S + 1 (1 = singlet, 2 = doublet, 3 = triplet)
    QString solvent{"gas"};             // gas, water, acetonitrile, chloroform, dmso, benzene
    int maxIterations{100};
    double convergenceEnergy{1e-6};     // Hartree
    bool computeRaman{true};
    int excitedStatesCount{5};
    double collisionEnergyEV{20.0};     // for MS/MS (eV)
    QString customDeckText;
    QString customBinaryPath;
};

struct ComputedVibrationalMode {
    int modeIndex{1};
    double frequencyCm1{0.0};           // Harmonic wavenumber (cm^-1)
    double scaledFrequencyCm1{0.0};     // Empirical scaled wavenumber (cm^-1)
    double irIntensityKmPerMol{0.0};    // km/mol
    double ramanActivityA4Amu{0.0};     // Angstrom^4 / amu
    QString symmetry{"A"};              // Point-group irreducible representation
    QString assignment;                 // e.g. "C=O stretch", "Aromatic C-H wag", "O-H stretch"
};

struct ComputedExcitation {
    int stateIndex{1};
    double energyEV{0.0};               // Excitation energy (eV)
    double wavelengthNm{0.0};           // Absorption wavelength (nm)
    double oscillatorStrengthF{0.0};    // Oscillator strength f
    QString transition;                 // e.g. "HOMO -> LUMO (91.4%)"
    QString character;                  // "pi -> pi*", "n -> pi*", "CT"
};

struct ComputedNmrShift {
    uint64_t atomId{0};
    QString element{"1H"};              // "1H" or "13C"
    double isotropicShieldingPpm{0.0};  // Raw quantum shielding constant (sigma)
    double chemicalShiftPpm{0.0};       // TMS-referenced chemical shift (delta = sigma_ref - sigma)
    double confidenceDeltaPpm{0.0};     // Confidence margin / error estimate (+- ppm)
    QString hoseCode;                   // Hierarchical Organization of Spherical Environments code
    QString environment;                // e.g. "Aromatic C-H", "Carbonyl C=O", "Aliphatic CH3"
};

struct ComputedFragment {
    double mz{0.0};
    double relativeIntensity{100.0};    // %
    QString formula;                    // e.g. "[C7H5O2]+"
    QString neutralLoss;                // e.g. "-H2O (-18.01 Da)"
    int treeDepth{1};
    double siriusScore{0.0};
};

struct ResidualPair {
    QString label;
    double predicted{0.0};
    double experimental{0.0};
    double delta{0.0};                  // predicted - experimental
    QString unit;                       // "ppm", "cm^-1", "nm", "m/z"
};

struct DatasetValidationResult {
    bool hasBenchmark{false};
    QString referenceDatasetName;       // e.g. "NIST Chemistry WebBook", "SDBS Database", "nmrshiftdb2 Open Archive", "MassBank"
    QString recordId;                   // e.g. "NIST-SRD-69", "SDBS-1234", "nmrshiftdb2-4001"
    QString technique;                  // "Infrared", "UV-Vis", "1H-NMR", "13C-NMR", "MS/MS"
    double pearsonCorrelationR{0.0};    // Pearson r correlation
    double rmsd{0.0};                   // Root Mean Square Deviation
    double mae{0.0};                    // Mean Absolute Error
    double recommendedScalingFactor{1.0}; // e.g. 0.9614 for B3LYP/6-31G*
    QString scientificVerdict;          // Detailed explanation of agreement and physical deviations
    QList<ResidualPair> residuals;      // Peak-by-peak comparison
};

struct CalculationResult {
    bool success{false};
    bool wasSimulatedFallback{false};   // True if run via in silico simulation because binary was absent
    bool isExperimentalMeasurement{false}; // STRICT SCIENTIFIC DISTINCTION: MUST ALWAYS BE FALSE
    ComputationEngineType engine{ComputationEngineType::Xtb};
    ComputationTask task{ComputationTask::VibrationalFrequencies};
    QString executionLog;
    QString generatedInputDeck;
    double elapsedSeconds{0.0};
    
    // Electronic & Thermodynamic Summary
    double totalEnergyHartree{0.0};
    double dipoleMomentDebye{0.0};
    double zeroPointEnergyKcalMol{0.0};
    double homoEnergyEV{0.0};
    double lumoEnergyEV{0.0};
    double homoLumoGapEV{0.0};

    // Output Structures & Spectra
    Molecule optimizedMolecule;
    QList<ComputedVibrationalMode> vibrationalModes;
    QList<ComputedExcitation> excitations;
    QList<ComputedNmrShift> nmrShifts;
    QList<ComputedFragment> msmsFragments;
    QMap<QString, double> molecularDescriptors;

    // Benchmark Validation
    DatasetValidationResult validation;
};

} // namespace MolForge
