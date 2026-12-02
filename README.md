# MolForge — Chemical Drawing Studio

**MolForge** is a native, professional desktop chemical drawing and chemoinformatics studio built for macOS and Windows 10/11. It blends the chemical intelligence and scientific workflow of ChemDraw with the refined visual design, responsiveness, and interaction quality of Adobe Photoshop.

MolForge is built entirely in **C++20** and **Qt 6 Widgets / Graphics View Framework** — with zero web runtimes, zero Electron, and zero simulated HTML wrappers.

---

## Key Features

### 1. Professional Desktop Workspace
- **Menu Bar**: Complete File, Edit, View, Insert, Object, Structure, Analysis, Window, and Help menus.
- **Vertical Tool Palette**: Segmented tool categories inspired by creative software and scientific drawing palettes:
  - **Selection**: Rectangular Marquee, Lasso freehand selection, Object Eraser.
  - **Bonds**: Single, Double, Triple, Aromatic, Wedged (Stereo Up), Hashed Wedged (Stereo Down), Dashed, Wavy.
  - **Rings**: Cyclopropane (3), Cyclobutane (4), Cyclopentane (5), Cyclohexane (6), Cycloheptane (7), Cyclooctane (8), Benzene, Cyclohexane Chair conformation.
  - **Chain Tool**: Interactive acyclic carbon chain generator with automatic zig-zag layout.
  - **Atom & Charges**: Atom placement with element selector, formal charges (`+`, `-`, `2+`, `2-`), radicals (`•`), and lone pairs (`:`).
  - **Reactions & Mechanisms**: Forward arrows, equilibrium harpoons, resonance arrows, retrosynthetic arrows, and curved electron-pushing arrows.
  - **Annotations & Biology**: Polymer brackets `[-]n`, charge brackets, TLC plates, Plasmid DNA maps, and text annotations.
- **Dockable Inspector Panels (Right)**:
  - *Chemical Inspector*: Live Hill molecular formula, molecular weight (MW), exact monoisotopic mass, canonical SMILES, selection statistics.
  - *Structure Validation*: Real-time valence violation detector, octet warnings, and quick SMILES structure loader.
  - *Chemical Templates*: Quick-insert library including amino acids (Alanine, Cysteine, Phenylalanine, Tyrosine), heterocycles (Pyridine, Furan, Thiophene, Pyrrole, Indole, Naphthalene), and protecting groups (Boc, Fmoc).
  - *TLC Inspector*: Interactive thin-layer chromatography simulation with customizable lane counts, Rf values, spot dimensions, and UV lamp (254 nm) fluorescent mode.
- **Document Tabs**: Multi-document tabbed interface with dirty indicators (`*`), tab switching, and per-tab undo/redo history.
- **Themes**: Switch between *Dark Studio (Photoshop charcoal)* and *Light Paper (Publication white)* themes.
- **Canvas Navigation**: Smooth mouse-wheel zooming (25% to 800%), spacebar or middle-mouse panning, and zoom-to-fit (`Ctrl+0`).

### 2. Molecular Graph Model & Chemical Intelligence
- **Data Model**: True molecular connectivity graph (`Molecule`, `Atom`, `Bond`, `Reaction`, `GraphicObject`) with stable 64-bit object IDs. Moving atoms automatically preserves and updates attached bond geometry in real time.
- **RDKit Integration**: Optional and seamless integration with the RDKit C++ chemoinformatics engine (`GraphMol`, `Depictor`, `SmilesParse`, `DistGeomHelpers`, `SubstructMatch`).
- **Native Chemoinformatics Engine**: Built-in native algorithms for valence checking, Hill formula parsing, isotopic mass calculations, elemental mass percentages, SMILES generation/parsing, and spring-embedder force-directed 2D structure cleanup.
- **In-Place Hotkeys**: Hover over any atom on the canvas and press an element key (`C`, `N`, `O`, `S`, `P`, `F`, `H`) or charge key (`+`, `-`) to instantly convert it. Hover over bonds to cycle orders (`1`, `2`, `3`).

### 3. Selection & Transformation
- Single-click, rectangular marquee, and lasso polygon selection.
- Move, rotate (`90° CW`, `90° CCW`, `180°`), flip horizontally, flip vertically.
- Alignment tools (Left, Center, Right, Top, Middle, Bottom).
- Distribution tools (Horizontally, Vertically).
- Duplicate (`Ctrl+D`), Copy (`Ctrl+C`), Cut (`Ctrl+X`), Paste (`Ctrl+V`), and Delete (`Del`/`Backspace`).
- Full Undo/Redo (`Ctrl+Z` / `Ctrl+Y`) backed by `QUndoStack` for every single editing action.

### 4. Scientific Tools & Dialogs
- **Interactive Periodic Table**: Visual table of the elements with atomic numbers, masses, covalent radii, CPK color coding, and one-click selection.
- **3D Conformer Visualizer**: Interactive 3D molecular viewer with real-time mouse pitch/yaw rotation, zoom, depth-sorting, and rendering modes (*Ball and Stick*, *Space-Filling*, *Wireframe*).
- **Chemical Structure Analysis**: Dedicated dialog computing exact mass, MW, m/z (`[M+H]+`), and elemental composition % table, with one-click clipboard export.
- **TLC Simulation**: Thin-layer chromatography plate object with origin lines, solvent front lines, customizable Rf spots, and UV fluorescent visualization.
- **Plasmid DNA Maps**: Circular plasmid object with circular coordinates, promoter/CDS/origin feature arcs, and restriction enzyme cut sites.

### 5. Document & File Management
- **Native MolForge Format**: Versioned JSON container (`.molforge`, `.mfd`) preserving all molecules, reactions, TLC plates, plasmids, annotations, styles, and page setups.
- **MDL Molfile (V2000)**: Full read and write support for standard `.mol` chemical structure files.
- **SMILES**: Direct import and export of SMILES strings.
- **Vector SVG Export**: Scalable vector graphics export (`.svg`) for scientific publication figures.
- **High-Resolution Raster Export**: PNG and JPEG export with customizable resolution scaling (e.g. 300+ DPI).
- **PDF Export**: Publication-ready vector PDF document export.

---

## Architecture

The codebase is organized into modular layers:

```text
src/
├── model/        # Typed chemical graph: Atom, Bond, Molecule, Reaction, GraphicObject, Document
├── chemistry/    # PeriodicTable, ChemistryEngine (RDKit adapter + native fallbacks)
├── commands/     # QUndoStack command pattern: AddAtom, MoveAtoms, AddBond, DeleteSelection, etc.
├── canvas/       # ChemCanvas: vector rendering, snapping, hit-testing, marquee, lasso, interactive previews
├── ui/           # MainWindow, menus, toolbars, vertical palettes, dock widgets, stylesheets
├── dialogs/      # PeriodicTableDialog, AnalysisDialog, Conformer3DDialog, PreferencesDialog
├── io/           # MolFileWriter (V2000), SvgExporter, ImageExporter (PNG/PDF)
└── main.cpp      # Application entry point with CLI options
tests/            # Automated chemical test suite
scripts/          # Build and packaging scripts for macOS and Windows
```

---

## Building and Installation

### Prerequisites
- CMake 3.21+
- C++20 compatible compiler (Clang 15+, GCC 12+, MSVC 2022)
- Qt 6.5+ (Widgets, Gui, Svg)
- *(Optional)* RDKit C++ libraries

### macOS Build

```bash
# 1. Install prerequisites via Homebrew
brew install cmake qtbase qtsvg rdkit

# 2. Build MolForge
cmake -B build \
    -DCMAKE_PREFIX_PATH="/opt/homebrew/opt/qtbase;/opt/homebrew/opt/qtsvg;/opt/homebrew/opt/rdkit" \
    -DMOLFORGE_WITH_RDKIT=ON

cmake --build build -j$(sysctl -n hw.ncpu)

# 3. Run automated tests
ctest --test-dir build --output-on-failure

# 4. Launch MolForge
./build/MolForge.app/Contents/MacOS/MolForge

# 5. Create macOS DMG package
./scripts/build_macos.sh
```

### Windows Build (Windows 10 & 11)

```cmd
:: 1. Open Visual Studio 2022 Command Prompt (x64)
:: 2. Run the Windows build script
scripts\build_windows.bat
```

Or configure manually via CMake:
```cmd
cmake -B build -DCMAKE_BUILD_TYPE=Release -DMOLFORGE_WITH_RDKIT=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cpack -C Release
```

---

## Verification & Test Suite

MolForge includes an automated chemical test suite (`molforge_tests`) verifying:
1. **Periodic Table**: Element properties, atomic masses, covalent radii, and CPK colors.
2. **Molecular Graph**: Valence counts, implicit hydrogen calculation, molecular formula (Hill system), and molecular weight.
3. **Aromatic Rings**: SSSR ring perception and aromatic benzene calculations.
4. **Valence Validation**: Detection of hypervalent atoms (e.g. pentavalent carbon).
5. **MDL Molfile V2000**: Complete write and read round-trip verification.
6. **Document Serialization**: Document, reactions, TLC plates, and graphic objects serialization to JSON.
7. **2D Structure Cleanup**: Coordinate generation and steric clash avoidance.

Run tests anytime with:
```bash
./build/molforge_tests
```

---

## License

MolForge is distributed under an open scientific software license. RDKit and Qt dependencies remain subject to their respective open-source licenses.
