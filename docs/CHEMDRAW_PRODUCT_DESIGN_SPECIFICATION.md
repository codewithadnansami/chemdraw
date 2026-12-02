# MolForge: Professional ChemDraw-Style Product Design Specification & Architecture Directive

**Document Version:** 1.0.0  
**Status:** Architecture Specification & Interface Audit (Design Phase)  
**Target Milestone:** MolForge Phase 3 — Professional Chemical Drawing Studio  
**Reference Benchmark:** PerkinElmer ChemDraw Professional / Signals ChemDraw  

---

## Executive Summary & Design Philosophy

MolForge is being engineered into an authentic, production-grade chemical drawing application whose visual hierarchy, interaction ergonomics, discoverability, keyboard workflows, and document presentation adhere strictly to the desktop standard set by ChemDraw.

The primary design principle is **Canvas and Chemical Primacy**:
1. The canvas is not a generic CAD viewport; it is a live chemical document that enforces chemical semantics, valences, stereochemistry, and standard publication aesthetics (such as ACS Document 1996 standards).
2. Chemical drawing interactions must operate with near-zero latency, offering muscle-memory compatibility with ChemDraw keyboard hotkeys (e.g., hovering an atom and pressing `c`, `n`, `o`, `s`, `p`, `f`, `cl`, `br`, `i`, `1`, `2`, `3`, `w`, `h`).
3. Toolbars, palettes, and utility panels must be structured hierarchically. Specialist studios (such as NMR/MS Spectroscopy, Quantum Mechanics, or TLC) must remain accessible without cluttering the core chemical authoring workspace.

---

## Section 1: Current Interface Audit

A comprehensive inspection of `src/ui/MainWindow.cpp`, `src/canvas/ChemCanvas.cpp`, and related dialogs reveals the current baseline capabilities and architectural footprint:

### 1.1 Existing Toolbars (8 Toolbars + Header Bar)
- **HeaderBar (`setupHeaderBar`):** Houses the Studio Switcher (`Drawing`, `Spectroscopy`, `Database`, `Computation`) and the Omnibar chemical quick-search field.
- **GeneralToolBar (`setupGeneralToolBar`):** Standard document commands (`New`, `Open`, `Save`, `Print/PDF`, `Help`, `Undo`, `Redo`, `Cut`, `Copy`, `Paste`).
- **MagnificationToolBar (`setupMagnificationToolBar`):** Preset zoom combo (`12%` to `400%`, `Actual Size`, `Fit`) plus discrete `Zoom In` and `Zoom Out` buttons.
- **StyleToolBar (`setupStyleToolBar`):** Typography controls (Font Family combo, Font Size combo, text alignment, `Bold`, `Italic`, `Underline`, `Formula Subscript`, `Subscript`, `Superscript`, and Color Swatch dialog picker).
- **ObjectToolBar (`setupObjectToolBar`):** Object geometric layout (`Align Left/CenterH/Right/Top/MiddleV/Bottom`, `Distribute H/V`, `Flip H/V`, `Rotate 90°`, `Group`, `Ungroup`).
- **StructureToolBar (`setupStructureToolBar`):** High-level cheminformatics actions (`Clean 2D`, `Check Structure`, `3D Conformer`, `Name-to-Structure`, `Structure-to-Name`).
- **BioDrawToolBar (`setupBioDrawToolBar`):** Glassware templates (`Flask`, `Beaker`, `Condenser`) and biological shapes (`Cell`, `Membrane`, `DNA Helix`, `Plasmid`, `Antibody`, `Receptor`).
- **BiopolymerToolBar (`setupBiopolymerToolBar`):** Sequence tools (`AA`, `DNA`, `RNA`) and 10 quick-stamp amino acid residues (`Ala`, `Cys`, `Asp`, `Glu`, etc.).
- **MainToolsPalette (`setupMainToolsPalette`):** Left-docked vertical toolbar with an 18-row × 2-column grid (36 buttons) hosting tool selectors and expandable tear-off flyout palettes, plus a bottom quick-element combo.

### 1.2 Existing Tear-Off / Flyout Palettes
- **Bonds Palette (19 variants):** Single, Double, Double Centered, Double Ring, Triple, Quadruple, Dashed, Hashed, Wedge Up, Hashed Wedge Down, Hollow Wedge, Wavy, Bold, Dative, Double Either, and Query bonds.
- **Reaction Arrows Palette (9 variants):** Solid forward, Equilibrium, Resonance, Retrosynthetic, Reversible, Crossed (No Reaction), Curved 2-electron full barb, Fishhook 1-electron, Arc.
- **Drawing Elements & Shapes Palette (11 variants):** Line, Pen, Rectangle, Rounded Rectangle, Ellipse, Arc, Square Brackets, Round Brackets, Curly Braces, Polymer Brackets, Transition State.
- **Rings & Chains Palette (11 variants):** Cyclopropane, Cyclobutane, Cyclopentane, Cyclohexane, Cycloheptane, Cyclooctane, Cyclopentadiene, Benzene, Chair 1, Chair 2, Acyclic Chain.
- **Selection Tools Palette (4 variants):** Lasso, Marquee, Polygonal Lasso, Structure Perspective.
- **Chemical Symbols Palette (6 variants):** Circle Plus, Circle Minus, Radical Dot, Lone Pair, Radical Cation, Radical Anion.
- **Biological Tools Palette (12 variants):** Monomer sequences, Plasmid map, Glassware, Membranes, Antibodies.

### 1.3 Existing Dockable Utility Panels (8 Docks)
1. **Chemical Properties Window:** 15 calculated physical-chemical parameters (Boiling Point, LogP, tPSA, pKa, etc.) with `Paste` onto canvas and `Report` dialog.
2. **Analysis Window:** Formula, Exact Mass, Molecular Weight, m/z, Elemental Analysis, decimal precision spinbox, and `Paste` to canvas.
3. **Info Window:** Real-time mouse coordinates (X, Y, ΔX, ΔY), selection bounding box dimensions (X, Y, W, H), and tracking polar measurements (Angle, Distance).
4. **Periodic Table of the Elements Window:** Full 18-column interactive periodic table with CPK/chemical group coloring, element information header, and direct canvas element binding.
5. **Character Map Window:** Greek and mathematical symbols.
6. **Validation & Chemical Warnings Dock:** Real-time chemical valence warning list.
7. **Chemical Templates Dock:** Categorized structure templates.
8. **TLC Chromatography Inspector Dock:** Thin-layer chromatography plate simulation.

### 1.4 Existing Menu Structure
11 top-level menus: `File`, `Edit`, `View`, `Object`, `Structure`, `Text`, `Curves`, `Colors`, `Search`, `Window`, `Help`.

---

## Section 2: Complete Target Interface Specification

### 2.1 Workspace Geometry and Layout Strategy
```
+--------------------------------------------------------------------------------------------------+
| Application Menu Bar: File | Edit | View | Object | Structure | Text | Curves | Colors | Search ...|
+--------------------------------------------------------------------------------------------------+
| Top Command Toolbar 1: Standard [New, Open, Save, Print | Cut, Copy, Paste | Undo, Redo]          |
| Top Command Toolbar 2: Style & Formatting [Font | Size | B / I / U | Sub / Super / Formula | Color]|
+--------+------------------------------------------------------------------------+----------------+
| MAIN   | CANVAS DOCUMENT WORKSPACE                                              | RIGHT UTILITY  |
| TOOLS  | - Fixed / Paginated Document Bounds (Letter / A4 / Poster / ACS 2-Col) | PANELS (DOCKS) |
| (2-COL | - Rulers (Top & Left) in pt / cm / inches                              | - Analysis     |
| PAL-   | - High-DPI Crosshairs & Dynamic Guides                                 | - Properties   |
| ETTE)  | - Real-time Chemical Geometry Rendering                                | - Info Window  |
| 18x2   | - Inline Chemical Text & Abbreviation Editors                          | - Periodic Tab |
| Grid   | - Visual Stereochemical Wedges & Atom Labels                           | - Warnings     |
+--------+------------------------------------------------------------------------+----------------+
| Bottom Status Bar: Tool Info | Coordinates (X, Y) | Cursor Tracking | Zoom Slider | Page Nav     |
+--------------------------------------------------------------------------------------------------+
```

### 2.2 Desktop UI Guidelines & Aesthetics
- **Document-Centric Canvas:** The canvas presents a definite page boundary (white background with subtle drop shadow on an application desk background `#e8e8e8` / `#252526` in dark mode). It supports standard publication style dimensions (ACS 1996, RSC, Wiley, Nature).
- **High-DPI Vector Crispness:** All chemical elements (atoms, bonds, stereochemical hashes, charges, arrows, orbitals) are rendered using anti-aliased vector paths with subpixel floating-point coordinates.
- **Docking Flexibility:** The left Main Tools palette is lockable or floating; flyout sub-palettes support click-and-hold expansion or tear-off floating toolboxes. Right docks (Analysis, Chemical Properties, Info, Periodic Table) are tabbed or accordion-docked to conserve horizontal screen real estate.
- **Non-Intrusive Studio Architecture:** Advanced analytical studios (Spectroscopy, Quantum Workbench, TLC) open either as dedicated tabs within the central workspace or as specialized non-modal workbenches, avoiding fragmentation of the primary drawing canvas.

---

## Section 3: ChemDraw-Style Menu Hierarchy & Keyboard Shortcuts

The top-level menu hierarchy matches established chemical drawing standards:

```
File
├── New (Ctrl+N)
├── Open… (Ctrl+O)
├── Open Recent ►
├── Close (Ctrl+W)
├── Save (Ctrl+S)
├── Save As… (Ctrl+Shift+S)
├── Revert to Saved
├── -----------------------------------
├── Page Setup…
├── Print Setup…
├── Print Preview…
├── Print… (Ctrl+P)
├── -----------------------------------
├── Document Settings… (ACS 1996, RSC, etc.)
├── -----------------------------------
├── Export As ►
│   ├── MDL Molfile (*.mol V2000 / V3000)
│   ├── SDFile (*.sdf)
│   ├── ChemDraw XML (*.cdxml)
│   ├── ChemDraw Binary (*.cdx)
│   ├── SMILES String (*.smi)
│   ├── InChI / InChIKey (*.txt)
│   ├── Scalable Vector Graphics (*.svg)
│   ├── Portable Document Format (*.pdf)
│   ├── High-Resolution Image (*.png, *.tif)
│   └── Encapsulated PostScript (*.eps)
├── Import / Insert ►
│   ├── Chemical File (MOL, SDF, PDB, CDX, CDXML)…
│   ├── Structure from SMILES / InChI…
│   └── Graphic / Image (PNG, SVG)…
├── -----------------------------------
├── Preferences… (Ctrl+,)
└── Exit (Ctrl+Q)

Edit
├── Undo (Ctrl+Z)
├── Redo (Ctrl+Y / Ctrl+Shift+Z)
├── Repeat (Ctrl+Shift+Y)
├── -----------------------------------
├── Cut (Ctrl+X)
├── Copy (Ctrl+C)
├── Copy As ►
│   ├── Canonical SMILES
│   ├── Isomeric SMILES
│   ├── InChI / InChIKey
│   ├── MDL Molfile V2000
│   ├── MDL Molfile V3000
│   ├── CDXML
│   └── Scalable Vector Graphics (SVG)
├── Paste (Ctrl+V)
├── Paste Special ►
│   ├── Paste SMILES as Structure
│   ├── Paste Molfile / CDXML
│   └── Paste as Text Annotation
├── Duplicate (Ctrl+D)
├── Clear / Delete (Delete / Backspace)
├── Select All (Ctrl+A)
├── Select Invert (Ctrl+Shift+I)
└── Deselect All (Escape)

View
├── Actual Size (100%) (F5 / Ctrl+1)
├── Fit to Window (F6 / Ctrl+0)
├── Magnify (Zoom In) (F7 / Ctrl++)
├── Reduce (Zoom Out) (F8 / Ctrl+-)
├── -----------------------------------
├── Show Rulers (F11)
├── Show Crosshairs (Ctrl+H)
├── Show Grid (Ctrl+Shift+G)
├── Snap to Grid (Ctrl+Alt+G)
├── Show Page Guides / Margins
├── -----------------------------------
├── Palettes & Toolbars ►
│   ├── Main Drawing Tools Palette (Checked)
│   ├── General Standard Toolbar (Checked)
│   ├── Style & Formatting Toolbar (Checked)
│   ├── Object Alignment Toolbar
│   ├── Structure Cheminformatics Toolbar
│   ├── Tear-Off Bonds Palette…
│   ├── Tear-Off Rings & Chains Palette…
│   ├── Tear-Off Reaction Arrows Palette…
│   ├── Tear-Off Chemical Symbols Palette…
│   ├── Tear-Off Brackets & Curves Palette…
│   └── Tear-Off Biological Palette…
├── -----------------------------------
├── Utility Windows ►
│   ├── Chemical Analysis Window (Checked)
│   ├── Chemical Properties Window (Checked)
│   ├── Info Tracking Window (Checked)
│   ├── Periodic Table Window (Checked)
│   ├── Character Map Window
│   └── Chemical Valence Warnings Window
└── Dark Studio Theme (Toggle)

Object
├── Fixed Lengths (Ctrl+L) [Checked]
├── Fixed Angles (Ctrl+E) [Checked]
├── -----------------------------------
├── Align ►
│   ├── Left (Ctrl+Alt+L)
│   ├── Centers (Horizontal) (Ctrl+Alt+C)
│   ├── Right (Ctrl+Alt+R)
│   ├── Top (Ctrl+Alt+T)
│   ├── Centers (Vertical) (Ctrl+Alt+M)
│   └── Bottom (Ctrl+Alt+B)
├── Distribute ►
│   ├── Horizontally (Ctrl+Alt+Shift+H)
│   └── Vertically (Ctrl+Alt+Shift+V)
├── Flip ►
│   ├── Horizontally (Ctrl+Shift+H)
│   └── Vertically (Ctrl+Shift+V)
├── Rotate ►
│   ├── Rotate 90° Clockwise
│   ├── Rotate 90° Counter-Clockwise
│   ├── Rotate 180°
│   └── Rotate… (Ctrl+R)
├── Scale… (Ctrl+K)
├── -----------------------------------
├── Group (Ctrl+G)
├── Ungroup (Ctrl+Shift+G)
├── Join (Ctrl+J)
├── -----------------------------------
├── Bring to Front (F2)
├── Send to Back (F3)
├── Bring Forward
└── Send Backward

Structure
├── Clean Up Structure (2D) (Ctrl+Shift+K)
├── Clean Up Reaction (Ctrl+Shift+R)
├── 3D Clean Up & Conformation… (Ctrl+Shift+D)
├── Check Structure & Valences (Ctrl+Shift+V)
├── -----------------------------------
├── Convert Name to Structure… (Ctrl+Shift+N)
├── Convert Structure to Name (Ctrl+Alt+N)
├── -----------------------------------
├── Expand Label / Abbreviation (Ctrl+Shift+E)
├── Contract to Label / Abbreviation (Ctrl+Shift+C)
├── Define Nickname / Abbreviation…
├── -----------------------------------
├── Add Multi-Center Attachment
├── Polymer / Repeating Unit Properties…
├── -----------------------------------
├── Reaction Atom-to-Atom Mapping ►
│   ├── Auto-Map Reaction
│   ├── Clear Reaction Mapping
│   └── Manual Atom Map Tool
├── -----------------------------------
├── Show Stereochemistry (R/S, E/Z Descriptors)
├── Show Chemical Valence Warnings [Checked]
├── Show Atom Numbers (IUPAC / Canonical)
└── Chemical Studios & Engines ►
    ├── NMR Chemical Shift Prediction (1H / 13C ChemNMR)…
    ├── Mass Spectrometry & Fragmentation Analysis…
    ├── Infrared & UV-Vis Spectroscopy Studio…
    ├── Thin Layer Chromatography (TLC) Studio…
    ├── Reaction Mechanism & Electron Pushing Studio…
    ├── Computational Chemistry & Quantum Workbench…
    └── Patent Markush & Structure Library…

Text
├── Font ► (Helvetica, Arial, Times New Roman, Courier New, Segoe UI)
├── Size ► (8 pt, 9 pt, 10 pt, 12 pt, 14 pt, 18 pt, 24 pt, 36 pt, Other…)
├── -----------------------------------
├── Style ►
│   ├── Plain (Ctrl+T)
│   ├── Bold (Ctrl+B)
│   ├── Italic (Ctrl+I)
│   └── Underline (Ctrl+U)
├── -----------------------------------
├── Formula (Automatic Subscripts) (Ctrl+F)
├── Subscript (F9 / Ctrl+=)
├── Superscript (F10 / Ctrl+Shift+=)
├── -----------------------------------
├── Alignment ►
│   ├── Flush Left (Ctrl+Shift+L)
│   ├── Centered (Ctrl+Shift+C)
│   ├── Flush Right (Ctrl+Shift+R)
│   └── Justified (Ctrl+Shift+J)
└── Text Settings / Line Spacing…

Curves
├── Style ►
│   ├── Plain Solid
│   ├── Dashed
│   ├── Bold
│   └── Dotted
├── Fill ►
│   ├── Unfilled
│   ├── Filled
│   └── Shaded
├── Closed Curve
├── -----------------------------------
├── Arrowheads ►
│   ├── None
│   ├── Arrow at Start
│   ├── Arrow at End
│   ├── Full Arrowhead
│   └── Half Arrowhead (Fishhook)

Colors
├── Color Palette (Current Selection / Draw Tool) ►
│   ├── Black
│   ├── Red
│   ├── Blue
│   ├── Green
│   ├── Yellow
│   ├── Cyan
│   ├── Magenta
│   ├── Dark Gray
│   └── Custom Color…
├── -----------------------------------
├── Highlight Selected Structure ►
│   ├── Pastel Sky Blue
│   ├── Pastel Spring Green
│   ├── Sunshine Yellow
│   ├── Pastel Coral Red
│   ├── Electric Violet
│   └── Clear Highlight
└── Periodic Table Element Colors (CPK Standard)

Search
├── Search PubChem (PUG REST API)…
├── Search ZINC Database (Commercial Compounds)…
├── Search SciFinder (Structure Query)…
├── Search Reaxys (Reaction Scheme Query)…
├── Search Google Patents (Structure Similarity)…
├── -----------------------------------
└── Find / Replace Substructure in Document…

Window
├── Minimize (Ctrl+M)
├── Zoom / Maximize
├── -----------------------------------
├── Next Document Window (Ctrl+Tab)
├── Previous Document Window (Ctrl+Shift+Tab)
├── -----------------------------------
├── Tile Windows Horizontally
├── Tile Windows Vertically
└── Cascade Windows

Help
├── MolForge User Guide & Manual
├── ChemDraw Hotkeys & Shortcuts Reference Sheet…
├── Video Tutorials & Workflow Guides…
├── -----------------------------------
├── Periodic Table of the Elements
├── Character & Symbol Map Reference
├── -----------------------------------
├── Check for Updates…
└── About MolForge
```

---

## Section 4: Toolbar and Palette Inventory

### 4.1 Top Toolbars
1. **Standard Command Toolbar:**  
   `[ New | Open | Save | Print ] [ Cut | Copy | Paste | Duplicate | Delete ] [ Undo | Redo ] [ Clean 2D | Check Structure ]`
2. **Formatting / Style Bar:**  
   `[ Font Family Combo ] [ Font Size Combo ] [ Bold | Italic | Underline ] [ Left | Center | Right ] [ Formula | Sub | Super ] [ Object Color Swatch ]`

### 4.2 Left Main Tools Palette (18 Rows × 2 Columns = 36 Slots)
Every button contains an icon, tooltip with shortcut, and a subtle flyout indicator (bottom-right triangle) if a sub-palette is attached:

| Row | Col 1 Tool | Shortcut | Flyout Sub-Palette | Col 2 Tool | Shortcut | Flyout Sub-Palette |
|---|---|---|---|---|---|---|
| **0** | Lasso Selection | `Alt+Space` | Selection Palette (4) | Marquee Selection | `Space` | Selection Palette (4) |
| **1** | Structure Perspective | `Alt+D` | Selection Palette (4) | Mass Fragmentation | `Shift+M` | None |
| **2** | Solid Single Bond | `1` or `x` | Bonds Palette (19) | Eraser Tool | `Del` / `Bksp` | None |
| **3** | Multiple Bond | `2` / `3` | Bonds Palette (19) | Pen (Freehand) | None | Drawing Palette (11) |
| **4** | Dashed Bond | `d` | Bonds Palette (19) | Text Annotation | `t` | None |
| **5** | Hashed Bond | `Shift+H` | Bonds Palette (19) | Reaction Arrow | `e` | Reaction Arrows (9) |
| **6** | Hashed Wedged Bond | `h` / `5` | Bonds Palette (19) | Orbital Tool | `Shift+G` | Orbitals Palette (7) |
| **7** | Bold Bond | `b` | Bonds Palette (19) | Drawing Shapes Tool | None | Drawing Palette (11) |
| **8** | Wedged Bond (Up) | `w` / `4` | Bonds Palette (19) | Bracket Tool | `Shift+T` | Brackets Palette (6) |
| **9** | Hollow Wedged Bond | `Alt+W` | Bonds Palette (19) | Chemical Symbols | `+` / `-` | Symbols Palette (6) |
| **10**| Wavy Bond | `y` | Bonds Palette (19) | Query Tools | `?` | Query Palette (8) |
| **11**| Sequence / HELM Tool | None | Bio Palette (12) | TLC / Plate Tool | `g` | Advanced Palette (4) |
| **12**| Acyclic Chain | `Shift+X` | Rings & Chains (11) | Templates Library | `Shift+L` | Template Explorer |
| **13**| Cyclopropane (3) | `v` / `3` | Rings & Chains (11) | Cyclobutane (4) | `u` / `4` | Rings & Chains (11) |
| **14**| Cyclopentane (5) | `5` | Rings & Chains (11) | Cyclohexane (6) | `6` | Rings & Chains (11) |
| **15**| Cycloheptane (7) | `7` | Rings & Chains (11) | Cyclooctane (8) | `8` | Rings & Chains (11) |
| **16**| Chair Cyclohexane 1 | `9` | Rings & Chains (11) | Chair Cyclohexane 2 | `0` | Rings & Chains (11) |
| **17**| Cyclopentadiene | `z` | Rings & Chains (11) | Benzene Ring | `a` / `j` | Rings & Chains (11) |

---

## Section 5: Complete Feature-to-Interface Placement Matrix (Sections A through L)

### Section A: Selection & Canvas Manipulation
- **Marquee Tool:** Drag rectangular region to select atoms, bonds, annotations. Shift+Drag adds to selection.
- **Lasso Tool:** Freeform polygon/loop lasso selection for tightly packed multi-molecule schemes.
- **Structure Perspective Tool:** Interactive pseudo-3D out-of-plane rotation around selection centroid.
- **Zoom & Pan Controls:** Mouse wheel zooms smoothly centered on pointer. Middle-click drag pans canvas. Preset zoom drop-down on top bar; Fit-to-Document (`F6`) and 100% (`F5`).
- **Interactive Move:** Dragging any selected atom/bond translates the entire selection while maintaining fixed angle / length guides.

### Section B: Atom / Element / Isotope / Charge / Radical Editing
- **Hover Hotkey Atom Editing:** Placing cursor over an atom and typing an element symbol instantly updates the atom:
  - `c` (Carbon), `n` (Nitrogen), `o` (Oxygen), `s` (Sulfur), `p` (Phosphorus), `f` (Fluorine), `l` (Chlorine), `b` (Bromine), `i` (Iodine), `h` (Hydrogen).
- **Inline Text Atom Editing:** Double-clicking any atom opens an inline editor for complex labels (`COOH`, `OMe`, `CF3`, `SO3H`, `NHBoc`, `R1`).
- **Periodic Table Window:** Full 18-column dockable panel. Clicking any element sets the active drawing element.
- **Formal Charges & Radicals:**
  - Hotkey `+` adds positive charge ($\oplus$), increments formal charge.
  - Hotkey `-` adds negative charge ($\ominus$), decrements formal charge.
  - Hover hotkey `.` or radical tool inserts radical dot ($\bullet$), radical cation ($\bullet^+$), radical anion ($\bullet^-$), or lone pair ($:$).
- **Isotope Annotation:** Isotope increment/decrement hotkeys or inline notation ($^{13}\text{C}$, $^{2}\text{H}$, $^{15}\text{N}$).

### Section C: Bond Types & Stereochemistry
- **Bond Types Supported:** Solid single, double, double-centered, double-ring-aligned, triple, quadruple, aromatic/delocalized dashed, hashed, wedge up, hashed wedge down, hollow wedge, wavy (either stereocenter / unspecified E/Z), bold, dative/coordination, query single/double, query single/aromatic.
- **Click-to-Cycle Bond Order:** Clicking an existing bond with the Single Bond tool cycles its order ($1 \rightarrow 2 \rightarrow 3 \rightarrow 1$) without spawning extraneous atoms (verified in Milestone 3.2A).
- **Hover Hotkeys on Bonds:**
  - `1`: Solid single bond
  - `2`: Double bond
  - `3`: Triple bond
  - `w`: Wedged bond (up)
  - `h`: Hashed wedged bond (down)
  - `y`: Wavy bond (unspecified stereocenter)
  - `d`: Dashed bond

### Section D: Chains, Rings, and Polycyclic Frameworks
- **Acyclic Chain Tool:** Dragging interactively generates a zig-zag hydrocarbon chain with live chain-length counter tooltip (`C3`, `C4`, `C5`... `Cn`).
- **Ring Tools:** Cyclopropane, Cyclobutane, Cyclopentane, Cyclohexane, Cycloheptane, Cyclooctane, Benzene, Cyclopentadiene, Chair Conformations (1 & 2).
- **Ring Fusion Interaction:**
  - Clicking an existing atom sprouts a spiro-fused ring.
  - Clicking an existing bond sprouts an ortho-fused ring sharing that bond.
  - Clicking empty canvas deposits a ring oriented at standard standard $0^\circ$ or $30^\circ$ baseline angles.

### Section E: Functional Groups, Abbreviations, Substituents & R-Groups
- **Predefined Chemical Abbreviation Library:** Comprehensive dictionary of abbreviations (`Ac`, `Bn`, `Boc`, `Bz`, `Cbz`, `Et`, `iPr`, `Me`, `Ms`, `Ph`, `tBu`, `Tf`, `TFA`, `TMS`, `Ts`, etc.) maintaining $Z=0$ and correct stoichiometric subscripts (implemented in Milestone 3.2B).
- **R-Groups & Generic Placeholders:** Support for `R`, `R1`, `R2`, `X`, `Ar`, `Hal` without fabricating pseudo-chemical elements.
- **Contract / Expand Abbreviation:**
  - Structure menu item `Expand Label / Abbreviation` converts abbreviations into full structural Lewis fragments with validated bond connectivity.
  - `Contract to Label / Abbreviation` detects recognizable functional groups and collapses them to standard text abbreviations.
- **Bond Direction Inversion:** Chemical typography automatically reverses text based on bond attachment angle (`HO-` vs. `-OH`, `MeO-` vs. `-OMe`, `O2N-` vs. `-NO2`).

### Section F: Reaction Arrows, Equilibrium, and Electron-Flow Mechanisms
- **Reaction Arrow Palette:** Solid reaction arrow, equilibrium arrows ($\rightleftharpoons$), resonance arrow ($\leftrightarrow$), retrosynthetic open arrow ($\Rightarrow$), reversible arrows, crossed no-reaction arrow ($\nrightarrow$).
- **Curved Electron-Pushing Arrows:**
  - 2-electron curved mechanism arrow (full arrowhead) snapping from bond/lone-pair source to atom/bond destination.
  - 1-electron radical mechanism arrow (fishhook / single barb).
  - Curved reaction arc arrow for catalytic cycle loops.
- **Reaction Alignment:** `Align Reaction Scheme` automatically aligns reactant, arrow, and product baselines along the reaction coordinate axis.

### Section G: Brackets, Polymers, Graphics, and Annotations
- **Bracket Types:** Square brackets $[ \ ]$, parentheses $( \ )$, curly braces $\{ \ \}$, polymer brackets with subscript repetition index $[ \ ]_n$, transition state brackets with double dagger $[ \ ]^\ddagger$.
- **Geometric Shapes:** Rectangles, rounded rectangles, ellipses, lines, freehand pen lines, shaded multi-point polygons.
- **Text Tool:** Rich multiline text annotations with subscripts, superscripts, Greek characters, and chemical formula auto-formatting.

### Section H: Structure Cleanup, Alignment, Distribution, and Formatting
- **2D Structure Cleanup:** RDKit/coordinate-generation engine (`Clean Up Structure`, `Ctrl+Shift+K`) normalizes bond lengths to publication standard ($14.4\text{ pt}$ / $0.508\text{ cm}$), equalizes bond angles ($120^\circ$ for $sp^2$, $109.5^\circ$ for $sp^3$), and resolves steric clashes.
- **Object Alignment:** Align Left, Centers (Horizontal), Right, Top, Middle (Vertical), Bottom.
- **Object Distribution:** Distribute centers or gaps evenly horizontally and vertically.
- **Flipping & Rotation:** Horizontal flip, vertical flip, $90^\circ$ CW/CCW, $180^\circ$, arbitrary degree rotation dialog with anchor pivot point.
- **Join Structures:** Joining two overlapping atoms or bonds with `Ctrl+J`.

### Section I: Chemical Validation, Properties, and IUPAC Naming
- **Chemical Valence Warnings:** Live red warning wavy underlines or warning badges on atoms exceeding standard chemical valence (e.g. 5-valent carbon).
- **Analysis Dock:** Real-time computation of Molecular Formula, Exact Mass, Molecular Weight, m/z, and Elemental Analysis (CHNOS composition).
- **Chemical Properties Dock:** Real-time computation of 15 standard properties: Boiling Point, Melting Point, Critical Temp, Critical Pressure, Critical Volume, Gibbs Free Energy, LogP, Molar Refractivity, Henry's Law Constant, Heat of Formation, tPSA, CLogP, CMR, LogS, pKa.
- **Paste Analysis / Properties:** Single-click `Paste` inserts a formatted chemical text block directly onto the canvas below the selected molecule.
- **Name-to-Structure & Structure-to-Name:** Bidirectional translation between chemical names/SMILES and 2D canvas structures.

### Section J: Reaction Editing & Atom Mapping
- **Atom-to-Atom Mapping:** Reaction atom map indices ($1, 2, 3\dots$) visually tagged on reactant and product atoms.
- **Automatic Reaction Mapping:** Cheminformatics mapping matching atoms across reaction arrows based on graph isomorphism and bond breakage/formation.
- **Reaction Role Designation:** Automatic tagging of components as Reactants, Reagents/Catalysts (above/below arrow), Products, or Solvents.

### Section K: File I/O, Printing, and Document Management
- **Chemical Format Support:** MDL Molfile V2000 & V3000 (`.mol`), SDFile (`.sdf`), ChemDraw XML (`.cdxml`), ChemDraw Binary (`.cdx`), SMILES (`.smi`), InChI / InChIKey.
- **Graphic Export Support:** Scalable Vector Graphics (`.svg`), Portable Document Format (`.pdf`), High-Resolution PNG with transparency (`.png`), Encapsulated PostScript (`.eps`).
- **Publication Document Styles:** Preconfigured style profiles (ACS Document 1996, Journal of Organic Chemistry, RSC, Wiley, Basic ChemDraw) setting standard bond lengths, line widths, atom label fonts, and margins.
- **Page Setup & Printing:** Real page boundary display, multi-page poster layouts, print preview, and 1:1 scale printing.

### Section L: Preferences, Templates, Shortcuts, and Productivity
- **Style Sheets & Templates:** Dockable template browser containing Rings, Bicycles, Amino Acids, Sugars, Metallocenes, Glassware, and BioDraw components.
- **Customizable Shortcuts & Hotkeys:** Configurable keybindings for atom and bond hotkeys.
- **Drawing Aids:** Snap to Grid, Fixed Lengths ($14.4\text{ pt}$ default), Fixed Angles ($15^\circ$ / $30^\circ$ increments).

---

## Section 6: Interaction & Shortcut Specification

### 6.1 The ChemDraw Hover-Hotkey Engine
When the user positions the mouse cursor over an atom or bond (within the hover hit-radius of $6.0\text{ pt}$), pressing a key triggers an immediate atomic or bond mutation without requiring a mouse click or tool switch:

#### Atom Hover Hotkeys
- `c` $\rightarrow$ Carbon ($Z=6$)
- `n` $\rightarrow$ Nitrogen ($Z=7$)
- `o` $\rightarrow$ Oxygen ($Z=8$)
- `s` $\rightarrow$ Sulfur ($Z=16$)
- `p` $\rightarrow$ Phosphorus ($Z=15$)
- `f` $\rightarrow$ Fluorine ($Z=9$)
- `l` $\rightarrow$ Chlorine ($Z=17$)
- `b` $\rightarrow$ Bromine ($Z=35$)
- `i` $\rightarrow$ Iodine ($Z=53$)
- `h` $\rightarrow$ Hydrogen ($Z=1$)
- `+` $\rightarrow$ Increment formal charge ($\oplus$)
- `-` $\rightarrow$ Decrement formal charge ($\ominus$)
- `.` $\rightarrow$ Radical dot ($\bullet$)
- `:` $\rightarrow$ Lone pair ($:$)
- `m` $\rightarrow$ Methyl (`Me`)
- `e` $\rightarrow$ Ethyl (`Et`)
- `p` (in abbreviation mode) $\rightarrow$ Phenyl (`Ph`)
- `a` $\rightarrow$ Phenyl / Aryl (`Ar`)
- `r` $\rightarrow$ Generic R-group (`R`)

#### Bond Hover Hotkeys
- `1` $\rightarrow$ Single bond
- `2` $\rightarrow$ Double bond
- `3` $\rightarrow$ Triple bond
- `4` or `w` $\rightarrow$ Wedged bond (up)
- `5` or `h` $\rightarrow$ Hashed wedged bond (down)
- `y` $\rightarrow$ Wavy bond (stereochemistry either)
- `d` $\rightarrow$ Dashed bond
- `b` $\rightarrow$ Bold bond
- `x` $\rightarrow$ Solid bond

### 6.2 Mouse Gestures & Drawing Mechanics
- **Single Click on Canvas (Bond Tool):** Creates a single bond sprouting from the clicked atom at standard $120^\circ$ tetrahedral/trigonal angles, or creates a standard bond on empty canvas.
- **Drag from Atom (Bond Tool):** Draws a bond following the mouse cursor. If *Fixed Lengths* is active, bond length snaps to $14.4\text{ pt}$; if *Fixed Angles* is active, bond snaps to $15^\circ$ radial increments. Releasing over an existing atom fuses the bond to that atom.
- **Click Existing Bond (Bond Tool):** Cycles bond order ($1 \rightarrow 2 \rightarrow 3 \rightarrow 1$) in place without creating new atoms.
- **Double-Click Atom:** Activates inline label editor with text selection. Enter commits; Escape reverts; clicking outside commits.
- **Spacebar (Quick-Switch):** Holding Spacebar temporarily switches the active tool to Marquee Selection; releasing returns to the previous drawing tool.
- **Escape Key:** Clears active selection; if an inline editor is open, cancels editing.

---

## Section 7: Implementation Architecture Proposal

To maintain modularity, testability, and separation of concerns as MolForge scales to full ChemDraw parity, the monolithic `MainWindow` (currently >3,000 lines) and `ChemCanvas` must be partitioned into decoupled architectural subsystems:

```
+-----------------------------------------------------------------------------------------+
|                                    MainWindow (Shell)                                   |
|   Menu Management | Dock Placement | Settings Persistence | Top-level Event Routing     |
+-----------------------------------------------------------------------------------------+
       │                             │                                   │
       ▼                             ▼                                   ▼
+---------------------+     +----------------------+           +----------------------+
| ToolPaletteManager  |     |  DocumentController  |           | UtilityPanelManager  |
| - 18x2 Palette Grid |     | - Multi-Document/Tabs|           | - Analysis Dock      |
| - Tear-Off Palettes |     | - Undo/Redo Stacks   |           | - Properties Dock    |
| - Tool State Binding|     | - Serialization I/O  |           | - Periodic Table     |
+---------------------+     +----------------------+           +----------------------+
       │                             │                                   │
       └─────────────────────────────┼───────────────────────────────────┘
                                     │
                                     ▼
+-----------------------------------------------------------------------------------------+
|                                     ChemCanvas                                          |
|   Viewport Transform | Document Model Binding | High-DPI Paint Engine | Hit Testing      |
+-----------------------------------------------------------------------------------------+
       │                             │                                   │
       ▼                             ▼                                   ▼
+---------------------+     +----------------------+           +----------------------+
| CanvasToolController|     |  HoverHotkeyEngine   |           | SelectionController  |
| - Active Tool State |     | - Atom/Bond Hotkeys  |           | - Marquee / Lasso    |
| - Mouse Press/Drag  |     | - Hit Zone Detection |           | - Transform Bounding |
| - Geometry Snapping |     | - Instant Mutation   |           | - Align & Distribute |
+---------------------+     +----------------------+           +----------------------+
```

### 7.1 Proposed Modular Architecture
1. **`ToolPaletteManager` (`src/ui/ToolPaletteManager.h/.cpp`):**  
   Encapsulates the 36-tool 2-column grid, icon rendering, button groups, and the 8 tear-off expandable flyouts. Decouples palette UI layout from `MainWindow`.
2. **`DocumentController` (`src/ui/DocumentController.h/.cpp`):**  
   Manages tabbed document sessions, dirty flags, file I/O operations (MOL, CDXML, SDF), and undo/redo stacks.
3. **`CanvasToolController` (`src/canvas/CanvasToolController.h/.cpp`):**  
   Implements the state machine for mouse interactions (click, drag, release) dispatched by tool type (`BondTool`, `RingTool`, `ChainTool`, `ArrowTool`, `BracketTool`, `ShapeTool`).
4. **`HoverHotkeyEngine` (`src/canvas/HoverHotkeyEngine.h/.cpp`):**  
   Listens for keystrokes during mouse hover, performs rapid spatial queries against canvas KD-tree/hit indices, and executes atomic mutations via `QUndoCommand`.
5. **`SelectionController` (`src/canvas/SelectionController.h/.cpp`):**  
   Handles Lasso, Marquee, interactive drag translations, multi-selection rotation, scaling, and alignment calculations.

---

## Section 8: Dependency-Ordered Implementation Roadmap

To maintain build stability and prevent regressions across the verified Milestone 2 and 3.2 baselines, implementation must proceed in strictly sequenced phases:

### Phase 3.3: Standard ChemDraw Menu & Palette Reorganization
- Harmonize top menu bar into the canonical 10-menu hierarchy (`File`, `Edit`, `View`, `Object`, `Structure`, `Text`, `Curves`, `Colors`, `Search`, `Window`, `Help`).
- Refactor the 8 existing toolbars: ensure Standard and Formatting toolbars match ChemDraw placement, and verify all 36 slots in the 18×2 Left Palette grid trigger appropriate tools.
- Implement tear-off floating capability for all 8 flyout palettes.
- *Verification Gate:* 100% CTest pass, zero headless crashes, visual snapshot confirmation.

### Phase 3.4: ChemDraw Hover-Hotkey Engine & Drawing Ergonomics
- Implement dedicated `HoverHotkeyEngine` with full ChemDraw hotkey mapping (`c`, `n`, `o`, `s`, `p`, `f`, `l`, `b`, `i`, `h`, `1`, `2`, `3`, `w`, `h`, `y`, `d`, `+`, `-`, `.`).
- Implement fixed angle snapping ($15^\circ$ increments) and fixed bond length snapping ($14.4\text{ pt}$) with visual guide indicators during interactive drag.
- Ensure tool auto-reversion (e.g. ring or chain tool reverts to selection tool or single-bond tool after placement based on user preference).
- *Verification Gate:* Headless QTest simulating mouse hover + keypress; verification of bond order cycling and atomic substitutions.

### Phase 3.5: Reaction, Arrow, and Mechanism Engine Parity
- Expand ChemDraw reaction arrows: equilibrium, resonance, retrosynthesis, curved electron-pushing arrows with automatic source/target anchor snapping.
- Implement reaction scheme alignment tool (`Align Reaction Scheme`) and automatic reactant/product role classification.
- Implement reaction atom-to-atom mapping visualizer.
- *Verification Gate:* Automated validation of reaction arrow serialization and curved arrow anchor rendering.

### Phase 3.6: Publication Styles, Document Formatting & Export Parity
- Implement document style sheets: ACS Document 1996, Journal of Organic Chemistry, RSC, Wiley.
- Page boundary rendering: Margins, page grid, print preview, multi-page posters.
- CDXML / CDX import and export fidelity verification.
- *Verification Gate:* Round-trip test of MOL and CDXML files verifying coordinate preservation and style persistence.

---

## Section 9: Testing and Acceptance Criteria

### 9.1 Automated Headless Tests (`CTest`)
1. **Menu & Action Audit Test (`test_menu_audit`):** Programmatically asserts that all 10 standard menus, their actions, and designated shortcuts are correctly registered in `QMenuBar` and accessible.
2. **Palette & Tool Action Test (`test_palette_tools`):** Asserts that each of the 36 buttons in the Main Tools palette and all entries in the 8 sub-palettes correctly activate their respective `CanvasTool`.
3. **Hover Hotkey Test (`test_hover_hotkeys`):** Simulates hover events at atom and bond coordinates, fires keystrokes (`c`, `o`, `n`, `2`, `w`), and verifies atomic number and bond order updates via `QUndoStack`.
4. **Drawing Gesture Snapping Test (`test_drawing_snapping`):** Asserts that bond drag gestures adhere to $15^\circ$ angle quantization and $14.4\text{ pt}$ lengths when fixed constraints are enabled.
5. **Round-Trip Chemical Format Test (`test_chem_formats`):** Validates lossless export/import of structures and reaction schemes in MOL V2000, MOL V3000, and SMILES.

### 9.2 Visual Regression & Snapshot Verification
- Render automated offscreen screenshots at $1.0\times$ and $2.0\times$ (Retina) scaling:
  - Default ChemDraw-style desktop layout (menu bar, standard toolbar, style bar, left 18×2 palette, right docks).
  - Open flyout sub-palettes (Bonds, Reaction Arrows, Rings, Symbols).
  - Drawn ACS-style complex molecule (e.g., Taxol or Strychnine) with stereochemical wedges and abbreviations.
  - Dark Studio theme layout.

---

## Section 10: Existing Deficiencies, Duplications, and Conflicts

1. **Toolbar Clutter vs. ChemDraw Cleanliness:**  
   Currently, 8 horizontal toolbars are instantiated simultaneously (`General`, `Magnification`, `Style`, `Object`, `Structure`, `BioDraw`, `Biopolymer`). In standard ChemDraw, only the *General Standard Toolbar* and *Formatting/Style Toolbar* are visible by default; specialized tools reside in the left palette flyouts or tear-off toolboxes.
2. **Duplication Between Toolbars and Flyout Palettes:**  
   `BioDrawToolBar` and `BiopolymerToolBar` duplicate tools already present in `m_bioPalette` and the biopolymer sequence actions, causing UI redundancy.
3. **Menu Item Misplacement:**  
   Specialist studios (Spectroscopy Studio, TLC Studio, Quantum Workbench) are currently listed under the `Structure` menu, whereas ChemDraw organizes advanced analytical capabilities under dedicated sub-menus or an `Analysis` / `Tools` hierarchy.
4. **Tool Reversion Inconsistency:**  
   After stamping a ring or structure template, the canvas does not consistently revert to the default selection tool or single-bond tool, causing unintended duplicate structures if clicked again.
5. **Lack of Canvas Page Boundary Visuals:**  
   The current canvas displays an infinite or unbounded drawing area without visible document borders, page margins, or publication format indicators (e.g., ACS 1-column vs. 2-column boundaries).

---

## Conclusion & Authorization Request

This design specification provides a precise, dependency-ordered blueprint to transition MolForge into a professional ChemDraw-standard chemical drawing application without introducing regressions into the verified chemistry, model, and rendering engines.

**Awaiting user review and authorization to proceed to the next milestone.**
