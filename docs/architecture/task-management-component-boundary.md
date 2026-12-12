# Architecture Proposal — Task Management Component Boundary

- **Document ID:** ARCH-PROPOSAL-007 (proposed; not approved; no ADR number assigned)
- **Status:** **Proposed** — submitted to the Project Owner. This document records a proposal only. It is **not** an approved decision and does **not** by itself satisfy the lifecycle precondition of ADR-CONTRACT-003 §12.1.
- **Date:** 2026-12-07
- **Language:** English, matching the existing architectural records in `docs/architecture/` (the template, ARCH-PROPOSAL-006, is English).
- **Applies to:** ADR-CONTRACT-003 (`adr::app::TaskManagement`, Tier 2 supported interface); Level 3 §6.2.4, §7.1, §8.2, §8.3; ADR-STD-001 §2, §9, §10.1; ADR-CONTRACT-001 (unchanged).
- **Scope:** the CMake target graph, component ownership, and the declared boundary of the Task Management architectural element. This document **implements nothing**: no production code, no CMake change, no header, no `#include`, no contract status change, and no edit to any inventory or architecture document is made by it. A separate task carries out whatever the Owner later authorises.

---

## 1. Context

Task Management is established at Level 3 §6.2.4 as an architectural element whose **responsibility, boundary, and architectural relationships are fixed**, while its **internal structure, permitted-operation set, and interaction mechanisms are deferred** (Level 3 §11).

ADR-CONTRACT-003 specifies the externally observable interface of that element. Its status is `Owner Review`.

ADR-CONTRACT-003 §12.1 states a hard precondition:

> This contract must not be advanced to `Review` or `Approved`, and implementation must not begin against it, until:
> - the concrete Task Management component boundary (namespace, type, permitted dependencies) is established at Level 4; and
> - that element is recorded in the component inventory (see ADR-STD-001 §2).

Neither precondition is met. This proposal addresses the first; the second requires an Owner authorisation and a separate recording task.

ADR-CONTRACT-003 §2.4 additionally requires that the single-writer boundary:

> must be ensured structurally, not merely by the text of this contract: the component inventory and the CMake dependency graph must make the Repository an internal dependency of the Task Management component rather than a symbol consumers may link against.

Section 8 of this document examines what a CMake declaration can and cannot deliver against that requirement.

---

## 2. Investigation (inspected directly on 2026-12-07; not taken from prior reports)

Files and configuration inspected directly in the repository at branch `review`, commit `9a047ca`:

- `CMakeLists.txt` (full);
- `docs/architecture/component-boundaries.md` (full);
- `docs/implementation/implementation-inventory.md` (full);
- `docs/architecture/adr-level-3-implementation-architecture.md` §6.1, §6.2.4, §7.1, §8.1–§8.3, §11;
- `docs/architecture/adr-level-4-detailed-design.md` (full);
- `docs/contracts/ADR-contract-003.md` (full);
- `docs/contracts/task-repository-contract.md` §10.1;
- `docs/standards/interface-contract-standard.md` §2, §6, §9, §10.1;
- `docs/open-arch-questions/ADR-open-questions.txt` AQ-001;
- `docs/architecture/repository-abstraction-ownership.md` and `repository-abstraction-implementation-task.md` (template and precedent);
- the source tree `src/`, `tests/`.

### 2.1 Current build graph (verified)

Eight targets exist. Relevant edges:

- `adr_core` (STATIC) — **no `target_link_libraries` at all**;
- `adr_repo_api` (INTERFACE) — `INTERFACE` include root `${src}`, `INTERFACE`-links `adr_core`;
- `adr_repo`, `adr_sqlite_repo` (STATIC) — each `PUBLIC`-links `adr_repo_api`; `SQLite::SQLite3` is `PRIVATE` to `adr_sqlite_repo`;
- `adr` (EXECUTABLE) — `PRIVATE`-links `adr_core` only;
- no edge between the two adapters.

### 2.2 Include-root fact (verified — this constrains every option below)

```
CMakeLists.txt:19-21   adr_core       PUBLIC    ${src}
CMakeLists.txt:31-32   adr_repo_api   INTERFACE ${src}
```

`${src}` contains **all four** headers:

```
src/core/task.hpp
src/repo/task_repository.hpp
src/repo/in_memory_task_repository.hpp
src/repo/sqlite_task_repository.hpp
```

This is recorded in `component-boundaries.md` ("The boundary is the include root `${src}` (shared with `adr_core`)… the abstraction header is reachable through `${src}`") and was the subject of ARCH-PROPOSAL-006 §2.2. The mechanical encapsulation described there in §8.3 **remains deferred** — `repository-abstraction-implementation-task.md` §9.3 states it plainly: "the current include style still exposes `repo/*.hpp` through `adr_core`'s `${src}` root."

### 2.3 No Task Management component exists (verified)

| Search | Result |
|---|---|
| `adr::app::TaskManagement` | exactly **1** occurrence — `docs/contracts/ADR-contract-003.md:6`, marked *"provisional symbol; concrete namespace and type deferred to Level 4"* |
| `adr::app` | same single occurrence |
| `TaskManagement` / `task_management` in `src/`, `tests/`, `CMakeLists.txt` | **0** |
| directory `src/app/` | does not exist |

`component-boundaries.md` opens by scoping itself to "the component inventory for the ADR **repository layer**". It contains no Task Management component, no namespace, no type, and no dependency edge.

### 2.4 Established elements (verified)

Level 3 §6.1 lists exactly three established elements: **Domain** (`adr_core`), **Repository** (`adr_repo_api` + adapters), **Application entry** (`adr`).

**Composition Root is not an established element.** AQ-001 names it as one of five technical layers and states in the same breath that "not every Level 3 architectural element maps to one layer". It is therefore a layer name, not a unit that currently exists in the architecture.

### 2.5 `adr_core` dependency freedom (verified)

`CMakeLists.txt` declares no link dependencies for `adr_core`; `component-boundaries.md` records "No I/O, no external dependencies"; the recorded edge `adr_repo_api → adr_core` is of type **Interface** (the abstraction depends on the domain and re-exports it).

---

## 3. The gap, stated precisely

Two distinct problems must not be conflated.

**Problem 1 — the precondition is unmet.** The concrete component boundary does not exist and is not recorded (verified in §2.3). ADR-CONTRACT-003 cannot advance, and implementation cannot begin.

**Problem 2 — the usual justification is invalid.** The argument "Task Management is an independent architectural responsibility, therefore it needs its own component" does not hold. ADR-CONTRACT-003 §2.2 states:

> This separation is between **architectural responsibilities**, not between software components. A functional or responsibility boundary does not, by itself, prove or require a separate software component… Whether these responsibilities are realized as one or several software components is a Level 4 decision.

The project scope guardrail (`.agents/skills/adr-scope-discipline/SKILL.md`, rule 3) states the same prohibition: "Do not turn functional capabilities into assumed software components."

A boundary decision justified on responsibility separation alone would therefore be reasoning in a circle. The boundary must be justified by **recorded invariants**, which is what §4 and §5 do.

---

## 4. Alternatives

### A. Host Task Management in `adr_core` — REJECTED

Task Management must call the repository abstraction to read and write Task state (§4.1, §4.3 of the contract). `adr_core` currently has no link dependencies and is recorded as having no external dependencies. Giving the domain a dependency on the repository abstraction would invert the recorded edge `adr_repo_api → adr_core` (Interface) and create a dependency cycle. Rejected on build-graph facts, not on aesthetic grounds.

### B. Host Task Management in `adr_repo_api` — OPEN, not rejected

Two grounds were considered for rejecting B, and **both failed**.

**Ground 1 — "one component cannot own two contracts."** No such norm exists. A search of ADR-STD-001 §2, Level 3 §7.1, and `component-boundaries.md` found no rule limiting a component to a single contract. Level 3 §7.1 does require that "Task Management requires its own contract(s), distinct from ADR-CONTRACT-001" — but a distinct **contract** is not a distinct **component**, and the two are not the same claim.

**Ground 2 — "Task Management requires a translation unit, so it cannot live in an INTERFACE target."** No source establishes this. `ADR-contract-003.md` contains no reference to compiled code, headers, or a translation unit; Level 3 §4 states that an architectural element "is not necessarily a CMake target or a single code module"; ADR-STD-001 §2 says a component is "**normally** represented by a CMake build target"; and Level 4 §9 forbids Level 4 from prescribing "implementation details that belong to Level 5". The claim is a design preference, not a derived requirement.

The second ground fails for a specific reason worth recording. ARCH-PROPOSAL-006 §2.3 reached its INTERFACE conclusion from an **inspected fact**, not from a preference:

> There is therefore **no translation unit** for the abstraction. An `INTERFACE` library is valid for it; a `STATIC` library would have no sources to compile. **This is not an assumption — it follows from the inspected header.**

No equivalent inspection exists for Task Management, because no Task Management code exists. The argument used here was the mirror image of the precedent's, and it inverts the direction of proof.

**Consequence.** Option B is feasible if Task Management turns out to be header-only, and infeasible if it requires compiled code. That question is a Level 4 internal-design matter, which ADR-CONTRACT-003 §12 explicitly defers. **B is therefore not decided here.** It is recorded as open (OQ-12) rather than rejected. Option D is recommended on its own established grounds — not on the claim that B is impossible.

### C. Host Task Management in the `adr` executable — REJECTED

Two records forbid it. `component-boundaries.md` Invariants: "The `adr` application does not depend on `adr_repo_api` or either adapter." Level 3 §6.1 repeats it for the Application entry element. Task Management requires the repository abstraction, so hosting it in `adr` would break a recorded invariant. It would also conflate a component with the application composition point.

### D. Dedicated component `adr_task_management` — **RECOMMENDED**

Option D **respects the recorded invariants** and is recommended on that basis. It does not become the only option by being recommended: **B remains open** (§4 B), and its feasibility turns on OQ-12.

Level 3 §8.2 requires that "Every new element and dependency introduced at Level 3 must respect these invariants and must be reflected in the build dependency graph so that the declared boundaries stay consistent with it (ADR-STD-001 §2)." Option D satisfies that requirement.

### E. Split into `adr_task_management_api` (INTERFACE) + `adr_task_management` (STATIC) — considered, not recommended now

The INTERFACE split in ARCH-PROPOSAL-006 was forced by a specific fact: **two interchangeable adapters** needed a common owner for the abstraction they both implement. Task Management currently has **exactly one** implementation. Creating an interface target for it now would be a speculative abstraction, which Level 4 §4.4 forbids ("avoid speculative abstractions, unnecessary generalization"), and disproportionate under Level 4 §4.6.

**Revisit if** a second Task Management implementation appears, or if consumers must depend on the contract header without linking the implementation.

### F. Leave as-is and document as an accepted violation — REJECTED

ADR-CONTRACT-003 §12.1 makes the boundary a precondition for the contract lifecycle, and ADR-STD-001 §2 requires that declared boundaries "MUST be documented in the component inventory or equivalent architectural records and MUST be consistent with the build dependency graph". An undocumented boundary is not an accepted violation; it is an unmet precondition.

---

## 5. Recommendation

**Option D**, subject to the enforcement caveat recorded in §8 and the open questions in §12.

The basis is narrow and must be stated precisely:

| Option | Status | Ground |
|---|---|---|
| A — in `adr_core` | **excluded** | creates a dependency cycle against the recorded edge `adr_repo_api → adr_core` (Interface); `adr_core` is recorded as having no external dependencies |
| B — in `adr_repo_api` | **open, not excluded** | no source forbids it (§4 B) |
| C — in `adr` executable | **excluded** | violates the recorded invariant "The `adr` application does not depend on `adr_repo_api` or either adapter" |
| D — dedicated component | **recommended** | respects every recorded invariant without depending on an unproven assumption about implementation form |

The recommendation is therefore **not** that D is proven unique. It is that D is the option to choose now: A and C are excluded by recorded invariants, E and F are declined on established proportionality and precondition grounds, and **B is the only alternative still open** — and it is open for want of evidence, not for want of consideration. If OQ-12 is later answered in favour of compiled code, B closes; until then no claim of uniqueness can be made.

---

## 6. Target structure

### Current (verified 2026-12-07)

```
adr_core  (STATIC)
   ▲  INTERFACE
adr_repo_api  (INTERFACE: TaskRepository abstraction + error types)
   ▲  PUBLIC              ▲  PUBLIC
adr_repo (InMemory)      adr_sqlite_repo (SQLite)
                           ─▶ SQLite::SQLite3  (PRIVATE)

adr_repo_tests         PRIVATE ─▶ adr_repo
adr_sqlite_repo_tests  PRIVATE ─▶ adr_sqlite_repo, SQLite::SQLite3
adr (executable)       PRIVATE ─▶ adr_core
adr_tests              PRIVATE ─▶ adr_core
```

### Recommended (D)

Arrow convention, as documented in `component-boundaries.md` and Level 3 §8.1: **every arrow points from the dependent to the dependency**; `▲` points from the lower target up to the one above it. The dependency therefore sits **above** the dependent.

```
adr_core  (STATIC)
   ▲  INTERFACE
adr_repo_api  (INTERFACE: TaskRepository abstraction + error types)
   ▲  PRIVATE (LINK_ONLY)
adr_task_management  (STATIC: adr::app::TaskManagement)
   ▲  PRIVATE  [by a future consumer; see OQ-1]
(future consumer — not established; no Composition Root element exists at Level 3)

adr_repo_tests         PRIVATE ─▶ adr_repo
adr_sqlite_repo_tests  PRIVATE ─▶ adr_sqlite_repo, SQLite::SQLite3
adr (executable)       PRIVATE ─▶ adr_core
adr_tests              PRIVATE ─▶ adr_core
```

Unchanged by this proposal: the two adapters and their edges, `SQLite::SQLite3` visibility, the `adr` executable, and all test targets.

### Declared properties

The properties divide into two groups, and the division matters.

- **Group 1 — fixed by the boundary decision.** These hold whatever the eventual implementation form turns out to be.
- **Group 2 — provisional, contingent on OQ-12.** These describe the implementation form. OQ-12 leaves that form open, so nothing in this group is decided. They are recorded as a working concept, concrete enough to evaluate, and must not be read as decisions.

#### Group 1 — fixed by the boundary decision

| Property | Value | Basis |
|---|---|---|
| Namespace | `adr::app` | consistent with `adr::core` and `adr::repo`; Application layer per AQ-001. **Derived, not assumed** — confirm at approval (OQ-7) |
| Primary type | `adr::app::TaskManagement` | matches the provisional symbol in ADR-CONTRACT-003 line 6 |
| Element is a declared component | yes | Level 3 §8.2 requires new elements to be reflected in the build dependency graph |
| `adr_core` dependency | **exists** | ADR-CONTRACT-003 §13 returns `Task` **by value** and §4.3 takes `TaskStatus` |
| `adr_repo_api` dependency | **exists** — visibility scope contingent on OQ-1 | Task Management must read and write Task state through the Repository |
| Concrete adapters | **no dependency** | preserves the recorded invariant that no adapter depends on another, and that adapters are interchangeable |

The table states **that** a dependency exists, not its visibility scope. Visibility scope is part of the boundary under §12.1 and cannot be fixed until OQ-1 is resolved.

#### Group 2 — provisional, contingent on OQ-12

| Property | Working concept | Why it is not decided |
|---|---|---|
| CMake target name | `adr_task_management` | the name follows from the component, but the target's existence and type depend on OQ-12 |
| Target type | `STATIC` | presupposes compiled code; OQ-12 leaves that open |
| Translation unit | one | no source requires a translation unit (§4 B) |
| Header location | `src/app/task_management.hpp` | consistent with the `core/` and `repo/` include prefixes, but a layout choice, not a requirement |
| Source location | `src/app/task_management.cpp` | exists only if the element has compiled code |

If OQ-12 is answered in favour of a header-only realization, every row in this group changes or disappears. That is why the group is recorded separately rather than merged into the decisions above.

---

## 7. Implementation steps (for a subsequent task — **not done here**)

Outlined only; the shape of the follow-up task is itself an open question (OQ-10).

The order matters, and **approval of this proposal is not a single step that closes §12.1**.

1. **Owner decides the blocking questions.** OQ-1 (injection point) must be resolved, because §12.1 names permitted dependencies as part of the boundary. OQ-2 and OQ-12 bear on **which** boundary is chosen and must be settled in the same decision.
2. **Owner approves the chosen boundary.** Until this happens, nothing is established and nothing is recorded.
3. **The approved boundary is recorded in the component inventory**, and that document's scope statement is widened (§9).
4. **§12.1 is closed only by steps 1–3 together.** Approval of ARCH-PROPOSAL-007 alone does **not** close it: the boundary must be both established and recorded.
5. The Owner then decides the contract lifecycle separately. Satisfying §12.1 does not imply approval.
6. Only after **both** lifecycle gates are cleared — §12.1 (boundary established and recorded) **and** ADR-STD-001 §6 (contract approved): create the CMake target, header, and source, and wire the declared edges.
7. Verify the declared graph against the actual graph (`cmake --graphviz`), as ARCH-PROPOSAL-006 did.

---

## 8. Enforcement level — what a CMake declaration does and does not deliver

This section exists because the requirement in ADR-CONTRACT-003 §2.4 is stronger than a declared dependency can satisfy on its own.

### 8.1 What `PRIVATE` achieves

It records the repository as an **internal dependency** of the Task Management component in the declared build graph. This satisfies ADR-STD-001 §2 ("MUST be consistent with the build dependency graph") and satisfies ADR-CONTRACT-003 §2.4 **at the graph level**.

### 8.2 What `PRIVATE` does not achieve

It does **not** achieve include-level encapsulation. Because `adr_core` exports `${src}` as `PUBLIC` (§2.2) and `${src}` contains `repo/*.hpp`, any target linking `adr_task_management` can still include the repository and adapter headers.

ADR-STD-001 §2 closes the door on treating names as privacy:

> The distinction between public interfaces and private implementation details is determined by architectural component boundaries and declared dependencies, **not merely by file names, directory structure, C++ access specifiers, or namespace names.**

So neither the namespace `adr::app` nor the directory `src/app/` creates privacy by themselves.

At link level the position is partial rather than clean: for a STATIC target, CMake records a `PRIVATE` dependency as `$<LINK_ONLY:...>`, so consumers still link `adr_repo_api` and `adr_core`, while concrete adapters are linked only when explicitly linked. In a single executable where the wiring target links both the component and an adapter, the repository symbols are present in the binary.

### 8.3 Consequence for ADR-CONTRACT-003 §2.4 — an Owner decision, not this document's

§2.4 prescribes a mechanism and then defers its realization:

> the component inventory and the CMake dependency graph **must make** the Repository an internal dependency… **How that structural enforcement is realized** — the concrete component boundary, its declared dependencies, and the CMake edges — **is a Level 4 task**; this contract states the requirement and **defers its structural realization**.

Option D implements the prescribed mechanism. Whether that satisfies the words "must be ensured structurally" is **not for this document to decide**. Two readings, with their consequences:

| Reading | §2.4 status | Consequence |
|---|---|---|
| The prescribed mechanism **is** the structural enforcement | **met**, with the residual gap recorded | §2.4 satisfied; encapsulation stays deferred |
| "Structurally" requires mechanical isolation of headers | **not met** until encapsulation lands | encapsulation becomes a precondition, not a deferred hardening |

This document asserts neither reading. It records both and refers the choice to the Project Owner (OQ-2).

Note that this question is **separate from §12.1**. §12.1 requires namespace, type, and permitted dependencies; it does not mention encapsulation. A finding on §2.4 does not by itself ungate or regate the contract lifecycle.

### 8.4 Two honest options

- **(a)** adopt the include encapsulation together with this boundary; or
- **(b)** adopt Option D now and record the encapsulation as a **separate deferred hardening**, citing ARCH-PROPOSAL-006 §8.3 and `repository-abstraction-implementation-task.md` §9.3.

**Recommended: (b)** — but only under the first reading of §8.3, and only as an Owner decision. On proportionality grounds (Level 4 §4.6), and because the encapsulation is a repository-layer change with its own blast radius across every `core/...` and `repo/...` include. If the Owner adopts the second reading of §8.3, (b) does not satisfy §2.4 and (a) becomes necessary.

If (b) is chosen, the component inventory **must state the residual gap explicitly**, so that it is visible and is not presented as closed. Presenting `PRIVATE` as if it forbade consumers from reaching the repository would repeat, in a new document, exactly the substitution that ADR-CONTRACT-003 §2.4 warns against.

---

## 9. Component inventory and documentation changes needed

All of the following require explicit Owner authorisation. None is performed by this document.

- **`docs/architecture/component-boundaries.md`** — add `adr_task_management` as a component row with its responsibility, owned files, and declared edges; extend the dependency graph and the Invariants list. **Note:** the document currently opens by scoping itself to "the component inventory for the ADR **repository layer**". Its scope statement must be widened, or a new section added. This is a change to an existing document and is a decision in itself.
- **`docs/implementation/implementation-inventory.md`** — §7 build-structure table and dependency list; §10 rows for "Application-level Task Management" and "Controlled application-facing Task operations" stay **Not implemented** until code exists; §11 gap section updated only when implementation lands.
- **ADR-CONTRACT-003 §12.1** — stays **unmet** until the boundary is both established (this proposal approved) and recorded (inventory updated). Approval of this proposal alone does **not** ungate the contract.
- **Level 4 placement** — the boundary is a Level 4 design decision. `docs/architecture/adr-level-4-detailed-design.md` is a **methodology** document and contains no element-level design; the boundary decision does not belong inside it. The ARCH-PROPOSAL-006 precedent records an element-level boundary decision as a proposal-plus-task pair in `docs/architecture/`. Confirm the intended destination before writing (OQ-9).

---

## 10. What was NOT changed

No production code, no CMake file, no header, no `#include`, no test, no contract status, no Level 1/2/3/4 document, no ADR-STD-001, no ADR-CONTRACT-001 or ADR-CONTRACT-002, no `component-boundaries.md`, no `implementation-inventory.md`, and no open-architecture-questions record was modified in the course of preparing this proposal. The repository remains at commit `9a047ca` with a clean tracked tree.

---

## 11. Consistency with ADR-STD-001

- **§2** — a component is "an independently identifiable architectural unit, normally represented by a CMake build target"; declared boundaries "MUST be documented in the component inventory or equivalent architectural records and MUST be consistent with the build dependency graph"; every cross-component dependency "MUST either be covered by an approved contract or be explicitly identified as an architectural violation". This proposal declares the boundary; the contract that governs it (ADR-CONTRACT-003) is at `Owner Review`, so the dependency is **not yet** covered by an approved contract — which is precisely why §12.1 gates it.
- **§2** — public/private is determined by declared dependencies, not by names or directories. Reflected in §8.2.
- **§9** — Tier 2 proportionality. Option E is declined on proportionality grounds; the specification depth of ADR-CONTRACT-003 is unchanged by this proposal.
- **§10.1** — the Project Owner is the ultimate authority for approving supported interface contracts and for classification decisions. This document is advisory evidence only and confers no approval.

---

## 12. Open questions

Each question is recorded with its current state. **OQ-1 and OQ-2 were resolved by the Project Owner on 2026-12-07**, and **OQ-3, OQ-4, OQ-6, OQ-7 and OQ-12 were resolved by the Project Owner on 2026-12-12** (decisions D1–D5 for OQ-3/4/6/12; OQ-7 by the already recorded Owner confirmation of the component identity; proposal recorded at `strata-design-proposal-2026-12-12.md`, implementation record in `component-boundaries.md`); they are marked as such. The OQ-1 assembly-place condition was subsequently resolved by the Project Owner on 2026-12-13 (ARCH-PROPOSAL-008 D3; see the OQ-1 row and `component-boundaries.md`). Every other question remains open and is not presented as resolved.

| ID | Question | Why it matters |
|---|---|---|
| **OQ-1** | **Injection point — RESOLVED by Owner, 2026-12-07.** Who constructs `TaskManagement`, and how is the `TaskRepository` supplied? | **Resolved in two parts.** *Injection contract:* option **A1** accepted — the constructor takes a non-owning `TaskRepository&`. Task Management may store the reference but does not acquire ownership, does not extend its lifetime, does not destroy it, and does not transfer it. ADR-CONTRACT-003 §13 is read as a limit on ownership transferred **through contract operations**, not as a bar on constructor injection; the repository's lifetime must nevertheless outlive Task Management. Constructor details and lifetime are Level 4. *Assembly place:* **deferred by this proposal; RESOLVED 2026-12-13 (ARCH-PROPOSAL-008 D3)** — "The composition and injection point for Task Management remain open and will be determined when an actual application composition context is established." No Composition Root was introduced by this proposal, and it was not added to the inventory. **Assembly-place resolution (2026-12-13):** the composition context has been established — the initial Composition Root is `adr_task_execution` (boundary recorded in `component-boundaries.md`; target not created). The deferral condition is satisfied by this recording. **The earlier claim that OQ-1 blocked §12.1 was withdrawn:** the component's permitted dependencies follow from the injection contract, not from the assembly place, so §12.1 is not gated by it. |
| **OQ-2** | Include encapsulation: adopt now, or keep deferred per §8.4? — **RESOLVED by Owner, 2026-12-07.** | **Option M1 accepted** — per-component include roots as mechanical support for the declared boundary, with the inventory and dependency graph remaining the normative mechanism under §2.4. No change to the approved ADR-CONTRACT-001; adapter headers are **not** isolated at this stage. The residual limitation is recorded explicitly rather than presented as closed. Execution is recorded in `include-root-m1-task.md` §9. |
| **OQ-3** | **Concrete result types — RESOLVED by Owner, 2026-12-12 (decision D2).** ADR-CONTRACT-003 §4.4 marks them provisional and defers them to Level 4. | **Resolved (RT-1).** Operation-specific result structs — `CreateResult`, `GetResult`, `TransitionResult` in namespace `adr::app` — carrying the contract-named outcome kinds of ADR-CONTRACT-003 §4.4/§6.1; ID validation is Task Management-local (no `adr_core` change). Related decision **D4 (F-3 Reading A)**: an invalid `proposedNextStatus` is rejected with `std::invalid_argument` regardless of whether a Task with the given ID exists. Implemented in commit `9bf20f2`; independent STRATA verification PASS. See the implementation record in `component-boundaries.md`. |
| **OQ-4** | **Clock injection mechanism — RESOLVED by Owner, 2026-12-12 (decision D3, K0).** ADR-CONTRACT-003 §7.3 defers it to Level 4 while keeping the determinism requirement binding. | **Resolved (K0): no clock injection; no `adr_core` change.** Timestamps come from the existing domain mechanism; contract tests assert only equality and relational properties of timestamps, never absolute values. Implemented in commit `9bf20f2`; independent STRATA verification PASS. |
| **OQ-5** | Ordering of ADR-CONTRACT-003 §12.1 against the Level 4 §6.2 sufficiency criterion. §6.2 requires "required contracts… passed the applicable approval lifecycle", while §12.1 forbids that approval until the boundary exists. | Read literally the two conditions interlock. The intended reading is an ordering — boundary, then recording, then contract approval, then remaining sufficiency, then implementation — but it should be stated once, explicitly. |
| **OQ-6** | **Verification design — RESOLVED by Owner, 2026-12-12 (decision D5).** ADR-CONTRACT-003 §10 lists properties; Level 4 §3.7 requires a verification design. | **Resolved: the approved verification approach, as implemented and independently verified.** Contract test suite T1–T10 plus an InMemory smoke test (`tests/task_management_test.cpp`), boundary probes P1–P4 executed on the actual target, out-of-tree build with strict compiler flags. Independent STRATA verification: **PASS** (Owner acceptance, 2026-12-12). Scope note: the Repository strong-guarantee properties (ADR-CONTRACT-001 §6.2/§6.3) are source-verified, not runtime fault-injected into a real adapter. |
| **OQ-7** | **Namespace `adr::app` — RESOLVED by Owner, 2026-12-12.** | **Confirmed: namespace `adr::app`, primary type `adr::app::TaskManagement`.** The component identity was established 2026-12-10, confirmed by the Owner verdict of 2026-12-11, and recorded in `component-boundaries.md`; the contract approval of 2026-12-12 confirmed the namespace. The implementation (commit `9bf20f2`) uses the recorded identity. No expansion of the decision beyond the established identity. |
| **OQ-8** | Proposal numbering. No proposal registry exists in the repository; `007` is assigned by continuation of ARCH-PROPOSAL-006. | Confirm or reassign before the document is committed. |
| **OQ-9** | Destination of the Level 4 boundary record. | See §9. The methodology document is not the place; the precedent suggests a proposal-plus-task pair in `docs/architecture/`. |
| **OQ-10** | Shape of the follow-up task. A CMake target with a declared type is arguably the beginning of implementation, which §12.1 forbids before contract approval. The precedent (ARCH-PROPOSAL-006) could do build-only wiring because the abstraction already existed in code; here nothing exists. | Determines whether the follow-up is a **boundary-establishment and recording task** (no code, no target) or a build-skeleton task. Recommendation: the former. |
| **OQ-11** | Tier 2 classification of ADR-CONTRACT-003 §0 still awaits Owner confirmation. | **Fully independent of this proposal.** Tier classification is Owner authority under ADR-STD-001 §10.1 and is not a consequence of the component boundary. Recorded here only so it is not lost; it must not be bundled with, or inferred from, approval of the boundary. |
| **OQ-12** | **Option B is not excluded (§4 B) — RESOLVED by Owner, 2026-12-12 (decision D1).** Does Task Management require compiled code, or is a header-only realization acceptable? | **Resolved: STATIC realization.** CMake target `adr_task_management` is STATIC; dependencies `PUBLIC adr_core`, `PRIVATE adr_repo_api`. Dependency isolation verified on the actual target: probe P2 (a consumer TU linking only `adr_task_management` cannot include `task_repository.hpp` — `file not found`) and probe P3 (positive consumer probe compiles and links without any repository header); probe P4 recorded the link-level reference (no compile access, no link artifact). Commit `9bf20f2`; independent STRATA verification PASS. |

---

## 13. Governance

This document is a **proposal**. It confers no approval and changes no status. Under ADR-STD-001 §10.1 the Project Owner holds final approval authority, and "Recommendations, reviews, and verification reports from agents are advisory evidence. They do not constitute approval."

No ADR number is assigned. ADR-STD-001 is not amended. ADR-CONTRACT-003 is not advanced.

---

*Proposed for Project Owner decision. Advisory only.*
