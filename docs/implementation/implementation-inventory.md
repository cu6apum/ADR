# ADR Implementation Inventory

- **Status:** Draft
- **Purpose:** Factual inventory of the implementation currently present in the repository.
- **Baseline:** Repository `cu6apum/ADR`, branch `review`.
- **Baseline tree:** `aaf97cf964a8c83bc56ad1597b8f8dc469fe1dd2`
- **Scope:** Existing C++ implementation, build structure, persistence adapters, and tests.

---

## 1. Purpose and Maintenance Rules

This document records what is actually implemented in the ADR repository.

It is an implementation inventory, not an architectural specification, implementation plan, or statement of intended future functionality.

Its purpose is to preserve an accurate understanding of the existing code as the implementation grows.

The following distinctions must remain explicit:

- **Implemented** — functionality present in source code.
- **Tested** — functionality covered by an existing automated test.
- **Documented** — functionality or guarantees described in a project document.
- **Verified** — functionality for which a recorded verification result exists.
- **Not implemented** — functionality not currently present in the codebase.
- **Planned** — functionality established by architectural or detailed-design documents but not yet implemented.

A documented guarantee must not automatically be described as runtime-tested. A successful historical build must not be represented as a fresh verification.

This inventory must be updated when implementation changes materially affect its contents. It must not become a duplicate of individual interface contracts or detailed design documents.

## 2. Current Implementation Summary

The current implementation provides a basic Task domain model and two interchangeable persistence adapters.

Implemented capabilities:

1. Task creation and identity validation.
2. Task lifecycle state representation.
3. Validation of permitted state transitions.
4. Restoration of previously persisted Task state.
5. An abstract TaskRepository interface.
6. An in-memory repository implementation.
7. A SQLite-backed repository implementation.
8. Shared repository contract tests and adapter-specific tests.
9. CMake-based build and CTest integration.
10. Controlled application-facing Task operations via `adr::app::TaskManagement` (ADR-CONTRACT-003; contract tests T1–T10).
11. One synchronous submission to one configured external model provider via `adr::provider::ModelProviderAdapter` (ADR-CONTRACT-004; contract tests plus a gated live STRATA test).
12. Durable persistence and retrieval of execution results with association to the originating Task via `adr::result::ResultStore` (ADR-CONTRACT-005; contract tests).

The current application executable is a domain demonstration; it does not wire Task Management — no Composition Root exists.

**The repository layer, the application-level control boundary, the model-provider component, and the result store all exist: `adr_task_management` was implemented on 2026-12-12 (commit `9bf20f2`; independent STRATA verification PASS), `adr_provider_adapter` on 2026-12-13 (commit `ca03eb3`; independent STRATA review PASS), and `adr_result_store` on 2026-12-13 (commit `67249cf`; independent STRATA review not yet performed). No consumer-facing composition exists yet.**

## 3. Source Structure

### 3.1 Domain

| File | Responsibility |
|---|---|
| `src/core/task.hpp` | Task, TaskStatus, transition definitions and status string conversion |
| `src/core/task.cpp` | Task construction, validation, restoration and lifecycle implementation |

### 3.2 Repository

| File | Responsibility |
|---|---|
| `src/repo/task_repository.hpp` | Repository abstraction and error types |
| `src/repo/in_memory_task_repository.hpp` | InMemory adapter declaration |
| `src/repo/in_memory_task_repository.cpp` | InMemory adapter implementation |
| `src/repo/sqlite_task_repository.hpp` | SQLite adapter public interface |
| `src/repo/sqlite_task_repository.cpp` | SQLite adapter implementation and persistence mechanics |

### 3.3 Application

| File | Responsibility |
|---|---|
| `src/main.cpp` | Current executable entry point and Task lifecycle demonstration |
| `src/app/task_management.hpp` | Public interface of `adr::app::TaskManagement`: RT-1 result structs (`CreateResult`, `GetResult`, `TransitionResult`); forward-declares `TaskRepository` and does not expose Repository headers |
| `src/app/task_management.cpp` | Implementation: validate-before-access ordering, Domain-delegated transitions, exactly one Repository write per successful operation |

### 3.4 Provider adapter

| File | Responsibility |
|---|---|
| `src/provider/model_provider_adapter.hpp` | Public interface of `adr::provider::ModelProviderAdapter`: `ProviderConfig`, `ProviderRequest`, `SubmitResult` (RT-1 outcome struct); PImpl — no transport or provider-specific types exposed |
| `src/provider/model_provider_adapter.cpp` | Implementation: private libcurl client for the configured provider (STRATA, OpenAI-compatible HTTP API); request assembly; targeted response/error text extraction; input and configuration validation |

### 3.5 Result Store

| File | Responsibility |
|---|---|
| `src/result/result_store.hpp` | Public interface of `adr::result::ResultStore`: `Outcome`, `ResultReference`, `ResultInput`, `StoredResult`, `ReferenceLookup` (controlled construction), `ResultStoreError`; PImpl — no storage-mechanism types exposed |
| `src/result/result_store.cpp` | Implementation: SQLite persistence mechanics (private), validate-before-SQL ordering, canonical reference parsing, schema initialisation and validation |
| `src/result/result_store_test_support.hpp` | Internal test seam (controlled-clock factory); not part of the public boundary — included only by test targets |

### 3.6 Tests

| File | Responsibility |
|---|---|
| `tests/task_test.cpp` | Domain model tests |
| `tests/repository_contract.hpp` | Shared repository contract test suite |
| `tests/in_memory_repository_test.cpp` | InMemory adapter tests |
| `tests/sqlite_repository_test.cpp` | SQLite adapter tests |
| `tests/task_management_test.cpp` | Task Management contract tests (T1–T10) plus an InMemory smoke test; uses a test-local counting/fault-injection repository double |
| `tests/provider_adapter_test.cpp` | Provider adapter contract tests (ADR-CONTRACT-004 §8); controlled fake provider — a local HTTP server with scripted responses and a request counter |
| `tests/provider_live_test.cpp` | Live integration check against local STRATA; enabled by `ADR_PROVIDER_LIVE_URL`, skipped (exit 0) when unset |
| `tests/result_store_test.cpp` | Result Store contract tests (ADR-CONTRACT-005 §10); controlled clock via the internal test seam, trigger-injected write failure and raw-SQL schema preparation via direct SQLite linkage, restart durability across a real process boundary |

## 4. Domain Model

The domain namespace is `adr::core`.

### 4.1 Task

`Task` is the existing domain entity.

It contains:

- `id`;
- `description`;
- `status`;
- `createdAt`;
- `modifiedAt`.

Identity and description must not be empty or consist entirely of whitespace.

The invariant `modifiedAt >= createdAt` is enforced by construction and restoration.

The entity exposes read-only accessors for its fields.

### 4.2 TaskStatus

The current states are:

| State | Meaning |
|---|---|
| `Pending` | Initial state |
| `InProgress` | Work has started |
| `Blocked` | Work is temporarily blocked |
| `Completed` | Successful terminal state |
| `Failed` | Unsuccessful terminal state |
| `Cancelled` | Cancelled terminal state |

`Completed`, `Failed`, and `Cancelled` are terminal states.

### 4.3 Permitted transitions

The current transition table contains nine permitted transitions:

| From | To |
|---|---|
| Pending | InProgress |
| Pending | Cancelled |
| InProgress | Blocked |
| InProgress | Completed |
| InProgress | Failed |
| InProgress | Cancelled |
| Blocked | InProgress |
| Blocked | Failed |
| Blocked | Cancelled |

A transition to the current state is accepted as a no-op.

A forbidden transition leaves the entity unchanged and returns `false`.

A successful state change updates `modifiedAt`, without allowing the timestamp to move backwards.

Terminal states have no outgoing transitions to other states.

### 4.4 State restoration

`Task::reconstitute()` reconstructs a Task from persisted data.

It validates identity, description, status and timestamp ordering, then restores the supplied state exactly.

It does not execute lifecycle transitions.

This distinction is intentional: reconstructing a previously persisted state is not the same operation as changing the state through the lifecycle.

Consequently, restoration can reconstruct states that would not be reachable through a new lifecycle transition from `Pending`.

### 4.5 Important boundary

`Task::transitionTo()` changes the in-memory entity.

It does not persist the changed entity.

Persistence is a separate operation performed through `TaskRepository::save()`.

The current code does not combine these operations into an application-level transactional lifecycle operation.

## 5. Repository Abstraction

The repository namespace is `adr::repo`.

### 5.1 TaskRepository

`TaskRepository` is an abstract interface with three operations:

- `save(const Task&)`;
- `get(id)`;
- `remove(id)`.

Its error types are:

- `RepositoryError`;
- `StorageError`, which derives from `RepositoryError` (`StorageError : public RepositoryError`).

The repository stores and retrieves complete Task entities.

The abstraction does not expose field-level mutation operations.

The repository is intentionally unaware of the lifecycle rules governing how a Task reached its current state.

### 5.2 Repository semantics

The documented common contract includes:

- full-replacement upsert by Task ID;
- retrieval of a stored Task as a copy;
- `std::nullopt` for a missing Task;
- explicit removal result;
- preservation of stored fields;
- no repository-generated timestamps;
- no implicit lifecycle transitions.

The repository contract is documented in:

`docs/contracts/task-repository-contract.md`

That document records the common guarantees, adapter-specific behavior, verification strategy and remaining findings. Its lifecycle status is Review, pending the applicable approval and conformance process.

## 6. Repository Implementations

### 6.1 InMemoryTaskRepository

Files:

- `src/repo/in_memory_task_repository.hpp`
- `src/repo/in_memory_task_repository.cpp`

Implementation characteristics:

- stores complete Task copies in an `unordered_map`;
- uses Task ID as the key;
- implements full-replacement upsert;
- returns copies from `get()`;
- removes records by ID;
- has no persistence across process termination;
- does not provide thread-safety.

It has no SQLite or network dependency.

### 6.2 SQLiteTaskRepository

Files:

- `src/repo/sqlite_task_repository.hpp`
- `src/repo/sqlite_task_repository.cpp`

Implementation characteristics:

- implements the same `TaskRepository` interface;
- owns a SQLite connection;
- uses PImpl to keep SQLite types out of its public header;
- persists Task data;
- reconstructs Task entities when reading stored records;
- uses an explicit stable mapping between TaskStatus values and stored integers;
- maps storage and data-integrity failures to `StorageError`;
- supports persistence across repository destruction and reopening.

The adapter contains timestamp conversion and range validation for its integer nanosecond representation.

Schema version handling currently supports initialization of a new database at version 1 and accepts version 1. A newer unsupported schema version is rejected.

The adapter does not establish a general thread-safety guarantee.

The exact common and adapter-specific guarantees are defined in `ADR-CONTRACT-001`, not duplicated here.

## 7. Build Structure

The project uses C++20 and CMake.

Current targets:

| Target | Type | Responsibility |
|---|---|---|
| `adr_core` | STATIC | Domain implementation |
| `adr_repo_api` | INTERFACE | Repository abstraction and error types |
| `adr_repo` | STATIC | InMemory repository |
| `adr_sqlite_repo` | STATIC | SQLite repository |
| `adr_task_management` | STATIC | Controlled Task operations (ADR-CONTRACT-003) |
| `adr_provider_adapter` | STATIC | One synchronous submission to one configured external model provider (ADR-CONTRACT-004) |
| `adr_result_store` | STATIC | Durable persistence and retrieval of execution results (ADR-CONTRACT-005) |
| `adr` | EXECUTABLE | Current application entry point |
| `adr_tests` | EXECUTABLE | Domain tests |
| `adr_repo_tests` | EXECUTABLE | InMemory repository tests |
| `adr_sqlite_repo_tests` | EXECUTABLE | SQLite repository tests |
| `adr_task_management_tests` | EXECUTABLE | Task Management contract tests (CTest) |
| `adr_provider_adapter_tests` | EXECUTABLE | Provider adapter contract tests (CTest) |
| `adr_provider_live_tests` | EXECUTABLE | Live STRATA integration check (CTest; skipped when `ADR_PROVIDER_LIVE_URL` is unset) |
| `adr_result_store_tests` | EXECUTABLE | Result Store contract tests (CTest) |

Dependency relationships:

- `adr_repo_api` re-exports `adr_core` through an INTERFACE dependency.
- `adr_repo` depends on `adr_repo_api`.
- `adr_sqlite_repo` depends on `adr_repo_api`.
- `SQLite::SQLite3` is a PRIVATE dependency of `adr_sqlite_repo`.
- The `adr` executable currently depends only on `adr_core`.
- `adr_tests` depends on `adr_core`.
- `adr_repo_tests` depends on `adr_repo`.
- `adr_sqlite_repo_tests` depends on `adr_sqlite_repo` and `SQLite::SQLite3`.
- `adr_task_management` depends on `adr_core` (PUBLIC) and `adr_repo_api` (PRIVATE).
- `adr_task_management_tests` depends on `adr_task_management` and `adr_repo` (both PRIVATE).
- `adr_provider_adapter` depends on `CURL::libcurl` (PRIVATE) only — no dependency on `adr_core`, the repository, Task Management, or the result store; the public header exposes no transport types (PImpl).
- `adr_provider_adapter_tests` and `adr_provider_live_tests` each depend on `adr_provider_adapter` (PRIVATE).
- `adr_result_store` depends on `SQLite::SQLite3` (PRIVATE) only — no dependency on `adr_core`, the repository, Task Management, or the provider adapter; the public header exposes no storage-mechanism types (PImpl). Verified with `cmake --graphviz` at the committed state: the single edge `adr_result_store → SQLite::SQLite3`; no existing component gained a Result Store dependency.
- `adr_result_store_tests` depends on `adr_result_store` and `SQLite::SQLite3` (both PRIVATE; the direct SQLite linkage is test infrastructure for raw-SQL schema preparation and trigger injection, not component API).
- Neither repository adapter depends on the other.

The `adr_repo_api` target owns the abstraction contract at the CMake architectural level. It is header-only and has no translation unit.

**Note (updated 2026-12-12):** the component boundary for `adr_task_management` was decided and recorded (ARCH-PROPOSAL-007 option D; see `docs/architecture/component-boundaries.md`), and the target now **exists**: created under Owner authorisation on the basis of the approved STRATA decisions D1–D5, commit `9bf20f2`; independent STRATA verification PASS. Creation gates were satisfied: ADR-CONTRACT-003 §12.1 (2026-12-10) and ADR-STD-001 §6 (contract approved 2026-12-12). The table above reflects actual CMake targets only.

**Note (updated 2026-12-13):** the `adr_provider_adapter` target now **exists**: created under explicit Owner authorisation on the basis of Approved ADR-CONTRACT-004, commit `ca03eb3`; independent STRATA review PASS. Creation gates were satisfied: ADR-STD-001 §6 (contract approved 2026-12-13) and the separate Owner implementation authorisation for this component. The table above reflects actual CMake targets only.

**Note (updated 2026-12-13):** the `adr_result_store` target now **exists**: created under explicit Owner authorisation on the basis of Approved ADR-CONTRACT-005 and the committed Level 4 detailed design (Revision 3); commit `67249cf`. Creation gates were satisfied: ADR-STD-001 §6 (contract approved 2026-12-13) and the separate Owner implementation authorisation for this component. The table above reflects actual CMake targets only.

### 7.1 Include roots

Roots are distinguished below between those **directly declared** on the target and those **received transitively** through target dependencies.

| Target | Directly declared | Received transitively |
|---|---|---|
| `adr_core` | `src/core` | — |
| `adr_repo_api` | `src/repo` | `src/core`, via `adr_core` |
| `adr_repo` | none | `src/repo` and `src/core`, via `adr_repo_api` |
| `adr_sqlite_repo` | none | `src/repo` and `src/core`, via `adr_repo_api` |
| `adr` | none | `src/core`, via `adr_core` |
| `adr_tests` | none | `src/core`, via `adr_core` |
| `adr_repo_tests` | none | `src/repo` and `src/core`, via `adr_repo` → `adr_repo_api` |
| `adr_sqlite_repo_tests` | none | `src/repo` and `src/core`, via `adr_sqlite_repo` → `adr_repo_api` |
| `adr_task_management` | `src/app` | `src/core`, via `adr_core` (PUBLIC). The PRIVATE dependency on `adr_repo_api` does not propagate `src/repo` to consumers (demonstrated by probe P2, commit `9bf20f2`) |
| `adr_task_management_tests` | none | `src/app` and `src/core`, via `adr_task_management`; `src/repo` and `src/core`, via `adr_repo` → `adr_repo_api` |
| `adr_provider_adapter` | `src/provider` | none — no ADR dependencies; the PRIVATE `CURL::libcurl` dependency propagates no include root to consumers |
| `adr_provider_adapter_tests` | none | `src/provider`, via `adr_provider_adapter` |
| `adr_provider_live_tests` | none | `src/provider`, via `adr_provider_adapter` |
| `adr_result_store` | `src/result` | none — no ADR dependencies; the PRIVATE `SQLite::SQLite3` dependency propagates no include root to consumers |
| `adr_result_store_tests` | none | `src/result`, via `adr_result_store` |

`adr_repo_api` re-exports `src/core` through its INTERFACE dependency on `adr_core`, so its consumers receive both roots. The two adapters **share** `src/repo` with `adr_repo_api`; the root is not unique to either adapter. The abstraction header and both adapter headers therefore still sit in a single include root — consciously deferred isolation, not an achieved goal. See the residual limitation recorded in `docs/architecture/component-boundaries.md`.

The existing component inventory is:

`docs/architecture/component-boundaries.md`

## 8. Application Entry Point

`src/main.cpp` currently demonstrates:

1. creation of a Task;
2. transition to `InProgress`;
3. transition to `Completed`;
4. rejection of a transition out of a terminal state.

It does not use either repository implementation.

It is not an application-level Task Management service, Orchestrator, agent runtime, or execution manager.

The executable currently demonstrates domain behavior only.

## 9. Test Coverage

### 9.1 Domain tests

`tests/task_test.cpp` covers:

- Task construction;
- identity and description validation;
- timestamp ordering;
- state transitions;
- exhaustive transition-table behavior;
- terminal-state behavior;
- same-state no-op behavior;
- status string conversion;
- restoration of all six states;
- rejection of invalid restored data.

### 9.2 Shared repository contract

`tests/repository_contract.hpp` defines the shared behavior expected of all repository implementations.

The shared suite is executed against both adapters.

It covers common persistence-interface behavior without imposing implementation-specific requirements such as surviving a process restart.

### 9.3 InMemory-specific tests

The InMemory suite runs the shared contract and verifies its behavior at the boundaries of the domain timestamp range.

It does not claim persistence across restart.

### 9.4 SQLite-specific tests

The SQLite suite covers:

- the shared repository contract;
- persistence across destruction and reopening;
- preservation of all six statuses;
- embedded NUL and special characters in stored text;
- deletion across reopening;
- corrupt status handling;
- unsupported future schema versions;
- invalid database paths;
- storage write failures;
- timestamp range boundaries.

### 9.5 Verification records

The repository contract document records a clean build with strict compiler flags, zero compiler warnings, and 3/3 CTest suites passing.

It also records the individual domain test count and repository contract results.

These are historical verification records. They should not be interpreted as a fresh build or test execution for every subsequent repository revision.

### 9.6 Task Management tests

`tests/task_management_test.cpp` — contract test suite T1–T10 for ADR-CONTRACT-003 plus an InMemory smoke test, registered as CTest target `adr_task_management_tests`. The suite uses a test-local counting/fault-injection repository double for write-count and error-propagation assertions, and the real `InMemoryTaskRepository` for the smoke test. Timestamp assertions are equality and relational only (K0).

Independent STRATA verification of commit `9bf20f2`: **PASS** (Owner acceptance, 2026-12-12). Scope note: the Repository strong-guarantee properties (ADR-CONTRACT-001 §6.2/§6.3) are source-verified, not runtime fault-injected into a real adapter; the test double demonstrates Task Management's behaviour, not the adapter's preservation.

### 9.7 Provider adapter tests

`tests/provider_adapter_test.cpp` — contract test suite for ADR-CONTRACT-004 §8, registered as CTest target `adr_provider_adapter_tests`. Expectations are derived from the contract, not from the implementation. The controlled/fake provider is a test-local HTTP server with scripted responses and a request counter; coverage includes the three distinguishable outcomes (Succeeded / ProviderError / ProviderUnavailable), invalid-input rejection before any transport attempt (zero observed requests), exactly-one invocation attempt per call including after failure outcomes, byte-for-byte response capture (including JSON escape and unicode decoding), configuration validation at construction, the documented response-shape mappings, caller-context transport, and the Authorization header form (token present in the header only; no header when unconfigured).

`tests/provider_live_test.cpp` — live integration check against local STRATA, registered as CTest target `adr_provider_live_tests`; enabled by `ADR_PROVIDER_LIVE_URL`, skipped (exit 0) when unset, so the default CTest run does not depend on an external service.

Independent STRATA review of commit `ca03eb3`: **PASS** (Owner acceptance, 2026-12-13; review findings F-1/F-2 closed).

### 9.8 Result Store tests

`tests/result_store_test.cpp` — contract test suite for ADR-CONTRACT-005 §10, registered as CTest target `adr_result_store_tests`. Expectations are derived from the contract and the committed Level 4 design (Revision 3), not from the implementation. Coverage includes: the three operations (`store`, `getByTaskId`, `getByReference`); Reading A strict kind↔text validation at `store` (Succeeded requires text; ProviderUnavailable requires absent text; ProviderError permits both) with rejection before any persistence attempt; Task id validation before any SQL for `store` and `getByTaskId`; explicit Outcome values (0/1/2) round-tripping through storage; canonical positive decimal reference parsing (non-canonical and overflowing references yield NotFound as a normal outcome); multiple results per Task with no UNIQUE constraint on task_id; owned copies at retrieval; construction and open failures (empty/whitespace path → `std::invalid_argument`; unopenable or non-database file → `ResultStoreError`); schema validation on open of an existing database (version, columns, primary key, index conformance per design §5.7); controlled-clock timestamps via the internal test seam (fixed and stepping clocks, no public clock configuration); trigger-injected write failure (`SQLITE_CONSTRAINT`) reported as `ResultStoreError` with no partial record and clean retry after trigger removal; and restart durability across a real process boundary (fork/exec: the child stores, the parent retrieves). The suite links `SQLite::SQLite3` directly for raw-SQL test infrastructure (schema preparation, trigger injection) — test infrastructure, not component API.

Verification at the committed state (2026-12-13): full out-of-tree configure and build; CTest 7/7 passed including `adr_result_store_test` (47 assertions); mixed-language check hard=0 on all new files. Independent STRATA review: **not yet performed**.

## 10. Implemented vs. Not Yet Implemented

The following table is a factual snapshot, not a roadmap.

| Capability | Current state |
|---|---|
| Task domain entity | Implemented |
| Task lifecycle rules | Implemented |
| Task state restoration | Implemented |
| Repository abstraction | Implemented |
| InMemory persistence | Implemented |
| SQLite persistence | Implemented |
| Repository contract tests | Implemented |
| Application-level Task Management | Implemented (2026-12-12, commit `9bf20f2`; independent STRATA verification PASS) |
| Controlled application-facing Task operations | Implemented as the `adr_task_management` component; no consumer-facing composition exists yet (no Composition Root) |
| Application-level lifecycle persistence coordination | Implemented within Task Management: exactly one Repository write per successful Create and successful Transition; Get performs no write. No Composition Root yet |
| Task assignment | Not implemented |
| Executor registry | Not implemented |
| Execution coordination | Not implemented |
| Task dependency management | Not implemented |
| Parallel execution | Not implemented |
| Result integration | Implemented as the `adr_result_store` component (2026-12-13, commit `67249cf`; ADR-CONTRACT-005 Approved); not wired into any composition — no consumer-facing use exists yet |
| MCP integration | Not implemented |
| A2A integration | Not implemented |
| LLM provider integration | Implemented as the `adr_provider_adapter` component (2026-12-13, commit `ca03eb3`; ADR-CONTRACT-004 Approved; contract tests plus a gated live STRATA test); not wired into any composition — no consumer-facing use exists yet |
| Orchestrator agent | Not implemented |
| Independent Quality Control execution | Not implemented |
| Memory and Learning implementation | Not implemented |
| Owner-facing operational interface | Not implemented |

## 11. Current Architectural Boundary and Known Gap

The most important current implementation gap is between the existing domain/repository layer and future application consumers.

`TaskRepository` is a persistence abstraction, not an application-facing control interface.

The repository accepts a complete Task and saves its state. It does not establish whether that state was reached through a permitted lifecycle transition.

`Task::reconstitute()` can restore any valid stored state, and `TaskRepository::save()` can persist that state.

Therefore, exposing repository operations directly to external actors would allow them to bypass the intended lifecycle control boundary.

The Level 3 architecture defines Task Management as the architectural element responsible for controlled Task operations and lifecycle management.

That element is **implemented** (2026-12-12, commit `9bf20f2`; independent STRATA verification PASS) as the `adr_task_management` component — see the implementation record in `docs/architecture/component-boundaries.md`.

The future application boundary must mediate permitted operations while preserving the existing separation between:

- Domain — Task model and transition rules;
- Repository — persistence and retrieval;
- Task Management — controlled operations and lifecycle management;
- Orchestrator — intellectual and coordination responsibilities.

This inventory does not prescribe the internal design of Task Management.

**Update (2026-12-10):** the concrete component boundary for Task Management has been established and recorded — see `docs/architecture/component-boundaries.md` (row and boundary section for `adr_task_management`; ARCH-PROPOSAL-007 option D) and the outcome record in `docs/architecture/task-management-boundary-establishment-task.md` §9.

**Update (2026-12-12):** the element is implemented — commit `9bf20f2`, independent STRATA verification PASS. The gap described in this section is **narrowed, not closed**: controlled Task operations exist as a component, but no consumer-facing composition exists yet — no Composition Root wires Task Management into an application surface.

## 12. Existing Documentation Map

| Document | Subject |
|---|---|
| `README.md` | Project overview, technologies and roadmap |
| `docs/adr/ADR-001-core-technology.md` | Approved core technology decision |
| `docs/architecture/ADR-functional-decomposition-level-1-2026-12-05.md` | Level 1 functional architecture |
| `docs/architecture/adr-level-2-functional-decomposition-manifest.md` | Level 2 functional decomposition |
| `docs/architecture/adr-level-3-implementation-architecture.md` | Level 3 implementation architecture |
| `docs/architecture/adr-level-4-detailed-design.md` | Level 4 detailed design |
| `docs/architecture/component-boundaries.md` | Component inventory for ADR — repository layer and application-layer components as established (scope widened 2026-12-10) |
| `docs/contracts/task-repository-contract.md` | TaskRepository contract |
| `docs/standards/interface-contract-standard.md` | Interface contract standard |
| `docs/architecture/repository-abstraction-ownership.md` | Repository abstraction ownership decision |
| `docs/architecture/repository-abstraction-implementation-task.md` | Repository abstraction implementation record |
| `docs/adr/ADR-open-questions.txt` | Open architectural questions, including the deferred layered-architecture vs. tree-organization debate |

## 13. Maintenance Rule

When adding or changing implementation:

1. Update this inventory if the factual implementation state changes.
2. Update the relevant component or interface documentation.
3. Keep implementation facts separate from architectural intent.
4. Record test coverage separately from untested guarantees.
5. Do not mark planned functionality as implemented merely because its architectural element or contract has been defined.
6. Preserve historical implementation records where they explain why the current structure exists.

The inventory should remain concise enough to be useful as a map of the codebase.

It is not intended to replace source code, interface contracts, tests, or architectural documents.

---

**Current implementation summary:**

ADR currently has a working Task domain model, two repository adapters, an application-level task-management control boundary (`adr_task_management`, commit `9bf20f2`), and a model-provider component (`adr_provider_adapter`, commit `ca03eb3`; ADR-CONTRACT-004). It does not yet have a consumer-facing composition: no Composition Root wires Task Management or the provider adapter into an application surface. The next implementation increment is expected to establish that composition without bypassing or replacing the existing domain, repository and Task Management responsibilities.
