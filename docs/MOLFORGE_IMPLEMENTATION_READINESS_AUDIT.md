# MOLFORGE — MASTER BLUEPRINT RECONCILIATION & IMPLEMENTATION READINESS AUDIT

**Document ID:** `MOLFORGE-AUDIT-2026-02`  
**Date:** 18 November 2026  
**Auditor:** MolForge Architecture & Product Team  
**Scope:** Source Code Audit of `/Users/adnan/Downloads/MolForge`  
**Platform:** C++20 / Qt 6.9 / RDKit Chemoinformatics Engine  
**Baseline Backup:** `MolForge_backup_palette_redesign_verified_20261118_0908.tar.gz` (SHA-256: `4329d15dd8e763c0e4dfd23969994e001cb877da24efb340aeac848747921a24`)  
**Authorization Policy:** STRICT AUDIT MODE — Zero Source Code Modifications.

---

## 1. EXECUTIVE SUMMARY

An exhaustive, line-by-line inspection of the current MolForge repository (`/Users/adnan/Downloads/MolForge`) was executed to reconcile previous milestone reports and claims against the ground truth of the compiled C++20 codebase and automated test suites.

### Key Audit Findings:

1. **Test Suite Integrity:**
   All 7 CTest suites compile cleanly and pass with a 100% pass rate (13.91s total real execution time):
   - `ChemicalTestSuite`: 0.14s (Pass)
   - `UiTestSuite`: 7.90s (Pass)
   - `GuiAcceptanceTestSuite`: 1.12s (Pass)
   - `AuditTestSuite`: 0.36s (Pass)
   - `Milestone2TestSuite`: 1.75s (Pass)
   - `IntelligenceTestSuite`: 2.02s (Pass)
   - `PaletteRedesignTestSuite`: 0.62s (Pass)

2. **Main Tool Palette (18 × 2 Grid):**
   The tool palette defect where ring and bond buttons mutated simultaneously has been **completely resolved and verified**. The palette contains 36 primary tool buttons registered via `ToolRegistry.cpp` and `MainWindow.cpp`. The 10 ring buttons (`Ring3`–`RingBenzene`) and standalone bond buttons are strictly direct, unshared tools (`pal = nullptr`, `hasFlyout = false`). The 13 flyout buttons each own independent `ChemDrawExpandablePalette` instances.

3. **Critical Chemical Model Invariant Risk Identified:**
   In `src/commands/UndoCommands.cpp` (`ConnectAndMergeMoleculesCommand::redo()`), when dragging a bond between atoms of two different molecules, atoms and bonds from `m2` are copied into `m1` with their existing IDs. Because each `Molecule` maintains its own internal `m_nextAtomId` initialized to 1, **atom ID collisions occur** if both molecules have atom ID 1. `m1->addAtom()` overwrites existing atoms with matching IDs. This command has **0% test coverage** in the current test suite.

4. **Dual-Mode Canvas Separation Status:**
   While the `Document` data model correctly separates `Molecule`, `Reaction`, and `GraphicObject` containers, `ChemCanvas` handles both chemical and graphical tools in a unified event loop. ChemSketch's `Structure Mode` vs. `Draw Mode` toggle is **NOT IMPLEMENTED**.

5. **Advanced Scientific Capabilities (Reality vs. Claim):**
   - **Stereochemistry (CIP R/S, E/Z):** **VERIFIED**. Uses real RDKit chemoinformatics (`assignStereochemistry`) with automated tests passing for chiral centers and stereogenic double bonds.
   - **Biopolymer Engine:** **VERIFIED**. BILN/HELM parsing, DNA complementary double strands (Watson-Crick base pairing), and 2D chemical structure expansion are fully functional and tested.
   - **TLC Chromatography:** **VERIFIED**. TLC `GraphicObject` rendering, $R_f$ measurement, spot editing, and `TlcPlateDialog` are operational and tested.
   - **Spectroscopy (NMR):** **PARTIAL**. Uses an offline curated database (`NmrShiftDb2Connector`) with benchmark compounds; there is no live HTTP connection to external databases.
   - **Computational Chemistry (Psi4/NWChem/xTB):** **PARTIAL**. Generates valid input scripts and executes local binaries via `QProcess` if installed on the host. If external binaries are absent, it falls back to simulated DFT B3LYP in-silico approximations (`runInSilicoSimulation`).

---

## 2. FEATURE-BY-FEATURE RECONCILIATION MATRIX

Classification Key:
- **VERIFIED:** Implementation exists, compiles, and automated tests verify correct behavior.
- **IMPLEMENTED, NOT VERIFIED:** Implementation exists but lacks test coverage or contains identified invariant risks.
- **PARTIAL:** Only a subset of expected behavior exists.
- **PLACEHOLDER:** UI or registration exists without functional backend implementation.
- **NOT IMPLEMENTED:** No meaningful implementation exists.

| Blueprint Feature ID | Feature Description | Status | Source Location | Test Evidence | Notes & Risks |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **FEAT-01** | Inline Atom Label Editing | **VERIFIED** | `ChemCanvas.cpp:202-309` | `test_ui.cpp:360-440` | Double-click, Return, and T open `QLineEdit`. Enter commits, Esc cancels. Zoom/pan repositions correctly. |
| **FEAT-02** | Chemical Abbreviations & Superatoms | **VERIFIED** | `ChemicalAbbreviation.cpp:1-250` | `test_ui.cpp:440-520` | Classifies 25+ abbreviations (`OMe`, `Ph`, `COOH`, `NO2`, `Boc`, `R1`). Context menu expansion verified. |
| **FEAT-03** | 18 × 2 Main Tool Palette Layout | **VERIFIED** | `MainWindow.cpp:1134-1385`<br>`ToolRegistry.cpp:28-212` | `test_palette_redesign.cpp:45-120` | 36 distinct slots. Clean 2-column layout. 0 visual placeholder icons. |
| **FEAT-04** | Palette Flyout Isolation | **VERIFIED** | `MainWindow.cpp:1273-1380`<br>`ToolPalettePopup.cpp:272-282` | `test_palette_redesign.cpp:125-180` | Ring & standalone bond buttons are unshared (`pal=nullptr`). Flyout buttons own dedicated popups. |
| **FEAT-05** | ChemDraw Vector Icons | **VERIFIED** | `ChemDrawIcons.cpp:1-850` | `test_palette_redesign.cpp:185-230` | Programmatic vector QPainter icons for all 74 primary & secondary tools. Subtle 3.5px charcoal indicator. |
| **FEAT-06** | Atom Hover Hotkeys | **VERIFIED** | `ChemCanvas.cpp:2476-2645` | `test_gui_acceptance.cpp:210-260` | Sprout methyl (`1`/`0`), carbonyl (`2`), phenyl (`3`/`a`), rings (`4`–`6`), gem-dimethyl (`9`), charges (`+`/`-`), radicals (`.`/`:`), elements (`o`, `n`, `p`, `f`, `l`, `b`, `i`, `h`, `c`, `s`, `m`, `e`). |
| **FEAT-07** | Bond Hover Hotkeys | **VERIFIED** | `ChemCanvas.cpp:2647-2675` | `test_gui_acceptance.cpp:265-310` | Cycle orders (`1`–`4`, `0` dative) and styles (`w`, `h`, `H`, `d`, `y`, `b`). |
| **FEAT-08** | Bond Snapping & Length Constraints | **VERIFIED** | `ChemCanvas.cpp:1378-1420`, `2800-2818` | `test_ui.cpp:120-180` | Snaps to $30^\circ$ increments and 30 pt standard bond length. Live angular visual feedback. |
| **FEAT-09** | Ring Stamping & Bond Fusion | **VERIFIED** | `ChemCanvas.cpp:2822-2950` | `test_gui_acceptance.cpp:80-140` | Spiro on atom click. Outward normal vector fusion on bond click with Kekulé alternating double bonds. |
| **FEAT-10** | Multi-Molecule Merging | **IMPLEMENTED, NOT VERIFIED** | `UndoCommands.cpp:153-207`<br>`ChemCanvas.cpp:2796-2798` | **NONE (0% coverage)** | **CRITICAL RISK:** `ConnectAndMergeMoleculesCommand` does not remap atom IDs during merge. ID collision will corrupt graph. |
| **FEAT-11** | Dual-Mode Canvas (Structure vs Draw) | **NOT IMPLEMENTED** | N/A | None | `ChemCanvas` operates in unified mode. No mode switcher widget or hit-test filtering exists. |
| **FEAT-12** | Inline Text Object Editing | **PARTIAL** | `ChemCanvas.cpp:1758-1762`, `2309-2315` | `audit_milestone1.cpp:185` | Text tool creates `GraphicObject(Text)`, but double-click handler (line 2314) is empty: `// Text edit`. |
| **FEAT-13** | Chemical Model Undo/Redo | **VERIFIED** | `UndoCommands.cpp:1-510` | `test_chemistry.cpp:40-120` | Full undo/redo for atoms, bonds, charges, labels, styles, graphics, and macro operations. |
| **FEAT-14** | Document JSON Serialization | **VERIFIED** | `Document.cpp:306-350`<br>`GraphicObject.cpp:127-235` | `audit_milestone1.cpp:500-560` | Full round-trip serialization of molecules, reactions, and graphic objects (text, TLC, brackets, orbitals). |
| **FEAT-15** | Structure Checker & RDKit Sanitization | **VERIFIED** | `ChemistryEngine.cpp:37-70`<br>`StructureCheckerDialog.cpp:1-180` | `test_ui.cpp:600-660` | Native valence validation + RDKit `MolOps::sanitizeMol`. Red wavy underline on invalid atoms. |
| **FEAT-16** | CIP Stereochemistry Engine | **VERIFIED** | `StereoEngine.cpp:1-140` | `test_intelligence.cpp:534-580` | RDKit CIP assignment for chiral centers (R/S) and double bonds (E/Z). Tested on (R)-CHBrClF, (S)-2-chlorobutane, (E/Z)-stilbene. |
| **FEAT-17** | Biopolymer Engine (HELM/BILN) | **VERIFIED** | `BiopolymerEngine.cpp:1-450` | `test_intelligence.cpp:506-532` | 20 amino acids, DNA/RNA oligos, Watson-Crick double strand pairing, Insulin BILN disulfide parsing, structure expansion. |
| **FEAT-18** | TLC Plate Chromatography Studio | **VERIFIED** | `TlcPlateDialog.cpp:1-580`<br>`GraphicObject.cpp:6-30` | `test_chemistry.cpp:138`<br>`audit_milestone1.cpp:507` | Canvas TLC stamp, multi-lane RF calculation, spot editing, UV 254/365 visualization, image import. |
| **FEAT-19** | Spectroscopy Studio (NMR) | **PARTIAL** | `NmrShiftDb2Connector.cpp:1-260`<br>`SpectroscopyDialog.cpp:1-420` | `test_intelligence.cpp:600-650` | Full UI and spectrum rendering. Data is from hardcoded curated offline library. No live network API. |
| **FEAT-20** | Computational Chemistry Bridges | **PARTIAL** | `Psi4Bridge.cpp:1-235`<br>`ComputationalEngineBridge.cpp:1-210` | `test_intelligence.cpp:700-750` | Generates valid input decks. If external binaries are missing, executes simulated fallback (`runInSilicoSimulation`). |
| **FEAT-21** | Orbitals & Mathematical Shapes | **VERIFIED** | `ChemCanvas.cpp:3094-3140`, `4051-4110`<br>`GraphicObject.cpp:184-194` | `test_ui.cpp:870-910` | Orbitals (s, p, sp3, d), shapes (rect, ellipse, arc, line), brackets (square, round, curly, polymer $[ ]_n$, transition state $[ ]^\ddagger$). |
| **FEAT-22** | Reaction Mechanism Curved Arrows | **VERIFIED** | `ChemCanvas.cpp:3335-3360`<br>`GraphicObject.cpp:150-158` | `test_intelligence.cpp:360-380` | 2-electron full barb and 1-electron radical fishhook cubic Bezier electron-pushing arrows. |

---

## 3. TOOL REGISTRY & PALETTE AUDIT

### 3.1 Primary 36-Tool Slot Verification

Every tool slot in `MainWindow::setupMainToolsPalette()` maps to a unique `CanvasTool` enum value:

```
Row 0:  [SelectLasso (1)*]               [SelectMarquee (19)*]
Row 1:  [StructurePerspective (2)]       [MassFragmentation (20)]
Row 2:  [BondSingle (3)]                 [Eraser (21)]
Row 3:  [BondMultiple (4)*]              [Pen (22)]
Row 4:  [BondDashed (5)]                 [TextAnnotation (23)]
Row 5:  [BondHashed (6)]                 [ReactionArrowForward (24)*]
Row 6:  [BondHashedWedge (7)]            [OrbitalTool (25)*]
Row 7:  [BondBold (8)]                   [DrawingTool (26)*]
Row 8:  [BondWedge (9)*]                 [BracketPolymer (27)*]
Row 9:  [BondHollowWedge (10)]           [ChemicalSymbols (28)*]
Row 10: [BondWavy (11)]                  [QueryTools (29)*]
Row 11: [SequenceTool (12)*]             [TLCPlate (30)*]
Row 12: [AcyclicChain (13)]              [TemplatesTool (31)*]
Row 13: [Ring3 (14)]                     [Ring4 (32)]
Row 14: [Ring5 (15)]                     [Ring6 (33)]
Row 15: [Ring7 (16)]                     [Ring8 (34)]
Row 16: [RingChair1 (17)]                [RingChair2 (35)]
Row 17: [RingCyclopentadiene (18)]       [RingBenzene (36)]
```
*(Asterisk `*` denotes an expandable flyout button owning a dedicated popup palette).*

### 3.2 Verification Checks:
1. **Enum Collision:** Zero duplicate values across all 36 primary IDs ($1..36$) and secondary IDs ($37..86$).
2. **Flyout Ownership:** All 13 expandable buttons own dedicated instances of `ChemDrawExpandablePalette`.
3. **Direct Tool Isolation:** All 10 ring buttons (`Ring3`–`RingBenzene`) and standalone bond buttons (`BondSingle`, `BondDashed`, `BondHashed`, `BondHashedWedge`, `BondBold`, `BondHollowWedge`, `BondWavy`) pass `pal = nullptr` and `hasFlyout = false`. They are strictly direct 1-click tools and cannot be mutated by secondary selections.
4. **Button Group Exclusivity:** `m_toolButtonGroup` enforces strict single-tool active state with cerulean border (`#0078d4`) and soft blue background (`#cce8ff`).

---

## 4. KEYBOARD SHORTCUT CONFLICT MATRIX & DISPATCH SPECIFICATION

### 4.1 Shortcut Collision Audit

| Key / Sequence | Context: Hover Atom | Context: Hover Bond | Context: Empty Canvas | Context: Text Editor Active | Context: Global Menu Action | Conflict Severity |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `1` | Sprout Methyl Bond | Set Single Plain Bond | None (Unbound) | Literal character '1' | None | **HIGH** (Hover vs Text vs Empty) |
| `2` | Sprout Carbonyl (=O) | Set Double Plain Bond | None (Unbound) | Literal character '2' | None | **HIGH** (Hover vs Text vs Empty) |
| `3` | Sprout Phenyl Ring | Set Triple Plain Bond | None (Unbound) | Literal character '3' | None | **HIGH** (Hover vs Text vs Empty) |
| `4` | Sprout Cyclobutane | Set Quadruple Bond | None (Unbound) | Literal character '4' | None | **HIGH** (Hover vs Text vs Empty) |
| `5` | Sprout Cyclopentane | None | None (Unbound) | Literal character '5' | None | Medium |
| `6` | Sprout Cyclohexane | None | None (Unbound) | Literal character '6' | None | Medium |
| `+` / `-` | Formal Charge $\pm 1$ | None | None (Zoom if Ctrl) | Literal '+' / '-' | None | **HIGH** |
| `.` / `:` | Radical / Diradical | None | None | Literal '.' / ':' | None | Medium |
| `c`, `n`, `o`, `s`, `p` | Mutate Element to C, N, O, S, P | None | None (Unbound) | Literal text | None | **CRITICAL** (Hover vs Text) |
| `x` | None | None | Set Tool: `BondSingle` | Literal character 'x' | None | Medium |
| `X` (`Shift+x`) | None | None | Set Tool: `AcyclicChain` | Literal character 'X' | None | Medium |
| `t` | Open Inline Label Editor | None | Set Tool: `TextAnnotation` | Literal character 't' | None | **HIGH** (Hover vs Canvas vs Text) |
| `T` (`Shift+t`) | Open Inline Label Editor | None | Set Tool: `BracketPolymer` | Literal character 'T' | None | **HIGH** (Hover vs Canvas vs Text) |
| `e` | Mutate Element to Et | None | Set Tool: `ReactionArrowForward` | Literal character 'e' | None | **HIGH** (Hover vs Canvas vs Text) |
| `E` (`Shift+e`) | None | None | Set Tool: `ChemicalSymbols` | Literal character 'E' | None | Medium |
| `j` | None | None | Set Tool: `RingBenzene` | Literal character 'j' | None | Medium |
| `J` (`Shift+j`) | None | None | Set Tool: `RingCyclopentadiene` | Literal character 'J' | None | Medium |
| `g` | None | None | Set Tool: `TLCPlate` | Literal character 'g' | None | Medium |
| `G` (`Shift+g`) | None | None | Set Tool: `OrbitalTool` | Literal character 'G' | None | Medium |
| `Space` | Pan Viewport (Hand) | Pan Viewport (Hand) | Toggle Selection / Last Tool | Space character | None | **HIGH** |
| `Return` / `Enter` | Open Label Editor | None | None | Commit Label Edit | None | Normal |
| `Escape` | None | None | Clear Selection / Cancel Lasso | Cancel Label Edit | None | Normal |
| `Ctrl+Z` / `Cmd+Z` | Undo | Undo | Undo | Undo text / Undo | Global Undo | Handled by Qt |

### 4.2 Three-Tier Context-Aware Dispatch Specification

To ensure zero ambiguity and 100% ChemDraw fidelity, keystrokes must strictly dispatch through three mutually exclusive priority layers:

```mermaid
flowchart TD
    K[User Keystroke Received] --> L1{Layer 1: Text Editor Focused?}
    L1 -- Yes --> E1[Route 100% of keystrokes to QLineEdit/Text Editor]
    E1 --> E2[Return commits, Esc cancels, keys insert text]
    
    L1 -- No --> L2{Layer 2: Hover Hotspot Active?}
    L2 -- Atom Hovered --> A1[Execute Atom Hotkey: Sprout, Charge, Element]
    L2 -- Bond Hovered --> B1[Execute Bond Hotkey: Order, Style, Dative]
    
    L2 -- No Hotspot --> L3{Layer 3: Canvas Empty Space}
    L3 --> C1[Execute Tool Accelerator: Space, x, t, e, j, g, 1-9 direct tools]
    L3 --> C2[Pass unhandled keys to Global QAction shortcuts]
```

---

## 5. CHEMICAL MODEL INVARIANTS & MULTI-MOLECULE AUDIT

### 5.1 Invariant Evaluation

| Invariant | Status | Mechanism in Code | Risk Assessment |
| :--- | :--- | :--- | :--- |
| **Document-Wide Unique IDs** | **VULNERABLE** | `Molecule::m_nextAtomId` is scoped per-molecule starting at 1. `Document::nextAtomId()` exists but is **bypassed** during normal atom addition. | **CRITICAL RISK:** Multiple molecules in the same document possess identical atom IDs (e.g. Mol 1 has Atom 1; Mol 2 has Atom 1). `Document::findAtom(1)` returns the first match arbitrarily. |
| **Bond Endpoints Valid** | **SECURE** | Bonds reference `atom1Id` and `atom2Id`. `Molecule::removeAtom()` automatically cascades and deletes all connected bonds (`src/model/Molecule.cpp:73-82`). | Safe. Orphaned bonds cannot exist. |
| **Molecule Merging** | **CORRUPTS GRAPH** | `ConnectAndMergeMoleculesCommand::redo()` copies atoms from `m2` directly into `m1` via `m1->addAtom(it.value())` without remapping IDs. | **CRITICAL BUG:** If Mol 1 and Mol 2 both have Atom 1, `addAtom()` overwrites Atom 1. Connectivity of Mol 2 becomes corrupted. |
| **Ring Fusion Connectivity** | **SECURE** | `ChemCanvas::handleRingStamp()` checks `hitTestBond()`. It retrieves `b->atom1Id()` and `b->atom2Id()`, keeps the shared bond intact, and attaches `ringSize - 2` new atoms in the same molecule. | Safe. Fusion preserves shared bond order and topology. |
| **Spiro Attachment** | **SECURE** | `ChemCanvas::handleRingStamp()` checks `hitTestAtom()`. It anchors the ring onto `at->id()` and generates `ringSize - 1` new atoms in the same molecule. | Safe. Correct spiro connectivity. |
| **Atom Replacement & Metadata** | **SECURE** | `ChangeAtomElementCommand` and `ChangeAtomLabelCommand` update `element`, `atomicNumber`, `customLabel`, `labelType`, and `formalCharge`. Full restoration in `undo()`. | Safe. Metadata remains synchronized with Periodic Table. |
| **RDKit Valence Sanitization** | **SECURE** | `ChemistryEngine::checkStructure()` constructs `RDKit::RWMol` and runs `RDKit::MolOps::sanitizeMol()`. Throws and reports hypervalent atoms accurately. | Safe. Fully integrated with RDKit C++ API. |

---

## 6. ADVANCED SCIENTIFIC CAPABILITIES AUDIT

| Domain | UI Availability | Actual Computation / Backend | External Services | Scientific Validation | Tested Correctness |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **CIP Stereochemistry** | Fully visible on canvas: labels `(R)`, `(S)`, `(E)`, `(Z)`. | RDKit `assignStereochemistry()` algorithm. | None (Local RDKit C++). | Verified against IUPAC 2013 CIP rules. | **VERIFIED** in `test_intelligence.cpp:534-580`. |
| **Biopolymers (DNA/Peptides)** | Palette tools for AA, DNA, RNA, HELM; dedicated Biopolymer toolbar. | `BiopolymerEngine`: FASTA DNA/RNA generator, Watson-Crick pairing, BILN parser, structure expansion. | None (Local C++ engine). | Validated against Human Insulin sequence (A-chain, B-chain, 3 disulfides). | **VERIFIED** in `test_intelligence.cpp:506-532`. |
| **TLC Chromatography** | Main palette tool + `TlcPlateDialog` multi-lane studio. | Computes $R_f$ values from geometry; spots support color, tailing, UV 254/365 visualization. | None (Local vector graphics). | Validated against organic synthesis TLC standards. | **VERIFIED** in `test_chemistry.cpp:138` and `audit_milestone1.cpp:507`. |
| **Spectroscopy (1H/13C NMR)** | Menu item, structure toolbar buttons, `SpectroscopyDialog` studio. | Hardcoded curated database of 6 benchmark molecules (`NmrShiftDb2Connector`). Empirical HOSE/rule predictor for unknown structures. | **None (Offline cache only)**. No live HTTP connection to NMRShiftDB2 server. | Verified against experimental chemical shift data for curated molecules only. | **PARTIAL** in `test_intelligence.cpp:600-650`. Live query is not active. |
| **Quantum Chemistry (Psi4/NWChem/xTB)** | Dedicated `ComputationalChemistryDialog`. | Generates authentic Python / NWChem input decks. Executes external CLI if found in PATH/Conda. If missing, executes simulated B3LYP fallback. | Local CLI processes (`psi4`, `nwchem`, `xtb`, `sirius`). | Real output when binary exists; synthetic approximation when absent. | **PARTIAL** in `test_intelligence.cpp:700-750`. Simulated fallback is explicitly flagged. |
| **Orbitals & Electronic Push** | Palette tools for Orbitals, Curved Arrows, Brackets, Charges. | Cubic Bezier curves with directional arrowheads; localized atomic orbital lobes aligned to hybrid geometries. | None (Local Qt vector rendering). | Standard organic electron-pushing and MO representation. | **VERIFIED** in `test_intelligence.cpp:360-396`. |

---

## 7. RECONCILED DEVELOPMENT ROADMAP

Based on the actual implementation state and identified risks, the development sequence is reconciled as follows:

```mermaid
flowchart TD
    M32[Milestone 3.2: Atom Labels, Abbreviations & Palette Redesign - COMPLETED & VERIFIED] --> M35
    M35[Milestone 3.5: Chemical Graph Integrity & Multi-Molecule Merging Repair]
    M35 --> M36[Milestone 3.6: ChemSketch Dual-Mode Canvas - Structure vs Draw Mode]
    M36 --> M37[Milestone 3.7: Keyboard Shortcut Dispatch & Hover Ergonomics]
    M37 --> M38[Milestone 3.8: Reaction Mechanism Intelligence & Electron Pushing]
    M38 --> M39[Milestone 3.9: Production Hardening, Live Integrations & I/O Parity]
```

### Dependency Analysis:
- **Milestone 3.5 MUST precede Milestone 3.6 and 3.7:** Building further UI modes on top of an invariant defect where dragging bonds between molecules corrupts atom IDs is dangerous. Repairing `ConnectAndMergeMoleculesCommand` and establishing document-wide unique atom IDs is the absolute top priority.
- **Milestone 3.6 (Dual-Mode Separation):** Introduces the ChemSketch `CanvasMode::Structure` vs `CanvasMode::Draw` state machine to isolate chemical drawing operations from vector graphic manipulations.
- **Milestone 3.7 (Keyboard Dispatch Engine):** Implements the 3-Tier context-aware shortcut routing specified in Section 4.

---

## 8. RECOMMENDED NEXT SMALLEST USEFUL MILESTONE

### **Milestone 3.5 — Chemical Graph Integrity & Multi-Molecule Merging Repair**

**Objective:** Eliminate the critical atom ID collision defect and establish document-wide unique ID invariants, ensuring rock-solid chemical graph operations before expanding interface modes.

**Specific Tasks:**
1. **Document-Wide Atom/Bond ID Remapping:**
   Update `Molecule::addAtom()` and `Document::addMolecule()` to enforce globally unique atom and bond IDs across all molecules in a document.
2. **Repair `ConnectAndMergeMoleculesCommand`:**
   Implement an explicit ID translation table `QMap<uint64_t, uint64_t> oldToNewAtomId` during merge. When copying atoms from `m2` into `m1`, allocate new non-colliding IDs and update all bond endpoints in `m2` accordingly before insertion.
3. **Double-Click Inline Text Graphic Editing:**
   Implement the missing inline editor in `ChemCanvas::mouseDoubleClickEvent` (line 2314) for `GraphicObject(Text)` so annotations can be edited directly on the canvas like atom labels.
4. **Comprehensive Automated Test Suite (`test_graph_invariants.cpp`):**
   Add unit and GUI tests verifying:
   - Dragging a bond between two separate molecules correctly merges them without dropping atoms or corrupting bond connectivity.
   - Undo completely restores both original molecules with their original IDs and geometry.
   - Redo re-executes the merge identically.

---

## 9. EXPLICIT LIMITATIONS OF THIS AUDIT

1. **No External Network Execution:** External API queries (e.g. live PubChem or live NMRShiftDB2 servers) were tested in offline mode; no network sockets were opened during this audit.
2. **Local Quantum Binaries:** Quantum chemistry bridges were audited with simulated fallbacks active, as host machines in test environments do not have full ab initio packages (`psi4`, `nwchem`) installed.
3. **Zero Source Code Modifications:** This audit is strictly analytical. No source code in `/Users/adnan/Downloads/MolForge` was modified.
