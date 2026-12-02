#pragma once

#include "model/Molecule.h"
#include "spectroscopy/SpectrumData.h"

namespace MolForge {

class SpectrumPredictor {
public:
    // 1H-NMR (Proton) prediction
    static SpectrumData predictProtonNmr(const Molecule &mol, double freqMHz = 400.0);

    // 13C-NMR (Carbon-13) prediction
    static SpectrumData predictCarbon13Nmr(const Molecule &mol);

    // 2D NMR prediction (COSY, HSQC, HMBC, NOESY)
    static SpectrumData predict2DNmr(const Molecule &mol, TwoDNmrType twoDType = TwoDNmrType::COSY);

    // Electron Ionization Mass Spectrometry (EI-MS)
    static SpectrumData predictMassSpec(const Molecule &mol);

    // Tandem Mass Spectrometry (MS/MS with Fragmentation Trees & Candidate Ranking)
    static SpectrumData predictTandemMS(const Molecule &mol, double collisionEnergyEV = 30.0);

    // Infrared (FTIR) vibrational spectrum prediction
    static SpectrumData predictInfrared(const Molecule &mol);

    // Raman vibrational spectrum prediction
    static SpectrumData predictRaman(const Molecule &mol);

    // UV-Visible absorption spectrum prediction (Woodward-Fieser)
    static SpectrumData predictUvVis(const Molecule &mol);

    // Electron Spin Resonance (ESR / EPR) prediction
    static SpectrumData predictEsr(const Molecule &mol, double microwaveFreqGHz = 9.5);

private:
    static void generateLorentzianCurve(SpectrumData &spec, double startX, double endX, double step, double fwhm, bool invertedY = false);
    static void generateEsrDerivativeCurve(SpectrumData &spec, double centerFieldG, double linewidthG, const QList<double> &lineOffsetsG);
};

} // namespace MolForge
