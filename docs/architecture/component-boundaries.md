# Component Boundaries — ADR Repository Layer

This document is the component inventory for the ADR repository layer. It records
the ownership and dependency boundaries between the CMake targets that implement
the `adr::repo::TaskRepository` abstraction.

## Components

| Target | Type | Responsibility | Owns |
|--------|------|----------------|------|
| `adr_core` | STATIC | Domain model: `adr::core::Task`, `TaskStatus`, transitions. No I/O, no external dependencies. | `src/core/*` |
| `adr_repo_api` | INTERFACE | The supported `TaskRepository` abstraction and its error types (`RepositoryError`, `StorageError`). Header-only; no translation unit. **Owns the contract, neither implementation.** | `src/repo/task_repository.hpp` |
| `adr_repo` | STATIC | InMemory implementation of `TaskRepository`. | `src/repo/in_memory_task_repository.{hpp,cpp}` |
| `adr_sqlite_repo` | STATIC | SQLite implementation of `TaskRepository` (PImpl; SQLite types stay private). | `src/repo/sqlite_task_repository.{hpp,cpp}` |
| `adr` | EXECUTABLE | Application entry point. Depends only on the domain. | `src/main.cpp` |
| test targets | EXECUTABLE | Shared contract + adapter-specific tests. | `tests/*` |

## Component boundary of `adr_repo_api`

`adr_repo_api` is the component that owns the `TaskRepository` abstraction contract.
It is **not** an implementation: it contains no code and no translation unit. Both
concrete adapters (`adr_repo`, `adr_sqlite_repo`) depend on it independently; neither
adapter depends on the other.

The directly declared include roots are narrowed to the corresponding source
subdirectories: `${src}/core` for `adr_core` and `${src}/repo` for `adr_repo_api`.
Other targets receive the required roots transitively through their declared
dependencies. The abstraction header is reachable through `${src}/repo`; the remaining
adapter-header exposure is described below.

**Residual limitation.** `${src}/repo` still contains the abstraction header **and**
both adapter headers, so a target that links `adr_repo_api` can still reach the adapter
headers. This is **consciously deferred isolation, not an achieved goal**; adapter-to-
adapter header isolation remains open and is not provided by the current roots.

## Dependency graph

Dependency convention: every arrow points from the **dependent** (the target that links or requires) to the **dependency** (the target that is linked or required). Both symbols follow it: `▲` points from the lower target up to the one above it, and `──▶` points left to right.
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

Edge semantics (verified via `cmake --graphviz`):

- `adr_repo_api → adr_core`: **Interface** — the abstraction depends on the domain and re-exports it.
- `adr_repo → adr_repo_api`: **Public** — InMemory implements the abstraction; its public header derives from `TaskRepository`.
- `adr_sqlite_repo → adr_repo_api`: **Public** — SQLite implements the abstraction; its public header derives from `TaskRepository`.
- `adr_sqlite_repo → SQLite::SQLite3`: **Private** — SQLite is a private implementation detail (PImpl) and never leaks to consumers.
- `adr_repo_tests → adr_repo`, `adr_sqlite_repo_tests → adr_sqlite_repo` and `adr_sqlite_repo_tests → SQLite::SQLite3`, `adr_tests → adr_core`, and `adr → adr_core`: **Private** — each target depends only on what it directly uses; test targets and the `adr` executable never depend on a sibling adapter.

## Invariants

- No adapter depends on another adapter.
- The abstraction is owned by `adr_repo_api`, not by either implementer.
- `SQLite::SQLite3` is private to `adr_sqlite_repo`.
- The `adr` application does not depend on `adr_repo_api` or either adapter.
- Physical header layout remains unchanged. Headers are not moved.
- Include-root configuration and include directives are intentionally changed under M1. Include paths now correspond to component boundaries.

## Related

- Architectural decision: [repository-abstraction-ownership.md](repository-abstraction-ownership.md) (Option C, approved).
- Implementation task: [repository-abstraction-implementation-task.md](repository-abstraction-implementation-task.md).
- Contract: [contracts/task-repository-contract.md](../contracts/task-repository-contract.md) (ADR-CONTRACT-001).
- Standard: [standards/interface-contract-standard.md](../standards/interface-contract-standard.md) (ADR-STD-001).
