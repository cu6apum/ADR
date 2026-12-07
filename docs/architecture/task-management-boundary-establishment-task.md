# Boundary Establishment Task — `adr_task_management` Component Boundary

- **Bases on:** ARCH-PROPOSAL-007 (`task-management-component-boundary.md`), **Proposed — not approved**.
- **Status:** **Not started.** Blocked on Owner approval of ARCH-PROPOSAL-007 and on the decisions recorded there in OQ-8, OQ-9, OQ-10 and OQ-12.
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
   - no consumer edge to `adr_repo_api` is declared through `adr_task_management`;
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
| Injection point / wiring decision | ARCH-PROPOSAL-007 OQ-1 | **blocks** establishment of the boundary — §12.1 names permitted dependencies |
| Option B feasibility (header-only versus compiled code) | ARCH-PROPOSAL-007 OQ-12 | blocks claiming D as the sole option |

---

## Stop

Record the boundary. Escalate every open question. Do not implement. Do not commit or push.
