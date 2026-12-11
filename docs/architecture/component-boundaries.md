# Component Boundaries — ADR

This document is the component inventory for ADR. It records architectural
components and their build boundaries: the ownership and dependency relationships
between the CMake targets that implement them. A component may be recorded before
its target exists — `adr_task_management` is such a case (boundary decided
2026-12-10, target not created). The repository layer (`adr::repo::TaskRepository`
abstraction and adapters) is implemented; the scope statement was widened on
2026-12-10 under Owner authorisation to cover application-layer components as they
are established; the repository-layer content is unchanged.

## Components

| Target | Type | Responsibility | Owns |
|--------|------|----------------|------|
| `adr_core` | STATIC | Domain model: `adr::core::Task`, `TaskStatus`, transitions. No I/O, no external dependencies. | `src/core/*` |
| `adr_repo_api` | INTERFACE | The supported `TaskRepository` abstraction and its error types (`RepositoryError`, `StorageError`). Header-only; no translation unit. **Owns the contract, neither implementation.** | `src/repo/task_repository.hpp` |
| `adr_repo` | STATIC | InMemory implementation of `TaskRepository`. | `src/repo/in_memory_task_repository.{hpp,cpp}` |
| `adr_sqlite_repo` | STATIC | SQLite implementation of `TaskRepository` (PImpl; SQLite types stay private). | `src/repo/sqlite_task_repository.{hpp,cpp}` |
| `adr_task_management` | open (OQ-12) | Controlled Task operations and lifecycle management (`adr::app::TaskManagement`): mediates permitted Task operations between consumers and the Domain and Repository; sole writer to the Repository on behalf of consumers (ADR-CONTRACT-003 §9). **Boundary decided 2026-12-10; not implemented — no target, no files.** | none yet (implementation form open) |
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

## Component boundary of `adr_task_management`

Established 2026-12-10 under Owner authorisation, on the basis of
ARCH-PROPOSAL-007 (option D) and the Owner direction of 2026-12-10. Component
identity — namespace `adr::app`, primary type `adr::app::TaskManagement` — confirmed
by the Owner verdict of 2026-12-11. The boundary is **decided and recorded; not
implemented** — no CMake target, header, source, or test exists for this component.
Creation of the target is gated by ADR-CONTRACT-003 §12.1 (satisfied by this
recording) **and** ADR-STD-001 §6 (contract approval, still pending: the contract is
at `Owner Review`).

**Group 1 properties — fixed by the boundary decision** (ARCH-PROPOSAL-007 §6):

| Property | Value |
|---|---|
| Namespace | `adr::app` |
| Primary type | `adr::app::TaskManagement` |
| Responsibility | controlled Task operations and lifecycle management; sole writer to the Repository on behalf of consumers |
| `adr_core` dependency | exists — Task Management returns `Task` by value and takes `TaskStatus` (ADR-CONTRACT-003 §4.3, §13) |
| `adr_repo_api` dependency | **exists — established.** The Repository abstraction is an internal, non-consumer-facing dependency of Task Management (ADR-CONTRACT-003 §2.4). The CMake visibility mechanism expressing it is **provisional** — see «Repository dependency: established fact, provisional mechanism» below |
| Concrete adapters | no dependency — the adapters remain interchangeable and independent of each other |

**Group 2 properties — implementation form, left open** (OQ-12 unresolved): CMake
target type, translation unit, header location, and source location are **not**
recorded. The component name `adr_task_management` follows from the component; its
target type and files are decided before implementation, not by this recording.

**Repository dependency: established fact, provisional mechanism, fixed invariant.**
Three parts must not be conflated (Owner review, 2026-12-11):

1. *Established architectural dependency:* Task Management depends on the Repository
   abstraction (`adr_repo_api`) as an internal, non-consumer-facing dependency. This
   holds whatever the implementation form turns out to be, and is part of the
   established boundary.
2. *Provisional CMake mechanism:* the working expression of that dependency is a
   `PRIVATE (LINK_ONLY)` edge, which is the correct form **for a STATIC target**. It
   is recorded as provisional, not final: if OQ-12 resolves in favour of a
   header-only (INTERFACE) realization, the dependency takes a different form, and
   that anticipated form **must itself be verified to preserve the invariant** — a
   plain INTERFACE dependency propagates its usage requirements, including include
   directories, and could therefore violate the invariant; the INTERFACE label alone
   guarantees nothing here. No alternative mechanism is chosen by this recording, and
   OQ-12 is **not** resolved. The visibility scope cannot be treated as finally
   established while the implementation form it depends on remains open; the boundary
   is recorded as established **with a provisional CMake expression**, not as closed
   in every detail.
3. *Fixed invariant the mechanism must preserve:* a consumer of Task Management does
   not receive the Repository as a compile or interface dependency through it (see the
   Invariants section). Whatever CMake form OQ-12 eventually selects, it must preserve
   this invariant, and that preservation must be demonstrated for the selected
   mechanism after the target is created. The M1 negative check is evidence for a
   candidate STATIC configuration, not proof for this component.

**Injection contract** (OQ-1, resolved by Owner 2026-12-07): the constructor takes a
non-owning `TaskRepository&` (option A1). Task Management may store the reference but
does not acquire ownership, extend its lifetime, destroy it, or transfer it. The
repository's lifetime must outlive Task Management. The assembly place is deferred —
no Composition Root element exists and none is introduced by this recording.

**Structural enforcement of the single-writer boundary** (ADR-CONTRACT-003 §2.4):

- *Graph level:* the declared edge `adr_task_management → adr_repo_api` records the
  Repository as an internal dependency of the component. What it guarantees is the
  absence of a consumer **compile/interface** dependency on the Repository through
  Task Management; a link-only reference may remain in a consumer's link interface
  (see the link-level nuance below and the Invariants section). Consistency with the
  **actual** build dependency graph (ADR-STD-001 §2) is **not yet established**: the
  target and this edge do not exist in CMake yet, and the correspondence must be
  verified with `cmake --graphviz` after the target is created and wired. The
  `PRIVATE (LINK_ONLY)` form is the **provisional** CMake expression of the
  established dependency (see above); the final form follows OQ-12 but must preserve
  the invariant below.
- *Include level (M1 evidence for a candidate mechanism):* the M1 negative check
  (`include-root-m1-task.md` §9.2), run on a reproduced probe configuration outside
  the repository, confirmed that a `PRIVATE` dependency of a STATIC library does not
  propagate its include root: the component's own translation unit can include
  `task_repository.hpp`, while a consumer that does not explicitly link
  `adr_repo_api` or an adapter cannot (`file not found`). This confirms the behaviour
  of **that configuration**; it does **not** prove the invariant for
  `adr_task_management` — the target does not exist, and OQ-12 leaves the
  implementation form open. Preservation must be demonstrated for whichever mechanism
  is selected, after target creation.
- *Link-level nuance:* a `PRIVATE (LINK_ONLY)` dependency of a STATIC library **can**
  remain present in a consumer's link interface for symbol resolution; what is not
  propagated are the include usage requirements. The enforced property is therefore
  the absence of transitive compile-time access to the Repository, not the absence of
  any transitive link reference. The invariant is stated accordingly.
- *Residual gaps, recorded not closed:* (1) a target that **explicitly** links
  `adr_repo_api` or either adapter receives the `${src}/repo` root and can reach the
  repository and adapter headers — this is the composition/wiring role, whose assembly
  place is deferred (OQ-1); such a target must be an authorised wiring point, not an
  ordinary consumer. (2) Adapter-to-adapter header isolation remains consciously
  deferred (Owner decision; see the residual limitation above). `PRIVATE` is **not**
  described as forbidding consumers from reaching the Repository; the gaps above are
  the honest statement of what the current configuration does and does not enforce.

## Dependency graph

Dependency convention: every arrow points from the **dependent** (the target that links or requires) to the **dependency** (the target that is linked or required). Both symbols follow it: `▲` points from the lower target up to the one above it, and `──▶` points left to right.
```
adr_core  (STATIC)
   ▲  INTERFACE
adr_repo_api  (INTERFACE: TaskRepository abstraction + error types)
   ▲  PUBLIC              ▲  PUBLIC         ▲  PRIVATE (LINK_ONLY) — provisional mechanism; target not yet created
adr_repo (InMemory)      adr_sqlite_repo    adr_task_management (adr::app::TaskManagement — decided, not implemented)
                          ─▶ SQLite::SQLite3  (PRIVATE)
   ▲  PRIVATE  [by a future consumer; assembly place deferred (OQ-1) — no such edge exists yet]
(future consumer — not established; no Composition Root element exists at Level 3)

adr_repo_tests         PRIVATE ─▶ adr_repo
adr_sqlite_repo_tests  PRIVATE ─▶ adr_sqlite_repo, SQLite::SQLite3
adr (executable)       PRIVATE ─▶ adr_core
adr_tests              PRIVATE ─▶ adr_core
```

The `adr_task_management` edge is **declared, not built**: the target does not exist
yet (creation gated by ADR-CONTRACT-003 §12.1 and ADR-STD-001 §6). The actual CMake
graph therefore still has 9 edges and is unchanged; the declared edge joins it only
when the target is created and wired. Verification against `cmake --graphviz` is part
of the later wiring task, not of this recording. The `PRIVATE (LINK_ONLY)` visibility
shown is the **provisional** CMake expression of the established dependency; the final
form follows OQ-12 (see the boundary section).

Edge semantics (verified via `cmake --graphviz`):

- `adr_repo_api → adr_core`: **Interface** — the abstraction depends on the domain and re-exports it.
- `adr_repo → adr_repo_api`: **Public** — InMemory implements the abstraction; its public header derives from `TaskRepository`.
- `adr_sqlite_repo → adr_repo_api`: **Public** — SQLite implements the abstraction; its public header derives from `TaskRepository`.
- `adr_sqlite_repo → SQLite::SQLite3`: **Private** — SQLite is a private implementation detail (PImpl) and never leaks to consumers.
- `adr_repo_tests → adr_repo`, `adr_sqlite_repo_tests → adr_sqlite_repo` and `adr_sqlite_repo_tests → SQLite::SQLite3`, `adr_tests → adr_core`, and `adr → adr_core`: **Private** — each target depends only on what it directly uses; test targets and the `adr` executable never depend on a sibling adapter.
- `adr_task_management → adr_repo_api`: **Provisional Private (LINK_ONLY), declared — not yet in the CMake graph.** Task Management reads and writes Task state through the Repository; the established fact is the internal dependency itself (ADR-CONTRACT-003 §2.4). The visibility form is provisional pending OQ-12 and will be verified with `cmake --graphviz` at wiring time.

## Invariants

- No adapter depends on another adapter.
- The abstraction is owned by `adr_repo_api`, not by either implementer.
- `SQLite::SQLite3` is private to `adr_sqlite_repo`.
- The `adr` application does not depend on `adr_repo_api` or either adapter.
- A consumer of `adr_task_management` does not receive the Repository (`adr_repo_api`) as a compile or interface dependency through it. A link-only dependency on `adr_repo_api` may remain in the consumer's link interface for symbol resolution; that does not grant compile-time access to repository headers. The invariant is fixed independently of the mechanism: the mechanism is provisional (OQ-12), and its preservation must be demonstrated for the selected mechanism after the target is created. The M1 negative check (`include-root-m1-task.md` §9.2) is evidence for a candidate STATIC configuration, not proof for this component.
- `adr_task_management` does not depend on either concrete adapter; the adapters remain interchangeable.
- Physical header layout remains unchanged. Headers are not moved.
- Include-root configuration and include directives are intentionally changed under M1. Include paths now correspond to component boundaries.

## Related

- Architectural decision: [repository-abstraction-ownership.md](repository-abstraction-ownership.md) (Option C, approved).
- Implementation task: [repository-abstraction-implementation-task.md](repository-abstraction-implementation-task.md).
- Contract: [contracts/task-repository-contract.md](../contracts/task-repository-contract.md) (ADR-CONTRACT-001).
- Standard: [standards/interface-contract-standard.md](../standards/interface-contract-standard.md) (ADR-STD-001).
- Task Management boundary proposal: [task-management-component-boundary.md](task-management-component-boundary.md) (ARCH-PROPOSAL-007, option D).
- Task Management boundary establishment task: [task-management-boundary-establishment-task.md](task-management-boundary-establishment-task.md).
- Task Management contract: [contracts/ADR-contract-003.md](../contracts/ADR-contract-003.md) (ADR-CONTRACT-003, `Owner Review`).
- Include-root refactor record: [include-root-m1-task.md](include-root-m1-task.md) (M1).
