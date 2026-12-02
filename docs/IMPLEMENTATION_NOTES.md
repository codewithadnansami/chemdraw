# Implementation Notes — MolForge 1.0.0

## Architecture and Data Flow

MolForge 1.0.0 replaces the provisional direct-scene prototype with a typed, layered chemoinformatics architecture:

1. **Model Layer (`src/model`)**:
   - `Atom`: stable 64-bit ID, atomic number, element symbol, 2D coordinates + Z offset, formal charge, isotope, radical type, lone pairs, atom map.
   - `Bond`: stable ID, endpoint atom IDs, bond order (Single, Double, Triple, Quadruple, Aromatic, Dative), bond style (Plain, Wedge Up, Hashed Wedge Down, Dashed, Wavy), stereo flag.
   - `Molecule`: connectivity adjacency graph, implicit hydrogen perception, Hill formula, exact mass, average molecular weight, elemental composition percentage, SSSR ring detection, valence error validation. Moving atoms moves connected bonds dynamically.
   - `Reaction`: reaction arrows (Forward, Equilibrium, Resonance, Retrosynthetic), reactants, products, condition annotations.
   - `GraphicObject`: text annotations, polymer brackets `[-]n`, curved electron-pushing arrows, TLC plate simulation with UV mode, plasmid DNA maps.
   - `Document`: multi-page and styling configuration (ACS 1996, RSC, Nature presets, bond length, line width, font, color modes).

2. **Command Pattern & Undo/Redo (`src/commands`)**:
   - All editing actions are encapsulated into `QUndoCommand` subclasses: `AddAtomCommand`, `MoveAtomsCommand`, `AddBondCommand`, `ChangeBondOrderCommand`, `ChangeAtomElementCommand`, `DeleteSelectionCommand`, `AddMoleculeCommand`, `AddGraphicObjectCommand`.
   - Connected bonds and atoms are captured and restored on undo, preventing orphan bonds or corrupted structures.

3. **Chemoinformatics Engine (`src/chemistry`)**:
   - `ChemistryEngine`: dual-mode backend. Automatically interfaces with RDKit (`RDKit::GraphMol`, `RDKit::SmilesParse`, `RDKit::Depictor`, `RDKit::DGeomHelpers`, `RDKit::SubstructMatch`) when compiled with `MOLFORGE_WITH_RDKIT=ON`, while maintaining full native fallbacks for valence validation, SMILES generation, exact mass calculation, and spring-embedder 2D layout cleanup.
   - `PeriodicTable`: full element database (atomic numbers, masses, covalent radii, CPK colors, valences).

4. **Canvas & Interaction (`src/canvas`)**:
   - `ChemCanvas`: custom vector canvas on `QGraphicsView`.
   - Supports Marquee and Lasso selection, rubberband drawing, live dragging with 8 bounding box scale handles + rotation handle, in-place element hotkeys (`C`, `N`, `O`, `S`, `P`, `F`, `H`, `+`, `-`), angle snapping (15° increments), and grid snapping.

5. **User Interface (`src/ui`)**:
   - `MainWindow`: full application menu bar, main toolbar, Photoshop/ChemDraw-style vertical tool palette on the left, tabbed documents, and collapsible right dock widgets (*Chemical Inspector*, *Structure Validation*, *Chemical Templates*, *TLC Inspector*).
   - Supports instant switching between *Dark Studio* and *Light Paper* themes.

6. **File I/O (`src/io`)**:
   - Native `.molforge` JSON document container.
   - MDL Molfile (V2000) reader and writer.
   - SMILES reader and writer.
   - Vector SVG exporter.
   - High-resolution raster PNG/JPEG exporter.
   - Vector PDF exporter.

7. **Packaging & Release (`scripts`, `dist`)**:
   - macOS: `MolForge.app` bundle and `MolForge-1.0.0-macOS.dmg` disk image.
   - Windows: `scripts/build_windows.bat` with MSVC/MinGW, `windeployqt`, and CPack installer generator.
