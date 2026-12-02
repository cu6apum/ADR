# Implementation Task — `adr_repo_api`: TaskRepository Abstraction Ownership

- **Bases on:** ARCH-PROPOSAL-006 (Approved by the Project Owner, 2026-12-02; not yet recorded as an ADR).
- **Status:** Ready for implementation.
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

---

## Stop

Deliver the focused diff and the verification report. Stop; do not commit or push.
