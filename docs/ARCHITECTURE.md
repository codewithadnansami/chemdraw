# MolForge architecture

## Product direction

Native desktop software for Windows and macOS, with a document-centric scientific drawing workspace. The supplied ChemDraw User Guide is the functional reference. The manual describes ordinary molecular drawing, ring and bond palettes, reaction schemes, query properties, labels, document/page setup, analysis, stereochemistry, biological drawing, HELM monomers, plasmid maps, TLC, and 3D structure workflows. Feature availability in the reference product varies by edition; MolForge will define its own release tiers and must not imply compatibility where it has not been implemented.

## Layered architecture

```text
┌───────────────────────────────────────────────────────────────┐
│ Presentation: Qt MainWindow, menus, dock panels, tool palettes│
├───────────────────────────────────────────────────────────────┤
│ Interaction: tools, selection, snapping, gestures, shortcuts   │
├───────────────────────────────────────────────────────────────┤
│ Document model: pages, layers, objects, styles, metadata       │
├───────────────────────────┬───────────────────────────────────┤
│ Chemistry graph           │ Graphics/annotation objects      │
│ atoms, bonds, stereo,      │ text, arrows, shapes, brackets,   │
│ charges, isotopes, queries │ TLC plates, plasmid/sequence data │
├───────────────────────────┴───────────────────────────────────┤
│ Chemistry services: RDKit adapter, validation, layout,         │
│ formula/mass, SMILES/InChI, 2D/3D, reactions, search            │
├───────────────────────────────────────────────────────────────┤
│ Persistence: versioned native document, CDXML/MOL/SDF/RXN      │
│ import/export, PDF/SVG/PNG, autosave, print                     │
└───────────────────────────────────────────────────────────────┘
```

## Key design decisions

1. **Native UI:** Qt 6 Widgets and Graphics View for a conventional desktop application. No browser runtime.
2. **Document model independent of UI:** graphics items are a view, not the authoritative chemistry data. Replace the prototype's direct scene-item storage with typed model entities before implementing chemistry operations.
3. **Chemistry graph:** stable IDs for atoms and bonds; atom fields include element, isotope, formal charge, radical, atom map, query constraints, and coordinates. Bond fields include endpoints, order, aromaticity, stereo, direction, and query constraints.
4. **Undo/redo:** command pattern over document transactions; every user-visible edit is reversible.
5. **File format:** versioned native JSON/ZIP container initially; later implement CDXML and common chemical formats through tested adapters. Never label a format compatible until round-trip tests pass.
6. **Cross-platform:** keep platform-specific code behind adapters; test Windows and macOS builds in CI.
7. **Chemistry library:** RDKit adapter behind an interface so it can be replaced or supplemented. Verify licensing and package availability before shipping.

## Core domain entities

- `Document`: metadata, pages, preferences, objects, styles, units.
- `Page`: dimensions, margins, headers/footers, drawing objects.
- `Atom`: element, isotope, charge, radical, label mode, 2D/3D position.
- `Bond`: atom IDs, order, aromaticity, stereo, display style.
- `Reaction`: reactant/product/agent roles, arrows, mapping and annotations.
- `GraphicObject`: text, arrow, line, curve, bracket, table, TLC plate, plasmid map.
- `Sequence`: polymer type and monomer references; HELM serialization adapter.
- `StyleSheet`: fonts, bond length, line width, colors, atom label conventions.

## Suggested module layout for the next iteration

```text
src/
  app/                 application startup and services
  ui/                  windows, dock panels, menus, toolbars
  canvas/              rendering, hit-testing, gestures
  model/               document, page, atom, bond, reaction
  commands/            undoable edits
  chemistry/           RDKit adapter, validation, descriptors
  io/                  native, CDXML, MOL/SDF/RXN, SVG/PDF
  biology/             plasmid maps, sequences, monomers
  analysis/            formula, exact mass, MW, elemental analysis
  tests/               unit, integration, file round-trip, UI tests
```

## Manual-derived functional domains

- Drawing: atom labels, bond orders and styles, rings, chains, selection, labels, groups, arrows, shapes, text.
- Structure: cleanup, check structure, atom/bond properties, stereochemistry, numbering, query features.
- Reactions: arrows, reaction schemes, reaction numbering, synthesis/retrosynthesis and fragmentation.
- Analysis: formula, exact mass, molecular weight, m/z and elemental analysis.
- Biology: BioDraw objects, plasmid maps, HELM monomer sequences and monomer libraries.
- Laboratory/3D: TLC plate drawing and 3D cleanup/perspective.
- Documents: pages/posters, page setup, comments/properties, preferences, hotkeys, import/export, clipboard and printing.

## Quality and correctness

Chemistry operations must be validated against known reference structures and independent toolkit outputs. Include edge cases for aromaticity, isotopes, charges, radicals, valence exceptions, stereochemistry, disconnected components, query atoms/bonds, and reaction mapping. A drawing that merely looks correct is not proof of chemically correct data.
