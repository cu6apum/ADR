# Architecture Proposal — TaskRepository Abstraction Ownership

- **Document ID:** ARCH-PROPOSAL-006 (approved decision; not yet recorded as an ADR)
- **Status:** **Approved** — approved by the Project Owner on 2026-12-02 (ADR-STD-001 §10.1); this document records the decision, no ADR number is assigned
- **Date:** 2026-12-02
- **Applies to:** ADR-CONTRACT-001 (`TaskRepository`, Tier 2 supported interface), ADR-STD-001 §2 / §5 / §9, ADR-001
- **Scope:** CMake target graph, include boundaries, and component ownership of the `adr::repo::TaskRepository` abstraction. This document records an **approved architectural decision**; it implements nothing, and no production code, CMake, tests, headers, ADR-STD-001, or ADR-CONTRACT-001 are changed by it. A separate implementation task carries out the build changes (`docs/architecture/repository-abstraction-implementation-task.md`).

---

## 1. Context

`TaskRepository` is a **Tier 2 supported interface** (ADR-STD-001 §9) with a documented contract (ADR-CONTRACT-001). It is implemented by two interchangeable adapters — `InMemoryTaskRepository` and `SQLiteTaskRepository` — which must both satisfy the same shared contract test.

The abstraction is currently declared in `src/repo/task_repository.hpp` and associated with the `adr_repo` component in the current project structure. It has no translation unit (§2.3) and is not compiled independently. No target lists `task_repository.hpp` as a compilation source — the current `adr_repo` target lists only `in_memory_task_repository.cpp` — so the abstraction is reachable only through `adr_core`'s PUBLIC include directory (`${src}`), which exposes the entire `src` tree. Its ownership and exposure are therefore determined solely by that include-path configuration, not by any target listing the header. The SQLite adapter implements the same interface but does **not** declare a dependency on the abstraction's component; it obtains access to the header incidentally through `adr_core`'s PUBLIC include directory. This makes the actual dependency graph inconsistent with the intended component boundaries, and it inverts a subtle ownership relationship: the InMemory implementation co-locates with — and thereby effectively *owns* — the abstraction it is only meant to *implement*.

This document proposes how the CMake target graph and component ownership should represent the shared dependency so that component boundaries are consistent with the build graph (ADR-STD-001 §2). The primary, minimal correction requires **no change to any include directive or the physical header layout**; a stronger, mechanical encapsulation hardening is described separately as a larger optional change (see §8).

---

## 2. Investigation (inspected directly on 2026-12-02; not taken from prior reports)

Files and graph inspected directly:
- `CMakeLists.txt` (full);
- `src/repo/task_repository.hpp`, `in_memory_task_repository.hpp`, `sqlite_task_repository.hpp`;
- `src/core/task.hpp`, `src/core/task.cpp`;
- `tests/repository_contract.hpp`, `tests/in_memory_repository_test.cpp`, `tests/sqlite_repository_test.cpp`;
- `src/main.cpp`;
- an out-of-tree build (`/tmp/adr_build`) and `ctest` as a green baseline (3/3 suites pass, zero warnings). Artifacts live outside the repository.

### 2.1 Dependency structure (verified)
- The abstraction (`TaskRepository`, `RepositoryError`, `StorageError`) is declared in `src/repo/task_repository.hpp` and associated with the `adr_repo` component in the current structure. It has no translation unit (§2.3) and is not compiled independently; it depends **only** on `adr::core::Task` (`core/task.hpp`); it has no I/O and no external dependency.
- `adr_core`: builds `src/core/task.cpp`; `target_include_directories(adr_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)` — it exposes the **whole `src` tree** (`core/*.hpp` **and** `repo/*.hpp`) PUBLIC.
- `adr_repo`: builds `in_memory_task_repository.cpp`; links `adr_core` PUBLIC.
- `adr_sqlite_repo`: builds `sqlite_task_repository.cpp`; links `adr_core` PUBLIC + `SQLite::SQLite3` PRIVATE. It does **not** link `adr_repo`.
- Both adapter headers `#include "repo/task_repository.hpp"`. Because `adr_core` exposes the whole `src` tree PUBLIC, `adr_sqlite_repo` resolves `repo/task_repository.hpp` **transitively** through `adr_core`.
- `SQLiteTaskRepository` derives from `TaskRepository` and marks operations `override`, so the compiler verifies signature conformance — but that is not architectural ownership: it does not fail if the interface's owner changes or the header moves.
- The Application entry point (`src/main.cpp`) currently includes only `core/task.hpp`; it does **not** depend on `TaskRepository` today.

### 2.2 Include-root fact (verified — this constrains every layout below)
Every include in the codebase uses a `core/...` or `repo/...` prefix:
- production: `core/task.hpp`, `repo/task_repository.hpp`, `repo/in_memory_task_repository.hpp`, `repo/sqlite_task_repository.hpp`;
- tests: `core/task.hpp`, `repo/task_repository.hpp`, `repo/in_memory_task_repository.hpp`, `repo/sqlite_task_repository.hpp`.

The files physically live at `src/core/...` and `src/repo/...`. A compiler resolves `#include "core/task.hpp"` by searching each `-I` directory for a file named `core/task.hpp`. Therefore:
- include root `${src}` → resolves `${src}/core/task.hpp` ✓;
- include root `${src}/core` → looks for `${src}/core/core/task.hpp` ✗ (does not exist).

**The only include root consistent with the current `core/...` / `repo/...` directives is `${src}`** — the common parent of `core/` and `repo/`. A narrower root such as `${src}/core` or `${src}/repo` double-applies the prefix and fails to resolve. This is a property of the include style combined with the physical layout, not of any particular target: **any target that exposes `core/task.hpp` or `repo/task_repository.hpp` must expose `${src}`.**

### 2.3 The abstraction is header-only (verified)
`task_repository.hpp` was inspected for compiled implementation:
- `RepositoryError` — fully defined inline: a `std::move`-based constructor and an inline `[[nodiscard]] const char* what() const noexcept override`. No out-of-line definition, no `.cpp`.
- `StorageError` — fully defined inline: a `std::move`-based constructor delegating to `RepositoryError`. No out-of-line definition, no `.cpp`.
- `TaskRepository` — only declarations: a defaulted virtual destructor and three pure-virtual member functions. No definitions anywhere.

There is therefore **no translation unit** for the abstraction. An `INTERFACE` library is valid for it; a `STATIC` library would have no sources to compile. This is not an assumption — it follows from the inspected header.

---

## 3. The mismatch, stated precisely

Per ADR-STD-001 §2: *"Every cross-component dependency MUST either be covered by an approved contract or be explicitly identified as an architectural violation,"* and component boundaries *"MUST be consistent with the build dependency graph."*

`adr_sqlite_repo` consumes the `adr::repo::TaskRepository` abstraction but obtains access to its header incidentally through `adr_core`'s PUBLIC include directory. No dependency on the abstraction's owning component is declared; the header's availability is therefore not represented by the intended component dependency graph. There is no `adr_sqlite_repo` → `adr_repo` edge in the CMake graph — only incidental header visibility through `adr_core`. This is exactly the "one contract, interchangeable implementations enforced at the test/build level but not at the declared-dependency level" issue recorded in ADR-CONTRACT-001 §10.1. It is not a correctness bug today, but it is an unresolved boundary inconsistency that the standard requires to be made consistent or explicitly documented.

A related encapsulation smell: `adr_core` exposes the entire `src` tree PUBLIC, so `repo/*.hpp` is reachable through the domain component. This is a *consequence* of the include style in §2.2 (the root `${src}` necessarily contains `repo/`), not a defect that can be closed by a narrower include root without changing that include style.

---

## 4. Alternatives

### A. Move the abstraction into `adr_core`
- **Direction / layering:** the abstraction depends only on the domain, so layering is satisfied; `adr_core` already links nothing external.
- **Adapters independent:** yes (both already link `adr_core`).
- **Application Layer impact:** none today; the App Layer already links `adr_core`.
- **Header / target ownership:** requires moving `task_repository.hpp` and re-rooting its includes (`repo/...` → `core/...`) — a production/header change.
- **Build / test:** no link changes needed.
- **Concerns:** conflates the domain model with the storage abstraction (different responsibilities); ADR-CONTRACT-001 §10.1 already recommended *against* moving the header into `adr_core`; requires header moves and include refactors.

### B. Make `adr_sqlite_repo` depend on `adr_repo`
- **Direction / layering:** `adr_sqlite_repo` → `adr_repo` → `adr_core`.
- **Adapters independent:** **no.** `adr_repo` contains both the abstraction *and* the InMemory implementation, so SQLite would (transitively) depend on InMemory code it never uses.
- **Application Layer impact:** if the link is PUBLIC, the App Layer transitively pulls in InMemory; if PRIVATE, consumers of the abstraction (e.g. the shared contract test) must link `adr_repo` themselves.
- **Ownership:** the InMemory implementation would *own* the abstraction it only implements — inverted ownership.
- **Concerns:** couples SQLite to InMemory; violates "concrete adapters remain independent."

### C. Dedicated INTERFACE target for the abstraction — **RECOMMENDED**
- Introduce `adr_repo_api` as an **INTERFACE** library owning only the abstraction (`task_repository.hpp` + error types; no translation unit). It exposes the abstraction's include boundary via INTERFACE scope (root `${src}`, per §2.2) and links `adr_core` via INTERFACE scope.
- `adr_repo` and `adr_sqlite_repo` both link `adr_repo_api` PUBLIC.
- **Primary correction (mandatory, minimal, zero include changes):** `adr_sqlite_repo` now *declares* its dependency on the abstraction component instead of reaching it transitively through `adr_core`. This satisfies the ADR-STD-001 §2 "declared dependency" requirement.
- **Encapsulation hardening (optional, separate, larger):** mechanically preventing `adr_core` from exposing `repo/*.hpp` is **not achievable** with the current include style — the root must be `${src}`, which contains `repo/` (§2.2). Achieving it requires an include-style/layout refactor (prefix-free includes with per-component roots). That is a separate, larger change with its own tradeoffs; it is **not** part of the minimal fix and is described in §8.3.
- **Direction / layering:** `adr_core` ← `adr_repo_api` ← {`adr_repo`, `adr_sqlite_repo`}. Clean and symmetric: the abstraction is a neutral shared component above the domain and below both adapters.
- **Adapters independent:** yes — neither links the other; both depend only on the abstraction and the domain.
- **Application Layer impact:** none today; a future Application Layer that takes `TaskRepository&` links `adr_repo_api` explicitly.
- **Header / target ownership:** the abstraction gets its own declared component, consistent with ADR-STD-001 §2 ("a component is … normally represented by a CMake build target").
- **Build / test:** `adr_repo_tests` / `adr_sqlite_repo_tests` receive the abstraction transitively via their adapter; the shared contract still compiles. No behavior change and **no include-directive change**.
- **Future extensibility:** a third adapter links `adr_repo_api` the same way; no existing target needs to change.

### D. Leave as-is and document as an accepted violation
- **Concerns:** ADR-STD-001 §2 requires such a violation to be *explicitly identified*; the current state does not even document it. Accepting an undeclared, undiscovered dependency contradicts the standard. Rejected as a long-term state.

---

## 5. Recommendation

**Alternative C**, scoped to its minimal, achievable form: introduce `adr_repo_api` and make the shared dependency **declared**. This is the only option that (1) makes the dependency explicit and declared, (2) keeps the abstraction neutral so no implementer owns it, (3) keeps both adapters independent, and (4) requires no header moves, no include-directive changes, and no behavior/contract changes. A folds the abstraction into the domain (conflation + header moves); B couples SQLite to InMemory and inverts ownership; D accepts an undocumented violation.

The stronger encapsulation goal — mechanically hiding `repo/*.hpp` from `adr_core` — is achievable only via an include-style refactor (§8.3). It is a real improvement but a larger, separate change; it is presented as an optional future hardening, not merged into the minimal fix. Merging them would (a) inflate the scope of the primary correction and (b) conflate "declared dependency" (the architectural requirement) with "mechanical encapsulation" (a build-encapsulation goal that needs a different lever).

---

## 6. Target structure

### Current (built and verified 2026-12-02)
```
adr_core            PUBLIC include: ${src}   (core/*.hpp AND repo/*.hpp)   ← repo/*.hpp reachable through the domain
   │  PUBLIC
   ▲
adr_repo  (STATIC: InMemory)   PUBLIC ─▶ adr_core       (abstraction associated with this component; no TU of its own)
adr_sqlite_repo (STATIC: SQLite)   PUBLIC ─▶ adr_core
                                   PRIVATE ─▶ SQLite::SQLite3
                                    (finds repo/task_repository.hpp
                                     transitively via adr_core's ${src})

adr_repo_tests         PRIVATE ─▶ adr_repo
adr_sqlite_repo_tests  PRIVATE ─▶ adr_sqlite_repo, SQLite::SQLite3

Missing declared dependency: `adr_sqlite_repo` does not declare a dependency on the abstraction's component. There is no `adr_sqlite_repo` → `adr_repo` edge in the CMake graph; header visibility is incidental through `adr_core`'s PUBLIC include directory.

_Legend (applies to both diagrams): every edge — `──▶`, `▼`, or `→` — points from the **dependent** (the target that links/requires) to the **dependency** (the target that is linked/required). Thus `adr_repo ─▶ adr_core` means `adr_repo` links `adr_core`, and `adr_repo_api` → `adr_core` means `adr_repo_api` links `adr_core`. The inline arrows in §13.1.4 use the same convention (`A ← B` means `B` depends on `A`.)_
```

### Recommended (C)
```
adr_core            PUBLIC include: ${src}   (core/*.hpp AND repo/*.hpp — inherent to the include style, see §2.2)
   │  PUBLIC
   ▲
adr_repo_api        INTERFACE: task_repository.hpp + error types
   INTERFACE include: ${src}   (abstraction boundary)
   │  PUBLIC                          │  PUBLIC
   ▲                                  ▲
adr_repo (STATIC: InMemory)     adr_sqlite_repo (STATIC: SQLite)
   PUBLIC ─▶ adr_repo_api          PUBLIC ─▶ adr_repo_api
                                       PRIVATE ─▶ SQLite::SQLite3

adr_repo_tests         PRIVATE ─▶ adr_repo            (→ adr_repo_api → adr_core)
adr_sqlite_repo_tests  PRIVATE ─▶ adr_sqlite_repo, SQLite::SQLite3
                                            (→ adr_repo_api → adr_core)
```

Edges and why each exists:
- `adr_repo_api` **INTERFACE** → `adr_core`: the abstraction depends on `adr::core::Task`; every consumer of the abstraction needs the domain (and, where domain out-of-line methods are used, the `adr_core` library) transitively.
- `adr_repo` **PUBLIC** → `adr_repo_api`: InMemory implements the abstraction; its public header derives from `TaskRepository`.
- `adr_sqlite_repo` **PUBLIC** → `adr_repo_api`: SQLite implements the abstraction; its public header derives from `TaskRepository`.
- `adr_sqlite_repo` **PRIVATE** → `SQLite::SQLite3`: SQLite is a private implementation detail (PImpl) and must never leak to consumers.
- Both test targets **PRIVATE** → their adapter: tests instantiate the concrete adapter and need its public header.

Both adapters now declare the **same** dependency on the abstraction component; neither depends on the other. Because the include root is `${src}` for all of them (§2.2), the abstraction header remains transitively reachable via `adr_core` as well — the explicit link expresses *ownership and intent*, which is the ADR-STD-001 §2 requirement; it does not mechanically forbid the transitive path. Mechanical forbidding would require the §8.3 include-style refactor.

---

## 7. Implementation steps (for a subsequent task — **not done here**)

1. **Introduce `adr_repo_api` INTERFACE target.** Assign `task_repository.hpp` (+ error types) to it; add `target_include_directories(adr_repo_api INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)` and `target_link_libraries(adr_repo_api INTERFACE adr_core)`. (Root is `${src}`, per §2.2 — **not** `${src}/core` or `${src}/repo`.)
2. `adr_repo`: add `target_link_libraries(adr_repo PUBLIC adr_repo_api)`.
3. `adr_sqlite_repo`: add `target_link_libraries(adr_sqlite_repo PUBLIC adr_repo_api)`. Keep `SQLite::SQLite3` PRIVATE.
4. Verify out-of-tree build + `ctest` unchanged (3/3, no warnings); confirm every include still resolves via `${src}` and that `adr_sqlite_repo` still finds `task_repository.hpp`, now via `adr_repo_api`.
5. Update the component inventory (§9) to reflect the approved component boundary and dependency graph. Recording the decision as a formal ADR is a separate governance task; this proposal's status is already Approved and need not be raised again.

The optional encapsulation hardening (§8.3) is **not** in this minimal sequence; if pursued, it is a distinct task that additionally refactors the include style.

---

## 8. Include-root and header-layout analysis

### 8.1 Current layout (verified consistent)
All headers use `core/...` / `repo/...` prefixes and live under `src/`. The single include root that resolves every one of them is `${src}`. Every target that exposes these headers — `adr_core`, `adr_repo`, `adr_sqlite_repo`, and (in the recommended design) `adr_repo_api` — therefore exposes `${src}`. This is forced by the include style (§2.2), not a choice.

### 8.2 What the recommended design changes — and does not change
- **Changes:** the *declared* dependency. `adr_sqlite_repo` links `adr_repo_api` PUBLIC, so the abstraction's component is an explicit node in the graph, and `adr_repo_api` is the target whose purpose is to expose `task_repository.hpp`.
- **Does not change:** any `#include` line, the physical header locations, or the include root (`${src}` stays `${src}`). No include directive must be edited.

### 8.3 Mechanical encapsulation — optional, requires an include-style refactor
To *mechanically* prevent `adr_core` from exposing `repo/*.hpp`, the include style must change so that the domain's include root contains only domain headers. The consistent way to do that is **prefix-free includes with per-component roots**:
- domain: headers included as `task.hpp`, `adr_core` PUBLIC root `${src}/core`;
- abstraction: `task_repository.hpp` included as `task_repository.hpp`, `adr_repo_api` INTERFACE root `${src}/repo` (INTERFACE-links `adr_core` so `task.hpp` resolves); `task_repository.hpp`'s `#include "core/task.hpp"` becomes `#include "task.hpp"` (resolved via `adr_core`'s `${src}/core`);
- adapters: `in_memory_task_repository.hpp` / `sqlite_task_repository.hpp` included without the `repo/` prefix.

With that layout `adr_core` PUBLIC `${src}/core` no longer leaks `repo/*.hpp`, and the encapsulation requirement is enforced at the include level. **This is a broad but mechanical change**: it edits every `core/...` / `repo/...` include across `src/` and `tests/` and changes the public identity of the domain header (`core/task.hpp` → `task.hpp`). It is therefore a separate, larger change and is deliberately kept out of the minimal fix. (A fully purer separation would additionally relocate the abstraction header into its own directory so `${src}/repo` does not co-expose the concrete adapter headers; that is a further refinement.)

### 8.4 Target type and visibility (correctness)

Visibility scope must match the target type:

- `adr_repo_api` is an **INTERFACE** library (no translation unit, §2.3). It compiles nothing of its own, so `PUBLIC` scope — which also applies flags/paths to the target's *own* compile step — is meaningless for it. Its requirements use **INTERFACE** scope:
  - `target_include_directories(adr_repo_api INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)`;
  - `target_link_libraries(adr_repo_api INTERFACE adr_core)`.
  These re-export the include root and the domain dependency to *consumers* of `adr_repo_api` only; nothing is applied to `adr_repo_api` itself.
- `adr_repo` and `adr_sqlite_repo` are **STATIC** libraries. Their dependency on `adr_repo_api` uses **PUBLIC** scope:
  - `target_link_libraries(adr_repo PUBLIC adr_repo_api)`;
  - `target_link_libraries(adr_sqlite_repo PUBLIC adr_repo_api)`.
  For a STATIC library `PUBLIC` is valid and distinct: it applies to the adapter's own compilation (it includes/derives from the abstraction header) **and** propagates to consumers.
- `adr_core`, `adr`, and the test targets are unchanged and already use correct scopes (STATIC `PUBLIC` includes/links; executable and tests `PRIVATE`).

Rule of thumb: `PUBLIC` requires the target to link the dependency itself (it compiles against it); `INTERFACE` only re-exports what the target does not compile against. `adr_repo_api` does not compile against `adr_core` or its own include root, so `INTERFACE` is correct; the STATIC adapters do compile against the abstraction, so `PUBLIC` is correct.

---

## 9. Component inventory / documentation changes needed

- Document `adr_repo_api` as a new component in the component inventory (`docs/architecture/component-boundaries.md`, currently empty scaffolding), with its exact responsibility — **owning the supported `TaskRepository` abstraction contract, and neither concrete implementation** — its include boundary (`${src}`, exposing `task_repository.hpp`), and its two symmetric consumer edges.
- Describe both adapters as dependents of `adr_repo_api` and note their mutual independence (neither depends on the other).
- The Project Owner approved this decision on 2026-12-02. A subsequent governance task may record it as an ADR; **no ADR number is assigned here**, and ADR-STD-001 is not amended.
- ADR-CONTRACT-001 §10.1 stays **open** until the implementation task builds `adr_repo_api` and verification shows the declared ownership matches the actual build graph; it is not closed by this governance update.

---

## 10. What was NOT changed

No production code, CMake, tests, headers, ADR-STD-001, or ADR-CONTRACT-001 were modified. This document records an **approved decision**; the recommended structure is **not** implemented by it. The build baseline (`/tmp/adr_build`) is out-of-tree and not part of the repository. The recommended target graph has **not** been built or verified — only the current graph was.

> **Note (post-implementation clarity).** Every statement above that describes the recommended graph as "not implemented," "proposed," or "not built or verified" refers to the state of the project *at proposal time* (2026-12-02). The recommended architecture was subsequently implemented and verified through Tasks 006 and 007; see §13 for the outcome. This §10 record is preserved unchanged as the proposal's own scope statement.

---

## 11. Consistency with ADR-STD-001

- **§2:** gives the abstraction a declared component (a CMake target) whose boundary is consistent with the build graph, turning an undeclared dependency into a declared one. (The stronger, mechanical include-level encapsulation is a separate optional change per §8.3.)
- **§5:** the shared contract test remains executable against both adapters unchanged.
- **§9:** no change to the Tier 2 classification or to contract specification depth.
- **§10.1:** the Project Owner approved this decision on 2026-12-02 (status above). A subsequent task records it as an ADR; this document does not record it as an ADR and does not amend ADR-STD-001.

---

## 12. Change report

### 12.1 Corrections for the 2026-12-02 review (previous pass)
1. **Include-boundary hardening reclassified.** Narrowing `adr_core`'s include to `${src}/core` was stated as mandatory in the prior revision; that is retracted here because it is inconsistent with the include style (§2.2): `${src}/core` resolves `core/task.hpp` to a non-existent `${src}/core/core/task.hpp`. The mandatory correction is the **declared dependency via `adr_repo_api`** (achieved, minimal, zero include changes). Mechanical encapsulation is moved to §8.3 as an optional, larger change that requires an include-style refactor.
2. **Include-root analysis corrected (§2.2, §8).** The consistent include root is established as `${src}` for the current style; the earlier `${src}/core` / `${src}/repo` roots are removed.
3. **INTERFACE assumption verified (§2.3).** `RepositoryError`, `StorageError`, and `TaskRepository` are fully inline / pure-virtual with no translation unit, so an `INTERFACE` library is valid.
4. **Dependency graph refined (§6).** Includes `adr_core`, `adr_repo_api`, both adapters, and both test targets, with every edge labeled PUBLIC/PRIVATE and justified, and with the include root `${src}` shown explicitly.
5. **Component inventory ownership clarified (§9).** `adr_repo_api` owns the abstraction contract (not either implementation); both adapters are symmetric, independent dependents.
6. **Governance updated (§9, §10, §11).** Status raised from Proposed to Approved by the Project Owner on 2026-12-02; ADR-CONTRACT-001 §10.1 explicitly left open; no ADR number assigned; the component inventory is not modified by this update.

### 12.2 Correction for the 2026-12-02 include-path check (this pass)
7. **Verified every include directive against the proposed roots.** Confirmed (grep of `src/` and `tests/`) that all directives use the `core/...` / `repo/...` prefixes and that the files live under `src/`. Therefore the only consistent include root is `${src}`; the earlier `${src}/core` / `${src}/repo` claim was internally inconsistent and is removed. The proposal now states explicitly that (a) no include directive changes under the minimal fix, because `${src}` resolves every existing directive; and (b) mechanical encapsulation requires the prefix-free, per-component-root refactor described in §8.3.

### Open questions

The questions below were open at proposal time (2026-12-02). Their implementation status is recorded in the following section.

#### Resolved by implementation (2026-12-03)
- **API target name.** Settled as `adr_repo_api`.
- **Explicit vs transitive `adr_core`.** The implemented graph relies on transitivity: `adr_repo_api` INTERFACE-links `adr_core`, and neither adapter links `adr_core` directly. This matches the recommended edges.
- **Ownership and dependency structure.** Implemented exactly as Alternative C: `adr_repo_api` owns the abstraction (declared INTERFACE target), both adapters PUBLIC-link it, `adr_core` INTERFACE, SQLite PRIVATE, no direct adapter→`adr_core` edges, no adapter-to-adapter edge. Verified against the built CMake graph (§13).

#### Still deferred / open
- **Transitive reach vs mechanical encapsulation.** With the current include style, the explicit `adr_repo_api` link expresses ownership and intent (the ADR-STD-001 §2 requirement) but does not mechanically forbid reaching `task_repository.hpp` transitively via `adr_core`. If mechanical forbidding is required, the §8.3 include-style refactor must also be done — a separate decision with a broad-include-change tradeoff. Not done as part of the implementation.
- **Co-exposed concrete headers.** In the §8.3 layout, `${src}/repo` would co-expose the adapter headers with the abstraction; a purer separation would relocate the abstraction header into its own directory. Further refinement, out of scope for the minimal fix. The concrete adapter headers (`in_memory_task_repository.hpp`, `sqlite_task_repository.hpp`) remain physically in `src/repo/`, but are reachable through the same `${src}` include root as the abstraction header.

---

## 13. Implementation Outcome — 2026-12-03

The approved Alternative C was implemented through Tasks 006 and 007 and verified. This section records the outcome; it does not change the decision recorded above (§1–§12), which is preserved as the historical proposal.

### 13.1 What was implemented
1. **Option C implemented.** The `adr_repo_api` INTERFACE target now owns the `TaskRepository` abstraction and its error types (`RepositoryError`, `StorageError`); it is header-only (no translation unit, per §2.3) and is a compile-time architectural boundary, not a runtime dispatcher.
2. **Task 006** established `adr_repo_api` and the adapter dependencies: `adr_repo` and `adr_sqlite_repo` both PUBLIC-link `adr_repo_api`; `adr_repo_api` INTERFACE-links `adr_core`; `SQLite::SQLite3` stays PRIVATE to `adr_sqlite_repo`.
3. **Task 007** removed the redundant direct adapter→`adr_core` edges (`adr_repo` and `adr_sqlite_repo` no longer link `adr_core` directly); the abstraction's dependency on the domain now flows exclusively through `adr_repo_api`.
4. **The resulting dependency graph matches the approved architecture** (§6, Recommended (C)): `adr_core` ← `adr_repo_api` ← {`adr_repo`, `adr_sqlite_repo`}, with no adapter-to-adapter edge and no direct adapter→`adr_core` edge.
5. **Physical header location and include directives unchanged.** `task_repository.hpp` remains at `src/repo/task_repository.hpp`; the include root stays `${src}`; no `#include` directive was edited (confirmed: the `src/repo/` tree still contains `task_repository.hpp`, `in_memory_task_repository.hpp`, `sqlite_task_repository.hpp`).
6. **Mechanical include encapsulation remains deferred.** The §8.3 include-style refactor was not performed; `adr_core` still exposes `${src}` (and therefore `repo/*.hpp`) as an inherent consequence of the include style (§2.2).
7. **Concrete adapter headers remain physically separate files in `src/repo/`, but are reachable through the same `${src}` include root as the abstraction header.** `in_memory_task_repository.hpp` and `sqlite_task_repository.hpp` are still physically in `src/repo/`; the implementation did not relocate or merge them.

### 13.2 Build and test evidence (previously reported)
These results are cited from the Tasks 006/007 verification reports and were **not** re-run in this pass:
- clean out-of-tree CMake configure and build;
- strict compiler flags (`-Wall -Wextra -Wpedantic -Wconversion -Wshadow`);
- zero compiler warnings and zero errors;
- `ctest` 3/3 suites passed;
- full `adr_tests` suite 251/251 checks passed;
- the CMake dependency graph was inspected (Graphviz / equivalent) and confirmed to match §6 Recommended (C).

### 13.3 Governance
- The decision remains **Approved** (Project Owner, 2026-12-02). This section records the implementation outcome; it does not re-approve the decision.
- No ADR number was assigned. Recording this decision as a formal ADR is a separate governance task.
- ADR-STD-001 was not amended, and no other file was changed by this proposal.
