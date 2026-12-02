# MolForge Roadmap & Milestone Progress

## Milestone 0 — Native Shell & Workspace Architecture [COMPLETE]
- [x] Qt 6 C++20 desktop shell
- [x] Document-centric architecture with typed model entities
- [x] Full Menu Bar (File, Edit, View, Insert, Object, Structure, Analysis, Window, Help)
- [x] Vertical multi-category tool palette
- [x] Right dockable inspector panels (Properties, Validation, Templates, TLC)
- [x] Tabbed multi-document interface with dirty indicators
- [x] Dark Studio and Light Paper themes

## Milestone 1 — Canvas, Navigation & Selection Core [COMPLETE]
- [x] Infinite/paginated vector canvas with A4/Letter bounds
- [x] Smooth mouse-wheel zoom (20% to 800%) and pan (spacebar/middle-click)
- [x] Rectangular Marquee and Lasso freehand selection
- [x] Selection bounding box with 8 scale handles + rotation handle
- [x] Multi-selection, Move, Rotate (90° CW/CCW, 180°), Scale, Flip H/V
- [x] Align (Left, Center, Right, Top, Middle, Bottom) and Distribute (H/V)
- [x] Clipboard cut, copy, paste, duplicate (`Ctrl+D`), and delete
- [x] Snapping: Angle snapping (15° standard increments), Grid snapping, and Atom snapping
- [x] Full `QUndoStack` command pattern for every operation

## Milestone 2 — Chemical Graph Model & Editing [COMPLETE]
- [x] Graph model: `Atom`, `Bond`, `Molecule`, `Reaction`, `GraphicObject`, `Document`
- [x] Stable 64-bit object IDs; moving atoms updates attached bond geometry automatically
- [x] Atoms: standard elements, formal charges, isotopes, radicals, lone pairs, CPK colors
- [x] Bonds: Single, Double, Triple, Aromatic, Wedged (Stereo Up), Hashed Wedged (Stereo Down), Dashed, Wavy
- [x] In-place atom hotkeys (`C`, `N`, `O`, `S`, `P`, `F`, `H`, `+`, `-`) and bond order hotkeys (`1`, `2`, `3`)
- [x] Acyclic carbon chain tool with dynamic zig-zag layout
- [x] Ring stamps: 3-member, 4-member, 5-member, 6-member, 7-member, 8-member, Benzene, Chair conformation

## Milestone 3 — Chemical Intelligence & RDKit Integration [COMPLETE]
- [x] Real-time valence validation and hypervalent error detection
- [x] Hill formula generation (e.g. `C2H6O`, `C6H6`)
- [x] Average molecular weight (MW) and exact monoisotopic mass calculations
- [x] Elemental composition mass percentage calculation
- [x] RDKit C++ API integration (`GraphMol`, `Depictor`, `SmilesParse`, `DistGeomHelpers`, `SubstructMatch`)
- [x] Native fallback engine for environments without RDKit
- [x] Canonical SMILES generation and SMILES structure import
- [x] 2D Structure Cleanup (spring-embedder layout & coordinate normalization)

## Milestone 4 — Reactions, Annotations & Scientific Modules [COMPLETE]
- [x] Reaction arrows: Normal (`-->`), Equilibrium (`⇌`), Resonance (`↔`), Retrosynthetic (`==>`)
- [x] Reaction conditions text (above and below arrow)
- [x] Curved electron-pushing mechanism arrows with cubic Bézier geometry
- [x] Polymer brackets `[-]n` and charge brackets
- [x] Interactive TLC plate simulation with lane customization, Rf spots, and 254 nm UV fluorescent mode
- [x] Plasmid DNA map generator with circular coordinates, feature arcs, and restriction enzyme sites
- [x] 3D Molecular Conformer viewer with interactive pitch/yaw mouse rotation, zoom, depth sorting, and Ball & Stick / Space-Filling / Wireframe modes
- [x] Interactive Periodic Table dialog with atomic data and CPK element coloring

## Milestone 5 — File Formats, I/O & Printing [COMPLETE]
- [x] Native MolForge format (`.molforge`, `.mfd`) versioned JSON container
- [x] MDL Molfile (V2000) export and import (`.mol`)
- [x] Vector SVG export (`.svg`) for publication figures
- [x] High-resolution raster export (PNG / JPEG at 300+ DPI)
- [x] Vector PDF document export (`.pdf`)

## Milestone 6 — Testing & Packaging [COMPLETE]
- [x] Automated chemical test suite (`molforge_tests`) verifying periodic table, valences, rings, formulas, MDL round-trip, and 2D cleanup
- [x] CTest integration (100% passing)
- [x] macOS application bundle (`MolForge.app`) and DMG package generation (`scripts/build_macos.sh`)
- [x] Windows MSVC / MinGW build and packaging script (`scripts/build_windows.bat`)
