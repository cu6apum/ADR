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
| `adr_task_management` | STATIC | Controlled Task operations and lifecycle management (`adr::app::TaskManagement`): mediates permitted Task operations between consumers and the Domain and Repository; sole writer to the Repository on behalf of consumers (ADR-CONTRACT-003 §9). **Boundary decided 2026-12-10; implemented 2026-12-12 (commit `9bf20f2`; independent STRATA verification PASS).** | `src/app/task_management.{hpp,cpp}` |
| `adr_provider_adapter` | STATIC | One synchronous submission to one configured external model provider; response capture (`adr::provider::ModelProviderAdapter`). No Task awareness, no persistence. **Boundary recorded 2026-12-13; implemented 2026-12-13 (commit `ca03eb3`; independent STRATA review PASS).** | `src/provider/model_provider_adapter.{hpp,cpp}` |
| `adr_result_store` | STATIC | Durable persistence and retrieval of execution results and their association with the originating Task (`adr::result::ResultStore`). No Task state, no lifecycle control. **Boundary recorded 2026-12-13; implemented 2026-12-13 (commit `67249cf`).** | `src/result/result_store.{hpp,cpp}` |
| `adr_executor_adapter` | STATIC | Implementation of the replaceable ADR-facing Executor interface (namespace `adr::executor`): accepts delegated engineering work, coordinates its execution in an execution environment, reports outcomes and evidence within ADR-established authority constraints. OpenCode HTTP integration is private to it. No Task lifecycle, no Result Store, no provider-adapter dependency. **Boundary recorded 2026-12-13 (Owner decision); target not created.** | *(not created)* |
| `adr_task_execution` | EXECUTABLE | Initial Composition Root: assembles Task Management, the SQLite repository, the provider adapter, and the result store; drives the first-agent scenario. Additionally uses `adr_executor_adapter` through its interface (Owner decision 2026-12-13; additive to the ARCH-PROPOSAL-008 slice). Owns no coordination responsibility. **Boundary recorded 2026-12-13; target not created.** | *(not created)* |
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
by the Owner verdict of 2026-12-11. The boundary is **decided, recorded, and
implemented** (2026-12-12, commit `9bf20f2`; independent STRATA verification PASS).
The creation gates were satisfied: ADR-CONTRACT-003 §12.1 (2026-12-10, by this
recording) and ADR-STD-001 §6 (contract approved 2026-12-12, commit `9b9e350`);
target creation proceeded under Owner authorisation (2026-12-12).

**Group 1 properties — fixed by the boundary decision** (ARCH-PROPOSAL-007 §6):

| Property | Value |
|---|---|
| Namespace | `adr::app` |
| Primary type | `adr::app::TaskManagement` |
| Responsibility | controlled Task operations and lifecycle management; sole writer to the Repository on behalf of consumers |
| `adr_core` dependency | exists — Task Management returns `Task` by value and takes `TaskStatus` (ADR-CONTRACT-003 §4.3, §13) |
| `adr_repo_api` dependency | **exists — established.** The Repository abstraction is an internal, non-consumer-facing dependency of Task Management (ADR-CONTRACT-003 §2.4). The CMake visibility mechanism expressing it is **final for the STATIC realization** (OQ-12 resolved, D1) — see «Repository dependency» below |
| Concrete adapters | no dependency — the adapters remain interchangeable and independent of each other |

**Group 2 properties — implementation form** (OQ-12 resolved by Owner decision D1,
2026-12-12): CMake target type **STATIC**; translation unit
`src/app/task_management.cpp`; public header `src/app/task_management.hpp`. Recorded
2026-12-12 with the implementation (commit `9bf20f2`); see the implementation record
below. The component name `adr_task_management` follows from the component.

**Repository dependency: established fact, CMake mechanism (final for the STATIC
realization), fixed invariant.** Three parts must not be conflated (Owner review,
2026-12-11; mechanism status updated 2026-12-12):

1. *Established architectural dependency:* Task Management depends on the Repository
   abstraction (`adr_repo_api`) as an internal, non-consumer-facing dependency. This
   holds whatever the implementation form turns out to be, and is part of the
   established boundary.
2. *CMake mechanism (final for the STATIC realization):* OQ-12 resolved in favour of
   a STATIC realization (Owner decision D1, 2026-12-12); the dependency is expressed
   as a `PRIVATE adr_repo_api` edge — the form this recording had identified as
   correct for a STATIC target. The earlier provisional status is superseded: the
   implementation form is no longer open. A header-only (INTERFACE) realization would
   take a different form and propagates its usage requirements, including include
   directories; it was not chosen. The invariant below is preserved by the selected
   mechanism — demonstrated on the actual target (probes P2/P3/P4, see the
   implementation record).
3. *Fixed invariant the mechanism must preserve:* a consumer of Task Management does
   not receive the Repository as a compile or interface dependency through it (see the
   Invariants section). The selected mechanism preserves this invariant, and the
   preservation is **demonstrated for the selected mechanism** on the actual target
   (probes P2/P3/P4, commit `9bf20f2`; see the implementation record). The M1
   negative check remains evidence for the candidate STATIC configuration; the P2/P3
   probes run on the actual target are the proof for this component.

**Injection contract** (OQ-1, resolved by Owner 2026-12-07): the constructor takes a
non-owning `TaskRepository&` (option A1). Task Management may store the reference but
does not acquire ownership, extend its lifetime, destroy it, or transfer it. The
repository's lifetime must outlive Task Management. The assembly place was
deferred by this recording; it has since been established: the initial
Composition Root is `adr_task_execution` (ARCH-PROPOSAL-008 D3, boundary
recorded 2026-12-13; target not created).

**Structural enforcement of the single-writer boundary** (ADR-CONTRACT-003 §2.4):

- *Graph level:* the declared edge `adr_task_management → adr_repo_api` records the
  Repository as an internal dependency of the component. What it guarantees is the
  absence of a consumer **compile/interface** dependency on the Repository through
  Task Management; a link-only reference may remain in a consumer's link interface
  (see the link-level nuance below and the Invariants section). Consistency with the
  **actual** build dependency graph (ADR-STD-001 §2) is **established**: verified with
  `cmake --graphviz` after target creation (probe P1, commit `9bf20f2`) — edges
  `adr_task_management → adr_core` (PUBLIC) and `adr_task_management → adr_repo_api`
  (PRIVATE) present; no TM→adapter edge; the nine pre-existing edges unchanged. The
  `PRIVATE` form is the final CMake expression for the STATIC realization (OQ-12
  resolved, D1) and preserves the invariant below.
- *Include level (M1 evidence for a candidate mechanism):* the M1 negative check
  (`include-root-m1-task.md` §9.2), run on a reproduced probe configuration outside
  the repository, confirmed that a `PRIVATE` dependency of a STATIC library does not
  propagate its include root: the component's own translation unit can include
  `task_repository.hpp`, while a consumer that does not explicitly link
  `adr_repo_api` or an adapter cannot (`file not found`). This confirms the behaviour
  of **that configuration**; it does **not** prove the invariant for
  `adr_task_management` — the target did not exist at the time, and OQ-12 left the
  implementation form open. Preservation was demonstrated for the selected mechanism
  after target creation by the probes below.
- *Include level (demonstrated on the actual target, 2026-12-12):* probe P2 (negative
  include probe: a consumer TU linking only `adr_task_management` cannot include
  `task_repository.hpp` — `file not found`) and probe P3 (positive consumer probe:
  constructs `TaskManagement`, calls all three operations, handles all result kinds —
  compiles and links without any repository header) were run on the actual target
  (commit `9bf20f2`). Probe P4 recorded: a link-only reference to `adr_repo_api`
  remains in the consumer's link interface at graph level; it grants no compile-time
  access and adds no link artifact. The invariant is preserved for the selected
  mechanism.
- *Link-level nuance:* a `PRIVATE (LINK_ONLY)` dependency of a STATIC library **can**
  remain present in a consumer's link interface for symbol resolution; what is not
  propagated are the include usage requirements. The enforced property is therefore
  the absence of transitive compile-time access to the Repository, not the absence of
  any transitive link reference. The invariant is stated accordingly.
- *Residual gaps, recorded not closed:* (1) a target that **explicitly** links
  `adr_repo_api` or either adapter receives the `${src}/repo` root and can reach the
  repository and adapter headers — this is the composition/wiring role, whose
  assembly place is established as `adr_task_execution` (OQ-1 resolved;
  boundary recorded 2026-12-13; target not created); such a target must be an
  authorised wiring point, not an ordinary consumer. (2) Adapter-to-adapter header isolation remains consciously
  deferred (Owner decision; see the residual limitation above). `PRIVATE` is **not**
  described as forbidding consumers from reaching the Repository; the gaps above are
  the honest statement of what the current configuration does and does not enforce.

**Implementation record (2026-12-12):** the component was implemented under Owner
authorisation, on the basis of the approved STRATA design decisions D1–D5 (proposal
recorded at `strata-design-proposal-2026-12-12.md`; the proposal itself is advisory
and unchanged). Commit `9bf20f2`:

- CMake target `adr_task_management` (**STATIC**); public header
  `src/app/task_management.hpp`; translation unit `src/app/task_management.cpp`.
- Dependencies: **PUBLIC** `adr_core` (the public API returns `Task` by value and
  takes `TaskStatus`); **PRIVATE** `adr_repo_api` (internal, non-consumer-facing; the
  public header forward-declares `TaskRepository` and does not expose Repository
  headers). No concrete-adapter dependency.
- Contract test target `adr_task_management_tests` (`tests/task_management_test.cpp`;
  STRATA Level A suite T1–T10 plus an InMemory smoke test), registered with CTest.
- Independent STRATA verification: **PASS** (Owner acceptance, 2026-12-12).
- Boundary probes P1–P4 executed (Level B): graph consistency verified (P1);
  Repository-header isolation demonstrated on the actual target (P2 negative include
  probe fails as required; P3 positive consumer probe compiles and links without any
  repository header; P4 link-level reference recorded — no compile access, no link
  artifact).
- OQ closures by Owner decision: **OQ-12** — STATIC realization with verified
  dependency isolation (D1); **OQ-3** — RT-1 operation-specific result structs plus
  Task Management-local ID validation (D2); **OQ-4** — K0: no clock injection, no
  `adr_core` change (D3); **OQ-6** — verification design as implemented and
  independently verified (D5). **F-3 Reading A** recorded per D4: an invalid
  `proposedNextStatus` is rejected with `std::invalid_argument` regardless of whether
  a Task with the given ID exists.

Note on verification scope: the Repository strong-guarantee properties
(ADR-CONTRACT-001 §6.2/§6.3) are source-verified, not runtime fault-injected into a
real adapter; the test double demonstrates Task Management's behaviour (propagation,
exactly-one write attempt), not the adapter's preservation. Test-coverage statements
follow the STRATA verification report; this record does not extend them.

## Component boundaries of the first-agent execution slice

Established 2026-12-13 under Owner authorisation, on the basis of
ARCH-PROPOSAL-008 (`first-agent-execution-boundary.md`): decisions D1–D5
accepted, and the proposal approved as a whole by the Owner (2026-12-13,
Revision 6). Component names confirmed by the Owner (Q2 resolved):
`adr_provider_adapter`, `adr_result_store`, `adr_task_execution`.

As with `adr_task_management` at its establishment, a component may be
recorded before its target exists. Current state: the `adr_provider_adapter`
target **exists** — implemented 2026-12-13 (commit `ca03eb3`) under explicit
Owner authorisation on the basis of Approved ADR-CONTRACT-004; independent
STRATA review PASS. The `adr_result_store` target **exists** — implemented
2026-12-13 under explicit Owner authorisation on the basis of Approved
ADR-CONTRACT-005; commit `67249cf` (see the implementation record below). The
`adr_task_execution` target is **not created; no implementation is authorised** for it. The two
interface contracts required by ADR-STD-001 §2/§6 (model-provider adapter;
result store) were drafted on 2026-12-13 under the Owner authorisation of D6
(limited to drafting): ADR-CONTRACT-004 and ADR-CONTRACT-005, both with
status **Draft** at drafting, since advanced to **Approved** (Owner decisions,
2026-12-13); identifiers allocated per `docs/identifier-register.md`.

| Component | Type | Identity | Dependencies (ARCH-PROPOSAL-008 §6) |
|---|---|---|---|
| `adr_provider_adapter` | STATIC | `adr::provider` / `ModelProviderAdapter` | PRIVATE: concrete provider client of the Owner-chosen provider only. No dependency on `adr_core`, repository, Task Management, result store |
| `adr_result_store` | STATIC | `adr::result` / `ResultStore` | PRIVATE: concrete storage mechanism only. No dependency on `adr_core`, repository, Task Management, provider adapter |
| `adr_task_execution` | EXECUTABLE | initial Composition Root | PRIVATE: `adr_task_management`, `adr_sqlite_repo`, `adr_provider_adapter`, `adr_result_store` |

Boundary properties (ARCH-PROPOSAL-008 §5–§6, approved):

- The provider adapter owns request assembly, transport, and response capture;
  it is not Task-aware and does not persist.
- The result store owns durable persistence and retrieval of execution results
  and their association with the originating Task; a Task may have multiple
  independently retrievable results. It owns no Task state, makes no engineering
  decisions, and controls no lifecycle. Result persistence implies no approval,
  acceptance, correctness, or Task completion.
- The composition executable is an assembly place, not a coordination role: it
  owns no coordination responsibility and implements no Orchestrator internals.
- No existing component gains a dependency on any other; the `adr` executable
  invariant is untouched.

**Implementation record — `adr_provider_adapter` (2026-12-13):** the component
was implemented under explicit Owner authorisation on the basis of Approved
ADR-CONTRACT-004; the authorisation covers this component only. Commit
`ca03eb3`:

- CMake target `adr_provider_adapter` (**STATIC**); public header
  `src/provider/model_provider_adapter.hpp`; translation unit
  `src/provider/model_provider_adapter.cpp`. Namespace `adr::provider`,
  primary type `adr::provider::ModelProviderAdapter` — as recorded.
- Dependencies: **PRIVATE** `CURL::libcurl` only — the concrete provider
  client of the Owner-chosen provider (STRATA; ARCH-PROPOSAL-008 §13 Q1,
  resolved by Owner 2026-12-13). No dependency on `adr_core`, the repository,
  Task Management, or the result store. Verified with `cmake --graphviz` at
  the committed state: the single edge `adr_provider_adapter → CURL::libcurl`
  (PRIVATE).
- The provider-specific transport details (endpoint form, response capture,
  JSON extraction) are private to the translation unit (PImpl); the public
  header exposes no transport or provider-specific types.
- Test targets: `adr_provider_adapter_tests`
  (`tests/provider_adapter_test.cpp` — contract tests driven by a
  controlled/fake provider with scripted responses, per ADR-CONTRACT-004 §8)
  and `adr_provider_live_tests` (`tests/provider_live_test.cpp` — live
  integration check against local STRATA, enabled by `ADR_PROVIDER_LIVE_URL`,
  skipped when unset), both registered with CTest.
- Independent STRATA review: **PASS** (Owner acceptance, 2026-12-13; review
  findings F-1/F-2 closed).
- This recording does not extend the slice: `adr_result_store` and
  `adr_task_execution` remain uncreated; no Composition Root exists; the
  first-agent slice is **not** complete.

**Implementation record — `adr_result_store` (2026-12-13):** the
component was implemented under explicit Owner authorisation on the basis of
Approved ADR-CONTRACT-005 and the committed Level 4 detailed design
(`result-store-detailed-design.md`, Revision 3); the authorisation covers this
component only. Commit `67249cf` (Owner commit authorisation, 2026-12-13).

- CMake target `adr_result_store` (**STATIC**); public header
  `src/result/result_store.hpp`; translation unit
  `src/result/result_store.cpp`. Namespace `adr::result`, primary type
  `adr::result::ResultStore` — as recorded. Internal test-seam header
  `src/result/result_store_test_support.hpp` (controlled-clock factory) is not
  part of the public boundary.
- Dependencies: **PRIVATE** `SQLite::SQLite3` only — concrete storage
  mechanism (Owner-confirmed; STRATA; ARCH-PROPOSAL-008 §6). No dependency on
  `adr_core`, the repository, Task Management, or the provider adapter.
  Verified with `cmake --graphviz` at the committed state: the single edge
  `adr_result_store → SQLite::SQLite3` (PRIVATE); the only incoming edge is
  from `adr_result_store_tests`; no existing component gained a Result Store
  dependency.
- Storage mechanism details (SQLite schema, statement handling) are private to
  the translation unit (PImpl); the public header exposes no SQLite types.
  `ResultStoreError` is a component-local error type; the Repository's
  `StorageError` is not reused (ADR-CONTRACT-005 §5.2).
- Test target: `adr_result_store_tests` (`tests/result_store_test.cpp` —
  contract tests per ADR-CONTRACT-005 §10: three operations, Reading A
  kind↔text validation, canonical reference parsing, controlled-clock
  timestamps, trigger-injected write failure, real process-boundary restart),
  registered with CTest; links `adr_result_store` and `SQLite::SQLite3`
  (test infrastructure for raw-SQL schema preparation and trigger injection,
  not component API).
- Verification at the committed state: full out-of-tree configure/build;
  CTest 7/7 passed including `adr_result_store_test` (47 assertions);
  mixed-language check hard=0 on all new files. Independent STRATA review:
  **not yet performed**.
- This recording does not extend the slice further: `adr_task_execution`
  remains uncreated; no Composition Root exists; the first-agent slice is
  **not** complete.

The OQ-1 assembly-place condition (Task Management boundary) is resolved by
this recording: `adr_task_execution` is the initial Composition Root and the
authorised wiring point (see the Task Management section and
`task-management-component-boundary.md` §12).

## Component boundary of `adr_executor_adapter`

Established 2026-12-13 by explicit Project Owner decision: this recording
documents an **already agreed** boundary — it does not reopen, redesign, or
expand it. Grounding: Level 3 §6.3 lists executors among the deferred
execution-infrastructure resources whose concrete decomposition is design
work; the analytical capability matrix
(`docs/adr-executor-capability-matrix-opencode.md` — analysis material for the
Owner, not an approved architectural decision) and the OpenCode research/PoC
evidence informed the semantics recorded in ADR-CONTRACT-006.

| Property | Value |
|---|---|
| Component (target) | `adr_executor_adapter` — **STATIC; target not created** |
| Namespace | `adr::executor` (the primary C++ type spelling is deferred to Level 4 / implementation within the recorded boundary) |
| Responsibility | implementation of the replaceable ADR-facing Executor interface: accepts delegated engineering work, coordinates its execution in an execution environment, reports outcomes and evidence within authority constraints established by ADR |
| Private dependency | the concrete OpenCode HTTP client/integration only (PRIVATE — adapter-internal, as `SQLite::SQLite3` is private to `adr_sqlite_repo`) |
| Prohibited dependencies | `adr_task_management`, `adr_result_store`, `adr_provider_adapter` (Owner decision) |
| Interface contract | ADR-CONTRACT-006 (`docs/contracts/ADR-contract-006.md`) — **Review** (advanced from Draft by Project Owner verdict, 2026-12-13); Tier 2 maintained by the same Owner verdict (ADR-STD-001 §10.1) |

Boundary properties (Owner decision, 2026-12-13):

- **Task lifecycle remains owned by ADR** and is governed through Task Management
  (ADR-CONTRACT-003); the Executor neither owns nor mutates Task state, and an
  Executor report is input to ADR decision-making, not a transition instruction.
- **ModelRunner remains an independent capability** (ADR-CONTRACT-004, unchanged):
  the Executor has no mandatory dependency on it — the execution environment may
  run its own model loop; ADR retains the option of direct ModelRunner use for
  intellectual work that does not require delegation.
- **`adr_task_execution` is the initial Composition Root and uses the Executor
  through its interface** (additive to the ARCH-PROPOSAL-008 slice; the proposal's
  scope and decisions are unchanged).
- **The OpenCode integration is private** to the Executor implementation: the
  ADR-facing contract exposes no OpenCode HTTP routes, session/message/job
  identifiers, or internal runtime types. **No separate components** are created
  for the OpenCode client, sessions, workspaces, permissions, or other internal
  capabilities — they are adapter-internal implementation details.
- The Executor makes execution results and evidence **available** to ADR; durable
  ADR-side persistence of results remains the Result Store's responsibility
  (ADR-CONTRACT-005), and result acceptance/QC remain with ADR/Owner
  (Level 4 §3.8).

No implementation is authorised by this recording; the target is not created and
the contract carries status **Review** (not approved).

## Dependency graph

Dependency convention: every arrow points from the **dependent** (the target that links or requires) to the **dependency** (the target that is linked or required). Both symbols follow it: `▲` points from the lower target up to the one above it, and `──▶` points left to right.
```
adr_core  (STATIC)
   ▲  INTERFACE
adr_repo_api  (INTERFACE: TaskRepository abstraction + error types)
   ▲  PUBLIC              ▲  PUBLIC         ▲  PRIVATE — final form for the STATIC realization (OQ-12 resolved, D1); graphviz-verified (P1)
adr_repo (InMemory)      adr_sqlite_repo    adr_task_management (adr::app::TaskManagement — STATIC, implemented 2026-12-12)
                          ─▶ SQLite::SQLite3  (PRIVATE)
adr_provider_adapter  (adr::provider::ModelProviderAdapter — STATIC, implemented 2026-12-13, commit ca03eb3)
   ─▶ CURL::libcurl  (PRIVATE — the concrete provider client; graphviz-verified)
   ▲  PRIVATE  [by the Composition Root; assembly place established (OQ-1 resolved) — no such edge exists yet, target not created]
(adr_task_execution — initial Composition Root; boundary recorded 2026-12-13, target not created; no build edge exists yet)
(adr_executor_adapter — STATIC; boundary recorded 2026-12-13 (Owner decision), target not created; no build edge exists yet)
   ─▶ concrete OpenCode HTTP client/integration  (PRIVATE — adapter-internal; no such edge exists yet)
adr_task_execution ─▶ adr_executor_adapter  (PRIVATE — planned; the Composition Root uses the Executor through its interface, Owner decision 2026-12-13; target not created)

adr_repo_tests         PRIVATE ─▶ adr_repo
adr_sqlite_repo_tests  PRIVATE ─▶ adr_sqlite_repo, SQLite::SQLite3
adr_task_management_tests  PRIVATE ─▶ adr_task_management, adr_repo
adr_provider_adapter_tests  PRIVATE ─▶ adr_provider_adapter
adr_provider_live_tests     PRIVATE ─▶ adr_provider_adapter
adr (executable)       PRIVATE ─▶ adr_core
adr_tests              PRIVATE ─▶ adr_core
```

The `adr_task_management` edge is **built and verified** (2026-12-12, commit
`9bf20f2`): `cmake --graphviz` confirms `adr_task_management → adr_core` (PUBLIC) and
`adr_task_management → adr_repo_api` (PRIVATE); no TM→adapter edge; the nine
pre-existing edges unchanged. The test target adds `adr_task_management_tests →
adr_task_management` and `→ adr_repo` (both PRIVATE). The `PRIVATE` visibility shown
is the final CMake expression for the STATIC realization (OQ-12 resolved, D1; see the
boundary section).

Edge semantics (verified via `cmake --graphviz`):

- `adr_repo_api → adr_core`: **Interface** — the abstraction depends on the domain and re-exports it.
- `adr_repo → adr_repo_api`: **Public** — InMemory implements the abstraction; its public header derives from `TaskRepository`.
- `adr_sqlite_repo → adr_repo_api`: **Public** — SQLite implements the abstraction; its public header derives from `TaskRepository`.
- `adr_sqlite_repo → SQLite::SQLite3`: **Private** — SQLite is a private implementation detail (PImpl) and never leaks to consumers.
- `adr_repo_tests → adr_repo`, `adr_sqlite_repo_tests → adr_sqlite_repo` and `adr_sqlite_repo_tests → SQLite::SQLite3`, `adr_tests → adr_core`, and `adr → adr_core`: **Private** — each target depends only on what it directly uses; test targets and the `adr` executable never depend on a sibling adapter.
- `adr_task_management → adr_core`: **Public** — the public API returns `Task` by value and takes `TaskStatus`.
- `adr_task_management → adr_repo_api`: **Private** — the final CMake expression of the internal dependency for the STATIC realization (OQ-12 resolved, D1). Task Management reads and writes Task state through the Repository; the dependency is internal and non-consumer-facing (ADR-CONTRACT-003 §2.4), and the public header forward-declares `TaskRepository` without exposing Repository headers. Verified with `cmake --graphviz` (probe P1, commit `9bf20f2`).
- `adr_task_management_tests → adr_task_management` and `→ adr_repo`: **Private** — the contract test target depends only on what it directly uses.
- `adr_provider_adapter → CURL::libcurl`: **Private** — the concrete provider client (STRATA, OpenAI-compatible HTTP API) is an adapter-internal detail, in the pattern of `adr_sqlite_repo → SQLite::SQLite3`; verified with `cmake --graphviz` at the committed state (commit `ca03eb3`). The adapter has no dependency on any ADR component.
- `adr_provider_adapter_tests → adr_provider_adapter` and `adr_provider_live_tests → adr_provider_adapter`: **Private** — each test target depends only on what it directly uses.
- Planned, **no edge exists yet** (targets not created; recorded for consistency with the `adr_executor_adapter` boundary section, to be verified with `cmake --graphviz` at target creation): `adr_task_execution → adr_executor_adapter` (**Private** — the Composition Root uses the Executor through its interface; Owner decision 2026-12-13) and `adr_executor_adapter → concrete OpenCode HTTP client/integration` (**Private** — adapter-internal, in the pattern of `adr_sqlite_repo → SQLite::SQLite3`).

## Invariants

- No adapter depends on another adapter.
- The abstraction is owned by `adr_repo_api`, not by either implementer.
- `SQLite::SQLite3` is private to `adr_sqlite_repo`.
- The `adr` application does not depend on `adr_repo_api` or either adapter.
- A consumer of `adr_task_management` does not receive the Repository (`adr_repo_api`) as a compile or interface dependency through it. A link-only dependency on `adr_repo_api` may remain in the consumer's link interface for symbol resolution; that does not grant compile-time access to repository headers. The invariant is fixed independently of the mechanism. OQ-12 resolved in favour of STATIC (D1, 2026-12-12); preservation is **demonstrated for the selected mechanism** on the actual target (probes P2/P3/P4, commit `9bf20f2`; independent STRATA verification PASS). The M1 negative check (`include-root-m1-task.md` §9.2) remains evidence for the candidate STATIC configuration; the P2/P3 probes run on the actual target are the proof for this component.
- `adr_task_management` does not depend on either concrete adapter; the adapters remain interchangeable.
- Physical header layout remains unchanged. Headers are not moved.
- No existing component depends on the Composition Root (`adr_task_execution`); it is an authorised wiring point, and its creation does not alter the `adr` executable invariant above.
- `adr_executor_adapter` does not depend on `adr_task_management`, `adr_result_store`, or `adr_provider_adapter` (Owner decision 2026-12-13); the OpenCode integration — HTTP client, sessions, workspaces, permissions — is private to it, and no separate component exists for those internal capabilities.
- The Executor adapter owns and mutates no Task lifecycle state: Task state changes remain governed exclusively through Task Management (ADR-CONTRACT-003) by the authority of the Orchestrator. The ADR-facing Executor semantics are fixed by ADR-CONTRACT-006 (Review); OpenCode-specific routes, identifiers, and runtime types never cross that boundary.
- Include-root configuration and include directives are intentionally changed under M1. Include paths now correspond to component boundaries.

## Related

- Architectural decision: [repository-abstraction-ownership.md](repository-abstraction-ownership.md) (Option C, approved).
- Implementation task: [repository-abstraction-implementation-task.md](repository-abstraction-implementation-task.md).
- Contract: [contracts/task-repository-contract.md](../contracts/task-repository-contract.md) (ADR-CONTRACT-001).
- Standard: [standards/interface-contract-standard.md](../standards/interface-contract-standard.md) (ADR-STD-001).
- Task Management boundary proposal: [task-management-component-boundary.md](task-management-component-boundary.md) (ARCH-PROPOSAL-007, option D).
- First-agent execution boundary proposal: [first-agent-execution-boundary.md](first-agent-execution-boundary.md) (ARCH-PROPOSAL-008, approved 2026-12-13).
- Task Management boundary establishment task: [task-management-boundary-establishment-task.md](task-management-boundary-establishment-task.md).
- Task Management contract: [contracts/ADR-contract-003.md](../contracts/ADR-contract-003.md) (ADR-CONTRACT-003, `Owner Review`).
- Executor interface contract: [contracts/ADR-contract-006.md](../contracts/ADR-contract-006.md) (ADR-CONTRACT-006, `Review`).
- Include-root refactor record: [include-root-m1-task.md](include-root-m1-task.md) (M1).
