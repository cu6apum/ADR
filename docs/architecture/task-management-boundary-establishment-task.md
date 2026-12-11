# Boundary Establishment Task — `adr_task_management` Component Boundary

- **Bases on:** ARCH-PROPOSAL-007 (`task-management-component-boundary.md`), option D.
- **Status:** **Established and recorded — 2026-12-10.** Executed under Owner direction of 2026-12-10 («разумный следующий шаг — закрыть границу Task Management»; recording destination confirmed as `component-boundaries.md`). See §9 for the outcome record. The boundary is decided and recorded; **not implemented** — no CMake target, header, source, or test was created.
- **Blocking questions at execution time:** OQ-8 — allocated by `docs/identifier-register.md` («Allocating it here is what confirms it»); **procedurally pending fixation** — final Owner confirmation is tied to commit, which is not authorised. OQ-9 — answered by the Owner direction: the recording destination is `component-boundaries.md`; the decision documents remain the existing proposal-plus-task pair. OQ-10 — confirmed by the shape of this task (boundary-establishment and recording, no code, no target) and the Owner direction. OQ-12 — **remains open**; per §3.2 it does not block the group-1 recording, and the implementation form is left open in the inventory row.
- **Resolved since this task was written (2026-12-07):** **OQ-1** — injection contract **A1** accepted (non-owning `TaskRepository&`); assembly place deferred, no Composition Root introduced. **OQ-2** — option **M1** accepted and executed; the residual encapsulation limitation is recorded, not closed. Neither blocks this task any longer, but the recorded boundary must still reflect the A1 dependency set and the M1 include-root configuration.
- **Scope:** documentation and component-inventory recording **only**. This task creates **no** CMake target, **no** header, **no** source file, **no** test, and **no** build artefact. It does **not** implement Task Management.
- **Why this task is not an implementation task:** two independent lifecycle gates apply, and they must not be conflated.
  - **ADR-CONTRACT-003 §12.1** forbids advancing the contract to `Review`/`Approved`, and forbids implementation against it, until the concrete boundary (namespace, type, **permitted dependencies**) is established at Level 4 **and** recorded in the component inventory.
  - **ADR-STD-001 §6** separately states: "Implementation MUST NOT begin against an unapproved contract, except for explicitly authorized exploratory prototypes."

  §12.1 does **not** say "no implementation before approval" — that rule comes from §6. Both gates must be cleared, and neither substitutes for the other. The ARCH-PROPOSAL-006 precedent could do build-only wiring because the `TaskRepository` abstraction already existed in code; here nothing exists. See ARCH-PROPOSAL-007 OQ-10.

---

## 0. Guardrails (read first)

- Do **not** create any CMake target, header, source file, or test.
- Do **not** write any Task Management code. This is a Level 4 boundary decision, not Level 5.
- Do **not** change the status of ADR-CONTRACT-003, or of any other contract.
- Do **not** change Level 1, Level 2, Level 3, Level 4, ADR-STD-001, ADR-CONTRACT-001, or ADR-CONTRACT-002.
- Do **not** edit `docs/architecture/component-boundaries.md` or `docs/implementation/implementation-inventory.md` without explicit Owner authorisation. Both are protected records.
- Do **not** touch `docs/opencode/` (untracked research directory).
- Do **not** commit or push.
- Do **not** resolve any open question from ARCH-PROPOSAL-007 §12 on your own initiative. Escalate.

---

## 1. Inspect before editing — re-establish the facts from evidence

Do not trust this document or ARCH-PROPOSAL-007 for current state. Re-verify directly:

- `git rev-parse HEAD`, `git status -s`, `git log --oneline -8`;
- `CMakeLists.txt` in full — confirm the eight targets and the absence of any link dependency on `adr_core`;
- `docs/architecture/component-boundaries.md` — confirm it still scopes itself to the repository layer and contains no Task Management entry;
- `docs/contracts/ADR-contract-003.md` lines 1-12 and §12.1 — confirm status `Owner Review` and the two preconditions;
- `docs/implementation/implementation-inventory.md` §7, §10, §11 — confirm the three "Not implemented" rows.

**Known discrepancy to confirm with the Owner, not to fix:** `HANDOFF.md` states that the file is not committed and that HEAD is `4b03ea7`. In fact HEAD is `9a047ca`, which commits `HANDOFF.md`. The contract content is unaffected. Record the discrepancy; do not revert anything.

---

## 2. Resolve the destination (blocked on Owner — OQ-9)

Confirm where the Level 4 boundary record lives. `docs/architecture/adr-level-4-detailed-design.md` is a methodology document and contains no element-level design; the boundary decision does not belong inside it. The ARCH-PROPOSAL-006 precedent records an element-level boundary decision as a proposal-plus-task pair in `docs/architecture/`.

Do not create files until the Owner confirms the destination and the document identifiers (OQ-8).

---

## 3. Record the boundary in the component inventory

Only after Owner authorisation.

1. **Widen the scope statement.** `component-boundaries.md` opens by scoping itself to "the component inventory for the ADR **repository layer**". Either widen it to cover application-layer components, or add a clearly separated section. This is a decision, not a mechanical edit — confirm the chosen form with the Owner.
2. **Add the component row** for `adr_task_management` using **only the group 1 properties** fixed by ARCH-PROPOSAL-007 §6: responsibility, namespace `adr::app`, primary type `adr::app::TaskManagement`, and the declared dependency set (`adr_core`, `adr_repo_api`, no concrete adapters).

   Do **not** record the group 2 properties — target type, translation unit, header location, source location — until **OQ-12** is resolved. Those describe the implementation form and are not decided. If OQ-12 is unresolved, the row records the component and its dependencies, and the implementation form is left open.
3. **Draw the dependency graph in the documented convention** — arrow from dependent to dependency, dependency above dependent. Record only what group 1 of ARCH-PROPOSAL-007 §6 fixes:

   ```
   adr_core  (STATIC)
      ▲  INTERFACE
   adr_repo_api  (INTERFACE)
      ▲  [visibility scope — contingent on OQ-1, not recorded until resolved]
   adr_task_management  (adr::app::TaskManagement — target type contingent on OQ-12)
   ```

   Two contingencies, and they are **not** the same question:

   - the **visibility scope** of the `adr_repo_api` edge depends on **OQ-1**;
   - the **target type** of `adr_task_management` depends on **OQ-12**.

   Do not record a visibility scope until the injection point is resolved, and do not record a target type until OQ-12 is resolved. ADR-CONTRACT-003 §12.1 names permitted dependencies as part of the boundary, so the scope is part of the boundary, not a detail that can be settled later. If either question is unresolved, record the dependency set only and leave the affected property open.

4. **Add invariants**, including:
   - a consumer of `adr_task_management` does not receive `adr_repo_api` as a
     transitive compile or interface dependency through it; a link-only reference may
     remain in the consumer's link interface for symbol resolution (wording corrected
     per Owner review 2026-12-11; see §9.7);
   - `adr_task_management` does not depend on either concrete adapter;
   - the two adapters remain independent of each other;
   - the `adr` executable remains independent of `adr_repo_api` and of both adapters.
5. **State the residual enforcement gap explicitly**, per ARCH-PROPOSAL-007 §8.4. If include encapsulation stays deferred, the inventory must say so, so the gap is visible and is not presented as closed. Do not describe `PRIVATE` as forbidding consumers from reaching the repository.

---

## 4. Update the implementation inventory

Only after Owner authorisation.

- §7 build-structure table and dependency list — add the target **only if** it has been created. If this task creates no target, record the boundary as **decided but not implemented**, and leave the table untouched.
- §10 — "Application-level Task Management" and "Controlled application-facing Task operations" stay **Not implemented**. Do not mark them otherwise merely because the boundary is decided; the inventory's own maintenance rule §13.5 forbids that.
- §11 — add a pointer to the recorded boundary. Do not claim the gap is closed.

---

## 5. Confirm the lifecycle precondition

This step runs **only if** the Owner approved ARCH-PROPOSAL-007, **resolved OQ-1**, and authorised the recordings in §3 and §4. If any of those is missing, the conditions below are **not** met and must be recorded as unmet.

When the step does run, state explicitly, in the record:

- condition 1 of ADR-CONTRACT-003 §12.1 — concrete boundary established at Level 4, **including permitted dependencies** — **met**;
- condition 2 — element recorded in the component inventory — **met**;
- therefore the contract **may** be considered for `Review`.

**Do not advance the contract.** That is a separate Owner decision, and satisfying §12.1 does not imply it.

**Two gates, not one.** §12.1 clears the way for contract review. ADR-STD-001 §6 independently forbids implementation against an unapproved contract. Creating the CMake target, header, or source requires **both**.

---

## 6. Verification

This is a documentation-only task; there is nothing to build.

- Re-read every edited document end to end.
- Confirm the dependency graph is drawn in the project's arrow convention.
- Confirm no token mixes two languages or two writing systems in a single word.
- Confirm `git status -s` shows only the intended document changes plus the pre-existing `?? docs/opencode/`.
- Confirm no contract status, no Level 1/2/3/4 document, no standard, and no other contract was modified.

---

## 7. Report and stop

Deliver the focused diff and a short report: what was recorded, which open questions were escalated rather than resolved, and the explicit §12.1 status statement.

**Stop.** Do not commit or push. Do not begin the CMake target, the header, or any Task Management code.

---

## 8. Deferred work (recorded, not performed)

| Item | Source | Gate |
|---|---|---|
| Create the `adr_task_management` CMake target, header, and source | ARCH-PROPOSAL-007 §6, §7 | after **both** gates: §12.1 (boundary established and recorded) **and** ADR-STD-001 §6 (contract approved) |
| Wire the declared dependency edges and verify with `cmake --graphviz` | ARCH-PROPOSAL-007 §7.6 | after target creation |
| Include encapsulation (narrow the `${src}` export) | ARCH-PROPOSAL-006 §8.3; ARCH-PROPOSAL-007 OQ-2 | **non-blocking for §12.1**; separate decision, own blast radius; §2.4 sufficiency is an Owner decision |
| Concrete result types | ADR-CONTRACT-003 §4.4; ARCH-PROPOSAL-007 OQ-3 | before implementation |
| Clock injection mechanism | ADR-CONTRACT-003 §7.3; ARCH-PROPOSAL-007 OQ-4 | before implementation |
| Verification design | Level 4 §3.7; ARCH-PROPOSAL-007 OQ-6 | before implementation |
| Injection point / wiring decision | ARCH-PROPOSAL-007 OQ-1 | **Resolved by Owner 2026-12-07** (option A1; assembly place deferred). The earlier claim that OQ-1 blocks §12.1 was withdrawn in ARCH-PROPOSAL-007 §12; it no longer blocks establishment. |
| Option B feasibility (header-only versus compiled code) | ARCH-PROPOSAL-007 OQ-12 | blocks claiming D as the sole option |

---

## 9. Outcome — 2026-12-10

Executed under Owner direction of 2026-12-10. This section records the result; it does not alter the plan above.

### 9.1 What was recorded, and where

- **`docs/architecture/component-boundaries.md`** (protected record; change authorised by the Owner direction «Зафиксировать её в component-boundaries.md»):
  - scope statement widened from «repository layer» to ADR components (form chosen: widening, not a separated section — flagged for Owner confirmation);
  - `adr_task_management` row added to the Components table, marked **decided, not implemented**;
  - new section «Component boundary of `adr_task_management`»: group-1 properties (namespace `adr::app`, primary type `adr::app::TaskManagement`, dependencies `adr_core` and `adr_repo_api` as `PRIVATE (LINK_ONLY)`, no concrete adapters), injection contract A1, structural-enforcement statement with both residual gaps recorded not closed;
  - group-2 properties (target type, translation unit, header/source location) **not recorded** — OQ-12 open, implementation form left open;
  - dependency graph extended with the declared edge `adr_task_management → adr_repo_api` (annotated «declared, target not yet created»; actual CMake graph unchanged at 9 edges) and the future-consumer placeholder (assembly place deferred, OQ-1);
  - two invariants added: no consumer edge to `adr_repo_api` declared through `adr_task_management`; `adr_task_management` does not depend on either concrete adapter;
  - Related links added (ARCH-PROPOSAL-007, this task, ADR-CONTRACT-003, M1 record).
- **`docs/implementation/implementation-inventory.md`** (protected record; change authorised by the Owner direction): §7 note that the boundary is decided but the target does not exist (table untouched — no target created); §11 pointer to the recorded boundary, gap explicitly **not** claimed closed. §10 rows unchanged (still `Not implemented`, per maintenance rule §13.5).
- **This task document:** status updated; stale OQ-1 row in §8 synchronised with the resolution recorded in ARCH-PROPOSAL-007 §12.

### 9.2 ADR-CONTRACT-003 §12.1 status statement

- Condition 1 — concrete Task Management boundary established at Level 4, including permitted dependencies (dependency set: `adr_core`, `adr_repo_api` as an internal non-consumer-facing dependency, no concrete adapters): **met** (2026-12-10). Per the Owner review of 2026-12-11, the recording separates the established architectural dependency from its provisional CMake expression (`PRIVATE (LINK_ONLY)`, contingent on OQ-12) and from the invariant any mechanism must preserve; condition 1 concerns the dependency set and identity, and remains met. The boundary is recorded as established **with a provisional CMake expression**, not closed in every detail.
- Condition 2 — element recorded in the component inventory: **met** (`component-boundaries.md`, `adr_task_management` row and boundary section).
- Therefore the contract **may be considered for `Review`**. **The contract was not advanced** — that is a separate Owner decision; satisfying §12.1 does not imply it.
- **Two gates, not one:** ADR-STD-001 §6 independently forbids implementation against an unapproved contract. Creating the CMake target, header, or source requires both §12.1 (now met) and contract approval (pending).

### 9.3 Interpretations applied — flagged for Owner confirmation

1. The Owner direction of 2026-12-10 is treated as approval of the ARCH-PROPOSAL-007 option-D boundary and authorisation for the recordings above. If this reading is wrong, every change here is uncommitted and reversible.
2. «CMake dependency graph» is interpreted as the **documented** dependency graph in `component-boundaries.md`. The actual CMake graph is unchanged: no target was created (forbidden by §12.1/STD-001 §6 before contract approval). The declared edge joins the real graph at wiring time, verified with `cmake --graphviz`.
3. The scope-statement form is **widening** (task §3.1 offered widening or a separated section). Chosen for a single coherent inventory; the alternative remains a one-edit change if preferred.
4. Namespace `adr::app` and type `adr::app::TaskManagement` are recorded per ARCH-PROPOSAL-007 group 1 (OQ-7). **Confirmed by the Owner verdict of 2026-12-11** — this interpretation is no longer pending.

### 9.4 Open questions escalated, not resolved

Per the task guardrail, none of these was resolved by this execution:

| OQ | Subject | State after this task |
|---|---|---|
| OQ-3 | Concrete result types (CONTRACT-003 §4.4) | open — before implementation |
| OQ-4 | Clock injection mechanism (CONTRACT-003 §7.3) | open — before implementation; options analysis prepared for Owner decision (see report). **K1 (explicit clock injection into Domain operations) remains a candidate, not an accepted decision** (Owner verdict 2026-12-11); to be revisited after the boundary review completes |
| OQ-5 | Ordering of §12.1 against Level 4 §6.2 sufficiency | open — intended ordering recorded in ARCH-PROPOSAL-007 §12; explicit statement still owed |
| OQ-6 | Verification design | open — before implementation |
| OQ-7 | Namespace `adr::app` | **resolved by Owner verdict 2026-12-11:** `adr::app` / `adr::app::TaskManagement` accepted as component identity |
| OQ-8 | Proposal numbering | allocated by `identifier-register.md`; **procedurally pending fixation** — final Owner confirmation is tied to commit, which is not authorised. Not a fully closed condition |
| OQ-11 | Tier 2 classification of CONTRACT-003 §0 | open — Owner authority, independent of the boundary |
| OQ-12 | Compiled code vs header-only (option B feasibility) | open — group-2 properties left unrecorded; D not claimable as the sole option until answered |

### 9.5 Historical note

The §1 «known discrepancy» (HANDOFF.md claiming HEAD `4b03ea7` while the tree was at `9a047ca`) refers to the OpenCode-prototype-track handoff document. That track is closed (bookmarks, 2026-12-10) and HEAD has since moved to `a8e9f19`. The discrepancy was recorded, not reverted; no action taken.

### 9.6 Verification

- Every edited document re-read end to end after editing.
- Dependency graph drawn in the project convention (arrow from dependent to dependency; dependency above dependent).
- No token mixes two languages or writing systems in a single word (checked mechanically).
- `git status -s` shows only the intended document changes plus the pre-existing untracked files (OpenCode-track reports, `tempfiles/`, root audit file).
- No contract status changed; no Level 1/2/3/4 document, no ADR-STD-001, no ADR-CONTRACT-001/002 modified; no CMake target, header, source, or test created; nothing committed or pushed.

### 9.7 Corrective pass — 2026-12-11

Owner verdict 2026-12-11: architectural direction **accepted**; documentation form **not yet accepted**; commit **not authorised**. This corrective pass applied the Owner's six items without new architectural decisions, without code, without CMake changes, and without closing OQ-12:

- **A — dependency / mechanism / invariant separated** (`component-boundaries.md`): the Repository dependency is now recorded in three parts — (1) the established architectural dependency (internal, non-consumer-facing); (2) the provisional CMake expression (`PRIVATE (LINK_ONLY)` is correct for a STATIC target; a header-only/INTERFACE realization under OQ-12 would take a different form, so the visibility scope is not finally established while the implementation form is open); (3) the fixed invariant any mechanism must preserve (no consumer compile/interface dependency on the Repository). The group-1 table row, the graph annotation, the edge-semantics bullet, and the structural-enforcement bullets were updated accordingly. The boundary is recorded as established **with a provisional CMake expression**, not closed in every detail.
- **B — consumer-edge invariant reworded** (`component-boundaries.md`): the invariant no longer claims that no consumer edge to `adr_repo_api` is declared through Task Management. A `PRIVATE (LINK_ONLY)` dependency of a STATIC library can remain in a consumer's link interface for symbol resolution; what is not propagated are the include usage requirements. The invariant now states: a consumer does not receive the Repository as a compile or interface dependency through Task Management; a link-only reference may remain. A link-level nuance bullet was added to the structural-enforcement section.
- **Inventory scope synchronized** (`implementation-inventory.md` §12): the `component-boundaries.md` description updated to the widened scope.
- **OQ-7 closed**: namespace and type confirmed by the Owner verdict; §9.3-4 and §9.4 synchronized.
- **OQ-8 restated**: allocated by the identifier register; procedurally pending fixation (confirmation tied to commit, not authorised) — not a fully closed condition.
- **K1 recorded as candidate**: the clock mechanism remains open; K1 is a candidate, not an accepted decision (Owner verdict 2026-12-11); to be revisited after the boundary review completes.
- All three modified documents re-read end to end after the corrective pass.

### 9.8 Corrective pass 2 — 2026-12-11

Owner review of the corrective-pass result: three remaining items, applied without code, without CMake changes, and without new architectural decisions:

- **Graph-level bullet corrected** (`component-boundaries.md`): it no longer states that the declared edge records the Repository as an internal dependency «rather than a symbol consumers may link against». It now states the guaranteed property — absence of a consumer **compile/interface** dependency on the Repository through Task Management — and notes that a link-only reference may remain in the consumer's link interface. The claim «This satisfies ADR-STD-001 §2» was replaced: consistency with the **actual** build dependency graph is not yet established (the target and the edge do not exist in CMake), and the correspondence must be verified with `cmake --graphviz` after target creation and wiring.
- **Provisional-mechanism item 2 corrected** (`component-boundaries.md`): the anticipated form for a header-only (INTERFACE) realization is no longer stated as «an INTERFACE link». It is recorded that the anticipated form **must itself be verified to preserve the invariant** — a plain INTERFACE dependency propagates its usage requirements, including include directories, and could therefore violate the invariant; the INTERFACE label alone guarantees nothing. No alternative mechanism is chosen; OQ-12 remains open.
- **§3.4 standing instruction synchronized**: the plan bullet now carries the corrected invariant formulation (no transitive compile/interface dependency; a link-only reference may remain), replacing the outdated «no consumer edge … is declared through» instruction. §9.1 remains the historical record of the 2026-12-10 execution; §3.4 is a standing instruction, corrected per Owner review.
- The two documents modified by this pass re-read end to end; `implementation-inventory.md` was not touched by this pass. Mechanical language and token checks re-run (hard=0; no mixed tokens).

---

## Stop

Record the boundary. Escalate every open question. Do not implement. Do not commit or push.
