# Implementation Task — `adr_repo_api`: TaskRepository Abstraction Ownership

- **Bases on:** ARCH-PROPOSAL-006 (Approved by the Project Owner, 2026-12-02; not yet recorded as an ADR).
- **Status:** Implemented and verified (2026-12-03; Tasks 006 and 007). §0–§8 below are preserved as the historical implementation plan; §9 records the implementation outcome.
- **Scope:** CMake build integration of the `adr_repo_api` INTERFACE target; component-inventory update; build/test verification. This task changes **only** build wiring and architecture documentation. It does **not** change the domain model, the repository interface, any header, any `#include`, production behavior, `ADR-STD-001`, or `ADR-CONTRACT-001`.

---

## 0. Guardrails (read first)

- Do **not** move, rename, edit, or delete any header, and do **not** change any `#include`.
- Do **not** change `Task`, `TaskRepository`, `InMemoryTaskRepository`, `SQLiteTaskRepository`, or any of their behavior/signatures.
- Do **not** change `ADR-STD-001` or `ADR-CONTRACT-001`. Leave `ADR-CONTRACT-001 §10.1` **open** until step 7 confirms the declared ownership matches the actual build graph.
- Build **out-of-tree** (for example `/tmp/adr_build_adr_repo_api`). Do **not** create build artifacts inside the repository.
- Do **not** commit or push.

---

## 1. Inspect before editing — establish target type from evidence

Review the current `CMakeLists.txt` and the exact source/header listings of the relevant targets:

- `adr_core`: builds `src/core/task.cpp`; domain headers under `src/core/`.
- `adr_repo`: builds `src/repo/in_memory_task_repository.cpp`; headers under `src/repo/`.
- `adr_sqlite_repo`: builds `src/repo/sqlite_task_repository.cpp`; headers under `src/repo/`.

Then inspect `src/repo/task_repository.hpp` and confirm there is **no** translation unit for the abstraction: `TaskRepository`, `RepositoryError`, and `StorageError` are declared and defined inline, and there is no `.cpp` for the abstraction.

**Conclusion from inspection:** `adr_repo_api` must be an **INTERFACE** target (no sources to compile). The work assigns a header to a new target's listing — it does **not** move a compiled translation unit. If inspection ever showed a `.cpp` for the abstraction, this task would change accordingly; until then, do not claim that a compiled unit is moved.

---

## 2. Add the `adr_repo_api` INTERFACE target

```cmake
add_library(adr_repo_api INTERFACE)
target_include_directories(adr_repo_api INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(adr_repo_api INTERFACE adr_core)
target_compile_features(adr_repo_api INTERFACE cxx_std_20)
```

- Use **INTERFACE** scope on every command. An INTERFACE library compiles nothing of its own, so `PUBLIC` scope (which also applies to the target's own compile step) is meaningless here.
- The include root stays `${src}` (ARCH-PROPOSAL-006 §2.2 / §8.1). Existing `core/...` and `repo/...` includes keep resolving unchanged — no `#include` is edited.
- `adr_core` is linked **INTERFACE** (re-exported): the abstraction depends on `adr::core::Task`, so every consumer of the abstraction needs the domain transitively.

---

## 3. Wire the two independent dependency edges

```cmake
# adr_repo (STATIC)
target_link_libraries(adr_repo PUBLIC adr_repo_api)
# adr_sqlite_repo (STATIC)
target_link_libraries(adr_sqlite_repo PUBLIC adr_repo_api)
```

- Both concrete adapters depend on `adr_repo_api` **independently**; neither adapter depends on the other.
- `PUBLIC` on the STATIC adapters is correct and distinct: each adapter compiles against the abstraction header and propagates it to its consumers.
- Preserve `adr_sqlite_repo`'s existing `PRIVATE SQLite::SQLite3` unchanged. Do not add transactions, WAL, threading, or new dependencies.

---

## 4. Confirm existing targets are intact

Verify that `adr_core`, `adr_repo`, `adr_sqlite_repo`, the `adr` executable, and the three test targets keep their existing visibility and still build and link. No target may newly depend on another adapter.

---

## 5. Update the component inventory

Edit `docs/architecture/component-boundaries.md` (currently empty scaffolding) to record:

- New component **`adr_repo_api`**: owns the supported `TaskRepository` abstraction contract and its error types, **neither** concrete implementation; include boundary `${src}` exposing `task_repository.hpp`; INTERFACE-links `adr_core`.
- `adr_repo` and `adr_sqlite_repo` as symmetric, **independent** dependents of `adr_repo_api`.
- The approved dependency graph (matching ARCH-PROPOSAL-006 §6).

Do not modify `ADR-STD-001` or `ADR-CONTRACT-001` here.

---

## 6. Build and test verification

- Clean out-of-tree CMake configure + build with strict flags:
  `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`. Expect **zero** warnings.
- Run `ctest` (all existing suites must pass). No new tests are required: the shared contract already runs against both adapters, and this task changes only build wiring.
- Directly run each of the three test executables and report pass/fail.

---

## 7. Verify declared ownership matches the build graph

Inspect the resolved dependency graph (for example via `cmake --graphviz=<file>` or `cmake --inspect-graph`) and confirm:

- `adr_sqlite_repo` has a **declared** edge to `adr_repo_api` (not only a transitive reach through `adr_core`).
- `adr_sqlite_repo` does **not** depend on `adr_repo` (InMemory stays out of SQLite).
- `adr_core` is reachable from both adapters only through `adr_repo_api`.
- No adapter depends on another adapter.

Record the graph evidence in the final report. `ADR-CONTRACT-001 §10.1` remains **open** until this check passes.

---

## 8. Focused diff and report

- Present `git diff -- CMakeLists.txt` and `git diff -- docs/architecture/component-boundaries.md`.
- Report: zero warnings; `ctest` results; direct-test results; and the dependency-graph inspection result from step 7.
- Reconfirm that `ADR-CONTRACT-001 §10.1` is still open and that no header, include, domain, interface, `ADR-STD-001`, or `ADR-CONTRACT-001` change was made.

## 9. Implementation Outcome — 2026-12-03

The work described in §0–§8 was implemented and verified through **Task 006** (which introduced the `adr_repo_api` INTERFACE target and the two adapter dependency edges) and **Task 007** (which removed the redundant direct adapter→`adr_core` edges and normalized the CMake graph). This section records the result and does not alter the plan above.

### 9.1 Acceptance criteria met
- `adr_repo_api` is an **INTERFACE** target owning the `TaskRepository` abstraction and its error types (`RepositoryError`, `StorageError`); it has no translation unit and is a compile-time architectural boundary, not a runtime dispatcher.
- `adr_repo_api` **INTERFACE**-links `adr_core`.
- `adr_repo` and `adr_sqlite_repo` each independently **PUBLIC**-link `adr_repo_api`; neither adapter depends on the other.
- `SQLite::SQLite3` remains a **PRIVATE** dependency of `adr_sqlite_repo`.
- There are **no** direct `adr_repo`→`adr_core` or `adr_sqlite_repo`→`adr_core` edges and **no** edge between the two adapters; `adr_core` is reachable from both adapters only through `adr_repo_api`.
- The `adr` application target remains independent of `adr_repo_api`.
- The resolved build graph carries a **declared** `adr_sqlite_repo` → `adr_repo_api` edge (not only a transitive reach through `adr_core`).
- The physical header location (`src/repo/task_repository.hpp`) and all existing `#include` directives were **not** changed.

### 9.2 Verification evidence (previously reported by Tasks 006/007 — not rerun here)
These results are cited from the Tasks 006/007 verification reports and were **not** re-run during this documentation-only task:
- Clean out-of-tree CMake configure + build with strict flags (`-Wall -Wextra -Wpedantic -Wconversion -Wshadow`): zero compiler warnings/errors.
- `ctest`: 3/3 suites passed.
- `adr_tests`: 251/251 checks passed.
- Both adapters passed the shared repository contract tests.
- Dependency-graph inspection (Graphviz / equivalent) confirmed the intended target relationships, including the declared `adr_sqlite_repo` → `adr_repo_api` edge and the absence of adapter-to-adapter and direct adapter-to-`adr_core` edges.
- **Per-executable passes (§6 criterion).** All three test executables pass. `adr_tests` reports 251/251 internal checks; `adr_repo_tests` and `adr_sqlite_repo_tests` pass the shared repository contract tests. These per-executable results are confirmed through `ctest` (3/3), which runs each executable through the harness; the available Tasks 006/007 reports do not enumerate separate standalone direct-invocation logs for the two repository executables.

### 9.3 Deferred work
- **Mechanical include encapsulation** (the §8.3 include-style refactor from ARCH-PROPOSAL-006) remains **deferred**: the current include style still exposes `repo/*.hpp` through `adr_core`'s `${src}` root. This was intentionally kept out of the minimal fix.
- `ADR-CONTRACT-001 §10.1` is governed by that contract's own lifecycle and is out of scope for this task; this document does not change its status.

---

## Stop

Deliver the focused diff and the verification report. Stop; do not commit or push.
