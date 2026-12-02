# MOLFORGE — MILESTONE 3.5.1 COMPLETION & VERIFICATION REPORT
## Critical Merge Endpoint Ownership & Hit-Testing Repair

**Date:** 18 November 2026  
**Project:** `/Users/adnan/Downloads/MolForge`  
**Milestone:** 3.5.1 — Critical Graph Integrity & Hit-Testing Repair  
**Parent Milestone:** 3.5 — Document-Wide Chemical Graph Identity  
**Baseline Backup:** `MolForge_backup_milestone3_5_verified_20261118_0953.tar.gz`  
**Baseline SHA-256:** `1bda28cab1839be1f7ceb63624c6daaced4e1b35234534638f073ae66ca3d337` (Verified)  
**Pre-Repair Backup:** `MolForge_pre_milestone3_5_1_20261118_1004.tar.gz`  
**Pre-Repair SHA-256:** `b7149687d04051e9583e0df968ef81d4ff374755b9942312bfe3e9d3160438ce`  
**Verified Milestone 3.5.1 Backup:** `MolForge_backup_milestone3_5_1_verified_20261118_1016.tar.gz`  
**Verified Milestone 3.5.1 SHA-256:** `184e7be6517cc40f14fca26040c9e6faa7a419cda5712ed2c86943ab8574983a`

---

## 1. Exact Root Cause of the Original Defect

During the Milestone 3.5 independent audit, a critical flaw was identified in how `ConnectAndMergeMoleculesCommand` determined which endpoint belonged to which molecule.

1. **Information Loss at Command Boundary:**
   The merge command constructor accepted bare atom IDs inside a `Bond(0, atom1Id, atom2Id, ...)` without tagging which molecule owned `atom1Id` and which owned `atom2Id`.
2. **Ambiguous `hasAtom()` Deduplication:**
   In `redo()`, the code attempted to guess endpoint ownership using:
   ```cpp
   if (m_savedMol2.hasAtom(a1) && !m_savedMol1.hasAtom(a1)) {
       a1 = m_atomIdMap.value(a1, a1);
   } else if (m_savedMol2.hasAtom(a2)) {
       a2 = m_atomIdMap.value(a2, a2);
   } else if (m_savedMol2.hasAtom(a1)) {
       a1 = m_atomIdMap.value(a1, a1);
   }
   ```
   When both Molecule 1 and Molecule 2 contained identical local atom IDs (e.g., both had atoms 1 and 2), `m_savedMol2.hasAtom(x)` returned `true` for both endpoints.
3. **Catastrophic Inversion in Reverse Drag:**
   If a user dragged from Molecule 2 (Atom 2) to Molecule 1 (Atom 1), `a1 = 2` and `a2 = 1`. Because Molecule 2 also contained an atom 1, line 230 evaluated to `true`, remapping `a2` (the Molecule 1 atom!) through Molecule 2's translation map and leaving `a1` unmapped. The code connected Atom 2 of Molecule 1 to Atom 1 of Molecule 2, completely inverting the intended chemical connection and corrupting the graph.
4. **Spatial Hit-Testing Ambiguity in `ChemCanvas`:**
   `ChemCanvas::hitTestAtom()` returned only a bare `atomId`. In `handleBondCreation()`, `Document::findAtom(atomId, &outMolId)` searched molecules linearly and always matched the first molecule in `m_molecules`, losing the true owning molecule ID.

---

## 2. Old vs. New Endpoint Ownership Architecture

### Old Architecture (Flawed Heuristic Lookup):
```mermaid
flowchart LR
    A["ChemCanvas: hitTestAtom(pos)"] -->|bare atomId| B["findAtom(atomId, &molId) (First Match!)"]
    B --> C["ConnectAndMergeMoleculesCommand(doc, m1, m2, Bond(0, a1, a2))"]
    C --> D{"hasAtom() Heuristic"}
    D -->|Overlapping IDs| E["Catastrophic Inversion / Corrupted Endpoints"]
```

### New Architecture (Type-Safe Explicit Ownership):
```mermaid
flowchart TD
    A["Mouse Down at (x1, y1)"] --> B["hitTestAtom(pos1, radius, &m_dragStartMolId)"]
    C["Mouse Up at (x2, y2)"] --> D["hitTestAtom(pos2, radius, &endMolId)"]
    B --> E["MergeEndpoint ep1(startMolId, startAtomId)"]
    D --> F["MergeEndpoint ep2(endMolId, endAtomId)"]
    E & F --> G["ConnectAndMergeMoleculesCommand(doc, ep1, ep2, order, style)"]
    G --> H["Deterministic Translation: ep.moleculeId == targetMol ? ID : atomIdMap[ID]"]
    H --> I["Connecting bond created with exact directional & stereo fidelity"]
```

```cpp
struct MergeEndpoint {
    uint64_t moleculeId{0};
    uint64_t atomId{0};

    MergeEndpoint() = default;
    MergeEndpoint(uint64_t molId, uint64_t aId) : moleculeId(molId), atomId(aId) {}
    bool isValid() const { return moleculeId != 0 && atomId != 0; }
};
```

---

## 3. Exact Source Files and Functions Modified

| File | Functions / Classes Modified | Description of Change |
| :--- | :--- | :--- |
| `src/commands/UndoCommands.h` | `struct MergeEndpoint`<br>`ConnectAndMergeMoleculesCommand` | Added `MergeEndpoint` struct. Replaced heuristic constructors with explicit endpoint ownership constructors taking `MergeEndpoint ep1, ep2`. Stored explicit endpoint pairs, order, style, and stereo metadata. |
| `src/commands/UndoCommands.cpp` | `ConnectAndMergeMoleculesCommand::redo()`<br>`AddAtomCommand::redo()`<br>`AddBondCommand::redo()` | Eliminated `hasAtom()` inference. Replaced with explicit `ep.moleculeId == m_molId1` check. Corrected `AddAtomCommand` and `AddBondCommand` collision checks using `m_doc->hasAtom()` / `hasBond()`. |
| `src/canvas/ChemCanvas.h` | `struct AtomHitResult`<br>`hitTestAtom`<br>`hitTestAtomResult`<br>`handleBondCreation` | Added `AtomHitResult`. Updated `hitTestAtom` to accept `uint64_t *outMolId`. Added `m_dragStartMolId`. Added `startMolId` parameter to `handleBondCreation`. |
| `src/canvas/ChemCanvas.cpp` | `hitTestAtom`<br>`mousePressEvent`<br>`mouseReleaseEvent`<br>`handleBondCreation`<br>`handleChainDrag`<br>`renderInteractivePreview` | Retained owning molecule ID during mouse press and release. Passed explicit `MergeEndpoint` pairs to `ConnectAndMergeMoleculesCommand`. Preview and hit-testing unambiguously resolve atoms in specific owning molecules. |
| `tests/test_graph_invariants.cpp` | `main()` | Comprehensive overhaul implementing Tests A through H covering forward, reverse, identical-ID, multi-atom, spatial hit-testing, 12-cycle undo/redo, stereochemical wedge/hash, and JSON round-trip. |
| `tests/gui_acceptance_milestone3_5.cpp` | `main()` | Automated Qt GUI acceptance suite executing real viewport mouse events (`QTest::mousePress/Move/Release`) for forward merge, undo, reverse merge with wedge bond, redo, and JSON reload. |

---

## 4. Handling of Reversed Drag Direction and Stereochemical Fidelity

### Reversed Drag Translation:
When the user drags from Molecule 2 to Molecule 1:
- `m_molId1` is the target molecule (kept in document).
- `m_molId2` is the source molecule (merged into `m_molId1` and removed).
- `ep1 = {mol2Id, atomStart}` (mouse down point on Molecule 2).
- `ep2 = {mol1Id, atomEnd}` (mouse up point on Molecule 1).

In `ConnectAndMergeMoleculesCommand::redo()`:
```cpp
uint64_t finalA1 = (m_ep1.moleculeId == m_molId1) ? m_ep1.atomId : m_atomIdMap.value(m_ep1.atomId, m_ep1.atomId);
uint64_t finalA2 = (m_ep2.moleculeId == m_molId1) ? m_ep2.atomId : m_atomIdMap.value(m_ep2.atomId, m_ep2.atomId);

m_actualConnectingBond = Bond(m_createdBondId, finalA1, finalA2, m_order, m_style);
m_actualConnectingBond.setStereoLabel(m_stereoLabel);
```

### Stereochemical Meaning Preservation:
For directional bonds (e.g. `BondStyle::Wedge`, `BondStyle::HashedWedge`, `BondStyle::DativeArrow`):
- `finalA1` is the narrow point / origin (the stereocenter where mouse down occurred).
- `finalA2` is the wide point / terminus (where mouse release occurred).
Because `finalA1` receives `ep1` (correctly remapped through `m_atomIdMap` since it is in Molecule 2) and `finalA2` receives `ep2` (untouched since it is in Molecule 1), the wedge originates on Molecule 2 and points to Molecule 1 with 100% directional and stereochemical fidelity!

---

## 5. How Canvas Hit-Testing Retains Molecule Identity

In `ChemCanvas`:
1. **Mouse Press:**
   ```cpp
   m_dragStartMolId = 0;
   m_dragStartAtomId = hitTestAtom(sPos, 12.0, &m_dragStartMolId);
   ```
   `hitTestAtom` iterates `m_document.molecules()`. When the closest atom within radius is found, it records both `at.id()` and `it.key()` (the molecule ID).
2. **Mouse Release:**
   ```cpp
   uint64_t endMolId = 0;
   uint64_t endAtomId = hitTestAtom(endPos, 12.0, &endMolId);
   ```
   The terminus atom and its exact owning molecule ID are resolved directly from spatial coordinates.
3. **Command Construction:**
   ```cpp
   MergeEndpoint ep1(molId, startAtomId);
   MergeEndpoint ep2(endMolId, endAtomId);
   m_undoStack.push(new ConnectAndMergeMoleculesCommand(&m_document, ep1, ep2, order, style));
   ```
   No document-wide linear search or bare-ID lookup is performed.

---

## 6. Regression Test Suite Results (`molforge_graph_test`)

All 8 regression tests in `tests/test_graph_invariants.cpp` passed 100%:

| Test | Objective | Status | Verification Details |
| :---: | :--- | :---: | :--- |
| **Test A** | Forward overlapping-ID connection ($M_1 \rightarrow M_2$) | **PASS** | $M_1=\{1, 2\}$, $M_2=\{1, 2\}$. Connected $M_1(1)$ to $M_2(2)$. Verified bond connects original 1 (C) to remapped 4 (Cl). |
| **Test B** | Reverse overlapping-ID connection ($M_2 \rightarrow M_1$) | **PASS** | Same molecules. Dragged $M_2(2) \rightarrow M_1(1)$ with Wedge style. Verified connecting bond has origin at remapped 4 (Cl) and target at 1 (C). |
| **Test C** | Identical endpoint IDs ($1 \rightarrow 1$) | **PASS** | Tested both forward ($1 \rightarrow 1$) and reverse ($1 \rightarrow 1$). Verified endpoints resolve to $(1, 3)$ and $(3, 1)$ respectively. |
| **Test D** | Multi-atom overlapping IDs ($M_1=\{1,2,3\}, M_2=\{1,2,3\}$) | **PASS** | Tested combination $M_1(3) \rightarrow M_2(2)$. Verified endpoints resolve to 3 (C) and remapped 5 (O). |
| **Test E** | Spatial hit-testing retaining molecule identity | **PASS** | Molecules placed at (100, 100) and (500, 500) with identical local atom 1. Verified hit test returns `{atom: 1, mol: 1}` at (100, 100) and `{atom: 1, mol: 2}` at (500, 500). |
| **Test F** | 12-Cycle Undo/Redo Invariance & Determinism | **PASS** | Cycled merge through 12 consecutive undo/redo operations. Verified zero ID drift and constant bit-for-bit graph connectivity. |
| **Test G** | Stereochemical bonds (Wedge/Hash & Stereo Labels) | **PASS** | Merged chiral molecules with internal Wedge/HashedWedge bonds and `(R)`/`(S)` labels, connected with Hash bond carrying `"(E)"`. Verified 100% preservation. |
| **Test H** | Document collision resolution & JSON round-trip | **PASS** | Tested `Document::addMolecule()` remapping with Benzene and Pyridine, followed by JSON serialization roundtrip. |

---

## 7. Full Build and CTest Regression Results

Executed:
```bash
ctest --test-dir build_clean_verify -j1 --output-on-failure
```

```
Test project /Users/adnan/Downloads/MolForge/build_clean_verify
    Start 1: ChemicalTestSuite
1/8 Test #1: ChemicalTestSuite ................   Passed    0.10 sec
    Start 2: UiTestSuite
2/8 Test #2: UiTestSuite ......................   Passed    8.15 sec
    Start 3: GuiAcceptanceTestSuite
3/8 Test #3: GuiAcceptanceTestSuite ...........   Passed    1.15 sec
    Start 4: AuditTestSuite
4/8 Test #4: AuditTestSuite ...................   Passed    0.38 sec
    Start 5: Milestone2TestSuite
5/8 Test #5: Milestone2TestSuite ..............   Passed    2.24 sec
    Start 6: IntelligenceTestSuite
6/8 Test #6: IntelligenceTestSuite ............   Passed    2.93 sec
    Start 7: PaletteRedesignTestSuite
7/8 Test #7: PaletteRedesignTestSuite .........   Passed    0.61 sec
    Start 8: GraphInvariantsTestSuite
8/8 Test #8: GraphInvariantsTestSuite .........   Passed    0.26 sec

100% tests passed out of 8 (Total Test time = 15.83 sec)
```

---

## 8. Automated GUI Acceptance Workflow & Screenshot Evidence

Executed via `molforge_gui_m3_5` dispatching simulated Qt viewport mouse events (`QTest::mousePress/Move/Release`) to `MainWindow` and `ChemCanvas`:

> [!NOTE]
> This acceptance test was executed by an automated test harness driving Qt viewport mouse events in headless mode, not manual human interaction.

| Step | Operation & Invariant Verified | Screenshot Artifact |
| :---: | :--- | :--- |
| **Step 1** | Two separate molecules (Benzene and Cyclopentane) with overlapping local IDs 1..5 merged via Forward Drag ($M_1 \rightarrow M_2$) | `screenshots/m3_5_1_gui_step1_forward_merge.png` |
| **Step 2** | Undo via Ctrl+Z; verified both distinct molecules restored with exact 6 and 5 atoms | `screenshots/m3_5_1_gui_step2_undo_restored.png` |
| **Step 3** | Reverse Drag Merge ($M_2 \rightarrow M_1$) using Wedge Bond tool; verified wedge originates on Mol 2 and points to Mol 1 | `screenshots/m3_5_1_gui_step3_reverse_merge.png` |
| **Step 4** | Repeated Undo and Redo cycle; verified stability and zero drift | `screenshots/m3_5_1_gui_step4_redo_merge.png` |
| **Step 5** | Serialized to JSON, cleared canvas, reopened; verified merged molecule with 11 atoms and 12 bonds | `screenshots/m3_5_1_gui_step5_reopened_persisted.png` |

---

## 9. Performance & ID Allocation Notes

- **Linear Scans in ID Allocator:**
  `Document::nextAtomId()` and `Document::nextBondId()` compute `maxId` by iterating all atoms/bonds across molecules. For interactive drawing and small/medium documents, execution time is sub-millisecond ($< 0.1\text{ ms}$). For massive multi-structure documents or macro libraries, an explicit running monotonic counter cached in `Document` without $O(N)$ re-scans can be introduced in a future milestone.
- **Same-Molecule Collision Safety in UndoCommands:**
  `AddAtomCommand::redo()` and `AddBondCommand::redo()` now check `m_doc->hasAtom(m_atom.id())` and `m_doc->hasBond(m_bond.id())`. If the ID was removed by undo, it is reused drift-free; if taken by another atom, a new unique ID is allocated safely.

---

## 10. Verified Backup Verification

- **Archive Path:** `/Users/adnan/Downloads/MolForge_backup_milestone3_5_1_verified_20261118_1016.tar.gz`
- **SHA-256 Checksum:** `184e7be6517cc40f14fca26040c9e6faa7a419cda5712ed2c86943ab8574983a`
- **Baseline Preserved:** `MolForge_backup_milestone3_5_verified_20261118_0953.tar.gz` (SHA-256: `1bda28cab1839be1f7ceb63624c6daaced4e1b35234534638f073ae66ca3d337`) remains verified and intact.
