# MOLFORGE — MILESTONE 3.5 COMPLETION & VERIFICATION REPORT
## Document-Wide Chemical Graph Identity & Multi-Molecule Merge Repair

**Date:** 18 November 2026  
**Project:** `/Users/adnan/Downloads/MolForge`  
**Milestone:** 3.5 — Chemical Graph Integrity  
**Baseline Backup:** `MolForge_backup_palette_redesign_verified_20261118_0908.tar.gz`  
**Baseline SHA-256:** `4329d15dd8e763c0e4dfd23969994e001cb877da24efb340aeac848747921a24`  
**Pre-Implementation Backup:** `MolForge_pre_milestone3_5_20261118_0931.tar.gz`  
**Pre-Implementation SHA-256:** `3014448c3f88e96142d5da1f76d542960ae57ed345fd2f7e623e77a0b0dc06e9`  
**Verified Milestone 3.5 Backup:** `MolForge_backup_milestone3_5_verified_20261118_0953.tar.gz`  
**Verified Milestone 3.5 SHA-256:** `1bda28cab1839be1f7ceb63624c6daaced4e1b35234534638f073ae66ca3d337`

---

## 1. Root Cause Analysis

Prior to Milestone 3.5, connecting two separate molecules on the canvas resulted in severe graph corruption, atom loss, broken connectivity, and irreversible undo failures:

1. **Local-Only Counter State:**
   - Each `Molecule` instance maintained its own independent `m_nextAtomId = 1` and `m_nextBondId = 1`.
   - Drawing operations (e.g. `AddAtomCommand`, ring stamp tools) added atoms directly to individual molecules by calling `mol->addAtom()`.
   - Consequently, separate molecules on the same canvas possessed colliding atom IDs (e.g. Molecule 1 had Atom 1, 2, 3... and Molecule 2 also had Atom 1, 2, 3...).
2. **Silent Overwrite during Merge:**
   - In `ConnectAndMergeMoleculesCommand::redo()`, atoms from Molecule 2 were iterated and inserted into Molecule 1 using `m1->addAtom(it.value())` with their unmapped local IDs.
   - Because `Molecule::m_atoms` is a `QMap<uint64_t, Atom>`, `m1->addAtom(it.value())` called `m_atoms.insert(atom.id(), atom)`. When an atom in Molecule 2 had ID `1`, it silently and completely overwrote Molecule 1's Atom `1`, destroying its chemical identity, bonds, and position.
3. **Catastrophic Undo:**
   - In `undo()`, the original implementation called `m1->removeAtom(id)` for every atom originally in Molecule 2. Since Molecule 1's original atoms had been overwritten with those identical IDs, removing them stripped Molecule 1 of its own atoms, leaving a mutilated structure.
4. **Repeated Redo ID Drift:**
   - If undo/redo was cycled multiple times, dynamic re-allocation without deterministic translation maps continually regenerated new IDs, breaking references across the canvas, selection lists, and undo stacks.

---

## 2. Architectural Design: Document-Wide ID Invariants

Milestone 3.5 establishes a strict document-wide invariant:

$$\forall a_i, a_j \in \bigcup_{M \in \text{Document}} \text{Atoms}(M), \quad i \neq j \implies \text{ID}(a_i) \neq \text{ID}(a_j)$$
$$\forall b_i, b_j \in \bigcup_{M \in \text{Document}} \text{Bonds}(M), \quad i \neq j \implies \text{ID}(b_i) \neq \text{ID}(b_j)$$

### Architectural Guarantees:
1. **Central Document ID Authority:**
   - `Document` now maintains running global counters: `m_nextAtomId` and `m_nextBondId`.
   - Added document-level helpers: `Document::hasAtom(uint64_t id)` and `Document::hasBond(uint64_t id)` which scan all molecules to ensure 100% collision avoidance.
   - Whenever an atom or bond is queried with `nextAtomId()` or `nextBondId()`, the document verifies that the returned ID is not in use anywhere in the document.
2. **Document-Wide Collision Resolution in `addMolecule()`:**
   - When a molecule is added to a document (via file load, paste, template stamp, or reaction import), `Document::addMolecule()` inspects every atom and bond ID against all existing molecules.
   - If a collision is detected for an atom OR bond, an explicit translation map (`atomIdMap`, `bondIdMap`) is constructed.
   - All atoms and bonds are re-keyed, bond endpoints (`atom1Id`, `atom2Id`) are rewritten through the translation map, stereochemical bond descriptors are preserved, and document counters are synchronized to `max(m_nextAtomId, maxAssignedId + 1)`.
3. **Atomic Command ID Allocation:**
   - `AddAtomCommand` and `AddBondCommand` now verify that new IDs do not collide document-wide. If `atom.id() == 0` or if it collides with another molecule in the document, it receives a globally unique ID from `m_doc->nextAtomId()` / `m_doc->nextBondId()`.

---

## 3. Source Modifications Summary

| File | Changes Made |
| :--- | :--- |
| `src/model/Document.h` | Added `m_nextAtomId`, `m_nextBondId`; declared `nextAtomId()`, `nextBondId()`, `hasAtom(uint64_t)`, `hasBond(uint64_t)`. |
| `src/model/Document.cpp` | Implemented collision-free `nextAtomId()`/`nextBondId()`. Overhauled `addMolecule()` to check both atom and bond collisions, remap endpoints, preserve stereo labels, and update global counters. Initialized counters in `fromJson()` and `clear()`. |
| `src/commands/UndoCommands.h` | Redesigned `ConnectAndMergeMoleculesCommand` to hold `m_savedMol1`, `m_savedMol2`, `m_atomIdMap`, `m_bondIdMap`, `m_connectingBondId`, and deterministic execution state. Updated `AddMoleculeCommand` and `DuplicateSelectionCommand` with synchronization accessors. |
| `src/commands/UndoCommands.cpp` | Rewrote `ConnectAndMergeMoleculesCommand`: exact state snapshots, contextual endpoint disambiguation, explicit remapping, atomic merge, deterministic redo, and drift-free undo. Updated `AddAtomCommand::redo()` and `AddBondCommand::redo()` to query document global ID counters. |
| `src/canvas/ChemCanvas.cpp` | Updated `ChemCanvas::paste()` to synchronize selection with remapped IDs following `AddMoleculeCommand` re-indexing. |
| `tests/test_graph_invariants.cpp` | Created dedicated 10-test suite covering Tests A through J for Milestone 3.5 graph invariants. |
| `tests/gui_acceptance_milestone3_5.cpp` | Created genuine GUI acceptance test driving `MainWindow` and `ChemCanvas` through real Qt viewport mouse events and capturing high-resolution evidence screenshots. |
| `CMakeLists.txt` | Registered `molforge_graph_test` (GraphInvariantsTestSuite) and `molforge_gui_m3_5` executable targets with full RDKit chemoinformatics linkage. |

---

## 4. Multi-Molecule Merge Implementation (`ConnectAndMergeMoleculesCommand`)

The merge operation is executed as an atomic, mathematically sound graph union:

```mermaid
flowchart TD
    A["User drags bond from Mol1 (Atom u) to Mol2 (Atom v)"] --> B["Capture pre-merge snapshots: m_savedMol1, m_savedMol2"]
    B --> C{"Check ID Collisions between Mol1 and Mol2"}
    C -->|Collisions Found| D["Build translation maps: m_atomIdMap, m_bondIdMap<br/>Allocate global unique IDs via Document::nextAtomId()"]
    C -->|No Collisions| E["Identity maps (no translation needed)"]
    D --> F["Insert Mol2 Atoms into Mol1 with remapped IDs"]
    E --> F
    F --> G["Insert Mol2 Bonds into Mol1 with remapped endpoints:<br/>atom1Id -> map[atom1Id], atom2Id -> map[atom2Id]"]
    G --> H["Disambiguate connecting bond endpoints:<br/>u in Mol1, v -> map[v] in Mol2"]
    H --> I["Insert connecting bond into Mol1 with unique ID"]
    I --> J["Remove Mol2 from Document"]
```

### Contextual Endpoint Disambiguation:
When `m1` and `m2` possess colliding local IDs (e.g. both have Atom 2), a naive lookup of `m2->hasAtom(endpoint)` would return true for an endpoint that actually belongs to `m1`. The implementation guarantees correct anchoring:
```cpp
uint64_t a1 = m_connectingBond.atom1Id();
uint64_t a2 = m_connectingBond.atom2Id();

if (m_savedMol1.hasAtom(a1) && m_savedMol2.hasAtom(a2)) {
    a2 = m_atomIdMap.value(a2, a2);
} else if (m_savedMol2.hasAtom(a1) && m_savedMol1.hasAtom(a2)) {
    a1 = m_atomIdMap.value(a1, a1);
} else if (m_savedMol2.hasAtom(a1) && !m_savedMol1.hasAtom(a1)) {
    a1 = m_atomIdMap.value(a1, a1);
} else if (m_savedMol2.hasAtom(a2)) {
    a2 = m_atomIdMap.value(a2, a2);
}
```

---

## 5. Undo/Redo Implementation & Drift Verification

### Guaranteed Pre-Merge State Restoration:
- In `undo()`, `m_doc->molecule(m_mol1Id)` is restored directly from `m_savedMol1`, and `m_savedMol2` is re-inserted into `m_doc` with its original molecule ID `m_mol2Id`.
- No heuristics, deletions, or guesswork are performed; the graph topology, coordinates, atom IDs, bond IDs, and stereochemistry return to their exact bit-for-bit pre-merge state.

### Deterministic Repeated Redo:
- On subsequent `redo()` calls, the cached `m_atomIdMap`, `m_bondIdMap`, and `m_connectingBondId` are reused.
- No new IDs are allocated on redo cycles. This eliminates ID drift completely across unlimited undo/redo repetitions.

---

## 6. Milestone 3.5 Test Suite Results (Tests A through J)

All 10 tests in `tests/test_graph_invariants.cpp` compile cleanly and pass 100%:

| Test | Objective | Result | Verification Details |
| :---: | :--- | :---: | :--- |
| **Test A** | Document-wide atom ID uniqueness across separate molecules | **PASS** | Created 2 molecules independently; asserted all 7 atom IDs are unique document-wide. |
| **Test B** | Document-wide bond ID uniqueness across separate molecules | **PASS** | Created bonds across molecules; asserted zero bond ID collisions. |
| **Test C** | Multi-molecule merge with conflicting local IDs (Translation Map) | **PASS** | Merged two 2-atom molecules both having local IDs 1 & 2. Verified Mol1 atoms preserved, Mol2 atoms remapped to 3 & 4, connecting bond inserted between 2 and 4. |
| **Test D** | Multi-molecule merge with non-conflicting IDs | **PASS** | Merged molecules with disjoint ID ranges. Verified seamless graph unification without unneeded remapping. |
| **Test E** | Undo restores exact pre-merge state | **PASS** | Verified document molecule count returns to 2, atom/bond counts return to original values, and original IDs are restored. |
| **Test F** | Redo re-merges with identical IDs (Drift-Free) | **PASS** | Performed 5 consecutive undo/redo cycles. Asserted all atom and bond IDs match cycle 1 exactly without any drift. |
| **Test G** | Connecting bond endpoint correctness | **PASS** | Verified connecting bond endpoints in merged graph match the intended source atom in Mol1 and translated target atom in Mol2. |
| **Test H** | Stereochemical integrity during merge | **PASS** | Merged molecules with Wedge and Hash stereobonds. Verified all stereobond styles and stereo labels (`(R)`, `(S)`) are preserved intact. |
| **Test I** | Multi-molecule serialization & deserialization | **PASS** | Serialized merged document to JSON, deserialized to new document. Verified identical graph structure, coordinates, connectivity, and ID uniqueness. |
| **Test J** | Interactive canvas merge simulation | **PASS** | Simulated drawing Benzene and Cyclopentane rings on `ChemCanvas` with tool selection and bond drag; verified full UI canvas integration. |

---

## 7. Build & Regression Test Results

Executing `ctest --test-dir build_clean_verify -j1` confirms 100% pass rate across the entire MolForge test suite:

```
Test project /Users/adnan/Downloads/MolForge/build_clean_verify
    Start 1: ChemicalTestSuite
1/8 Test #1: ChemicalTestSuite ................   Passed    0.05 sec
    Start 2: UiTestSuite
2/8 Test #2: UiTestSuite ......................   Passed    7.78 sec
    Start 3: GuiAcceptanceTestSuite
3/8 Test #3: GuiAcceptanceTestSuite ...........   Passed    1.13 sec
    Start 4: AuditTestSuite
4/8 Test #4: AuditTestSuite ...................   Passed    0.38 sec
    Start 5: Milestone2TestSuite
5/8 Test #5: Milestone2TestSuite ..............   Passed    1.61 sec
    Start 6: IntelligenceTestSuite
6/8 Test #6: IntelligenceTestSuite ............   Passed    1.94 sec
    Start 7: PaletteRedesignTestSuite
7/8 Test #7: PaletteRedesignTestSuite .........   Passed    0.60 sec
    Start 8: GraphInvariantsTestSuite
8/8 Test #8: GraphInvariantsTestSuite .........   Passed    0.30 sec

100% tests passed out of 8 (Total Test time = 13.79 sec)
```

---

## 8. Real GUI Acceptance Verification & Screenshots

Real GUI acceptance was conducted via `molforge_gui_m3_5` using authentic Qt viewport mouse events (`mousePress`, `mouseMove`, `mouseRelease`) on `MainWindow` and `ChemCanvas`.

| Workflow Step | Verified Operation | Captured Screenshot Artifact |
| :---: | :--- | :--- |
| **Step 1** | Draw Benzene ring on canvas using RingBenzene tool | `screenshots/m3_5_gui_step1_first_molecule.png` |
| **Step 2** | Draw separate Cyclopentane ring using Ring5 tool; verify 11 unique atom IDs | `screenshots/m3_5_gui_step2_second_molecule.png` |
| **Step 3 & 4** | Select Solid Bond tool, drag mouse between rings; verify merge into 1 molecule with 11 atoms and 12 bonds | `screenshots/m3_5_gui_step4_merged_connected.png` |
| **Step 5** | Undo merge via Ctrl+Z; verify restoration of 2 distinct molecules (6 atoms and 5 atoms) | `screenshots/m3_5_gui_step5_undo_restored.png` |
| **Step 6** | Redo merge via Ctrl+Shift+Z; verify re-merging into 1 molecule with exact deterministic IDs | `screenshots/m3_5_gui_step6_redo_merged.png` |
| **Step 7 & 8** | Save merged document to JSON, clear canvas, reopen file; verify persistence of merged graph (1 molecule, 11 atoms, 12 bonds) | `screenshots/m3_5_gui_step8_reopened_persisted.png` |

---

## 9. Scope Verification

The implementation strictly adhered to the Milestone 3.5 boundaries:
- **NO** Structure/Draw Mode was introduced.
- **NO** palette layout or button order was altered.
- **NO** new keyboard shortcut routing was added.
- **NO** spectroscopy or quantum chemistry code was touched.
- **NO** inline text annotation editors or abbreviation dictionary modifications were introduced.

---

## 10. Verified Backup Verification

- **Archive Path:** `/Users/adnan/Downloads/MolForge_backup_milestone3_5_verified_20261118_0953.tar.gz`
- **SHA-256 Checksum:** `1bda28cab1839be1f7ceb63624c6daaced4e1b35234534638f073ae66ca3d337`
- **Baseline Integrity Preserved:** Baseline backup `MolForge_backup_palette_redesign_verified_20261118_0908.tar.gz` remains untouched with matching SHA-256 (`4329d15dd8e763c0e4dfd23969994e001cb877da24efb340aeac848747921a24`).
