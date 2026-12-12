# ADR-CONTRACT-003 — Task Management Interface Contract

**Document ID:** ADR-CONTRACT-003
**Document Version:** 0.1
**Interface Contract Version:** 0.1
**Interface:** `adr::app::TaskManagement` *(component identity established at Level 4 and recorded in the component inventory — see §12)*
**Status:** Approved
**Classification:** Tier 2 — Internal Component Interface *(Project Owner decision, 2026-12-12; rationale and the Tier 2/Tier 3 boundary are discussed in §0)*
**Governing Standard:** ADR-STD-001 v1.0
**Scope:** The controlled boundary through which authorized consumers perform permitted Task operations and Task lifecycle transitions.

> This contract specifies *what* the Task Management boundary guarantees to its consumers. It does not change, extend, or redefine the Task Repository contract (ADR-CONTRACT-001), the Domain model (`adr::core::Task`), or the Level 3 architectural element. It does not fix the internal design of Task Management.

---

## 0. Classification rationale (Tier 2 — Project Owner decision)

Per ADR-STD-001 §9, a **Tier 3** interface is one exposed *beyond its owning component* for use by authorized external components or integrations; a **Tier 2** interface is an internal component interface between a producer and its consumers *within* the architecture.

The classification is **Tier 2** (Project Owner decision, 2026-12-12): this interface is an internal component interface consumed within the ADR architecture by the Orchestrator and other authorized actors, in the same way ADR-CONTRACT-001 is Tier 2. It is **not** exposed to external integrations, processes, or protocols at this stage. Whether it is instead exposed beyond the ADR process (for example, through a protocol adapter to an external host) is a component-boundary question fixed at Level 4; if it is, the interface is reclassified to **Tier 3** (externally exposed) at that point. This determination does **not** presume the software component boundary of §2.2 — role separation is not proof of a separate software component. The classification is confirmed by Project Owner decision (2026-12-12; ADR-STD-001 §10.1). Regardless of tier, the specification depth here is proportionate to the criticalness, complexity, and blast radius of a controlled-lifecycle boundary (ADR-STD-001 §9), and it does **not** add responsibilities beyond those fixed at Level 3 §6.2.4. The mandatory guarantees in §2, §4, §6, §7, and §8 remain binding.

## 1. Purpose and terminology

### 1.1 Purpose

This contract defines the controlled boundary through which authorized consumers may observe and change Task state.

Task Management mediates permitted Task operations between consumers and the Domain and Repository. It ensures that Task domain invariants are respected whenever a lifecycle operation is performed, and that no consumer can persist arbitrary Task state by bypassing that boundary.

### 1.2 Terminology

- **Consumer.** Any authorized actor (the Orchestrator, or another authorized component) that invokes Task Management through its declared boundary. A consumer is *not* authorized to bypass this boundary and drive the Repository directly.
- **Permitted operation.** A Task operation whose admissibility is checked against the Domain transition rules before the Repository writes. Only permitted operations change persisted Task state.
- **Admissibility.** Whether a requested transition conforms to the Domain's permitted-transition table. Admissibility is a yes/no fact about the Domain rules; it is not a recommendation.
- **Engineering decision.** The choice of *what* the next Task state should be, or *whether* a transition should occur. This belongs to the Orchestrator's intellectual responsibility (Level 3 §6.2.4). Task Management never makes it.

## 2. Responsibility and boundary

### 2.1 Responsibility

Task Management is responsible for:

- exposing the controlled boundary through which consumers perform permitted Task operations;
- mediating every persisted Task state change between the consumer and the Domain and Repository;
- ensuring each requested transition is checked by the Domain before the Repository writes;
- persisting only the result of a permitted operation;
- preserving Task domain invariants on every state change and on every read-back.

### 2.2 Boundary by ownership

The responsibilities are separated by ownership (Level 3 §6.2.4):

- the **Domain** (`adr::core`) owns the Task model, its valid states, and the transition rules;
- the **Repository** (ADR-CONTRACT-001) owns persistence and retrieval;
- **Task Management** owns controlled operations and lifecycle management.

This separation is between **architectural responsibilities**, not between software components. A functional or responsibility boundary does not, by itself, prove or require a separate software component, library, or process (ADR-STD-001 §2, and the ADR principle that functional areas are not mechanically mapped to software components). Whether these responsibilities are realized as one or several software components is a Level 4 decision.

### 2.3 Explicit exclusions (what Task Management does NOT do)

Task Management does **not**:

- expose any raw `save`/`persist` operation to consumers;
- accept, validate, or persist an arbitrary caller-constructed `Task` state;
- decide *whether* a transition should occur or *what* the next state should be;
- advise, recommend, or rank possible next states;
- assign executors, dependencies, or resources;
- make engineering decisions on behalf of the Orchestrator;
- perform independent quality assessment;
- own or alter Stored Object, interaction-thread, or provenance state.

### 2.4 The Repository is an internal dependency, not a consumer-facing interface

The Task Repository is an internal dependency of Task Management. Consumers interact with Task Management only through the boundary defined here. No consumer is authorized to drive `TaskRepository::save`/`get`/`remove` directly to change managed Task state. Exposing direct repository mutation to consumers would defeat the boundary this contract establishes (Level 3 §8.3) and is out of scope.

This single-writer, through-Task-Management boundary **must be ensured structurally, not merely by the text of this contract**: the component inventory and the CMake dependency graph must make the Repository an internal dependency of the Task Management component rather than a symbol consumers may link against (ADR-STD-001 §2, and the `adr_repo_api` ownership pattern of ADR-CONTRACT-001 §10.1). How that structural enforcement is realized — the concrete component boundary, its declared dependencies, and the CMake edges — is a Level 4 task (see §12); this contract states the requirement and defers its structural realization.

## 3. State model (delegated to the Domain)

Task states, valid states, and the permitted-transition table belong to the Domain (`adr::core::TaskStatus`, `adr::core::kAllowedTransitions`, `adr::core::Task::transitionTo`). This contract does not restate or alter them.

Task Management treats the transition rules as authoritative and external to itself: it checks a requested transition against the Domain rules; it does not implement, extend, or override them. If the Domain table changes, admissibility changes accordingly without any change to this contract's responsibilities.

`Task::reconstitute()` is a **restore mechanism** used internally to reconstruct a stored Task for observation. It is **not** an operation exposed to consumers, and it is **not** a means to bypass the lifecycle. No operation of Task Management lets a consumer construct arbitrary state through a `reconstitute`-like path and persist it.

### 3.1 Input ranges and textual limits

`id` and `description` are subject to the textual limits defined by ADR-CONTRACT-001 §3.4: an `id` of at most **4096 bytes** and a `description` of at most **1 MiB (1,048,576 bytes)**. Every conforming Repository accepts fields within these common limits. For fields outside the common range, behavior is adapter-specific: the Repository may accept or reject the write, and if it rejects, reports `StorageError` rather than silently round, truncate, or partially store it (ADR-CONTRACT-001 §3.4). Task Management does not itself treat inputs outside the common limits as a contract-level error; it passes them through to the Repository (§5.1), does not impose tighter limits of its own, and does not silently accept and store values that the selected adapter rejects. The textual limits above are the only resource limits this contract fixes. Beyond them, behaviour for these fields is adapter-specific as stated above (the Repository may accept or reject with `StorageError`); no other resource limit, quota, or consumption guarantee is specified by this contract, and any such consumption is unspecified.

## 4. Operations

The permitted operations are `Create`, `Get`, and `Transition`. Each is a controlled operation; none is a direct repository write.

### 4.1 `Create`

**Purpose.** Introduce a new Task into the lifecycle in the initial `Pending` state.

**Input.** `id` and `description`, each non-empty and not solely whitespace (Domain validity).

**Result.** One of two outcomes:
- `Created`: the created `Task` copy in `Pending`, with `createdAt` and `modifiedAt` set by the Domain.
- `Conflict`: the existing `Task` copy, with the record left unchanged — no overwrite, even though the Repository `save` is an upsert.

**Behavior.** Reads the current Task through the Repository. If a Task with that `id` already exists, returns `Conflict`. Otherwise, constructs the Task in `Pending` through the Domain and persists it through the Repository exactly once.

**Exclusions.** Does not set any status other than `Pending`; does not assign resources or make engineering decisions.

### 4.2 `Get`

**Purpose.** Observe the current state of a Task.

**Input.** `id`.

**Result.** One of two outcomes:
- `Found`: a copy of the current `Task`.
- `NotFound`: an indication that no Task has the given `id`.

**Guarantees.** Never throws because a record is absent (consistent with ADR-CONTRACT-001 §3.2). Returns a copy: mutating it does not change stored state. `Get` does not change state and does not validate or permit any transition.

### 4.3 `Transition`

**Purpose.** Change a Task to a proposed next state, subject to Domain validation. This is the core controlled lifecycle operation.

**Input.**
- `id`;
- `proposedNextStatus` — a valid `TaskStatus` proposed by the consumer.

The caller proposes the next state. Task Management does **not** decide whether the transition should occur; it only checks admissibility. Supplying a proposed status is the consumer expressing intent, not Task Management expressing a recommendation.

**Behavior.**
1. Read the current Task through the Repository.
2. If no Task has that `id`, return the not-found outcome. A missing Task is a normal outcome of this operation, not a precondition violation.
3. Apply the requested transition to the retrieved copy through the Domain entity's own `transitionTo(proposedNextStatus)`, which is the single source of truth for both admissibility and state application. Task Management does not re-derive the transition rules through a separate table or check; it delegates to the Domain so the result cannot diverge from Domain semantics. A caller-supplied "from" state is not accepted; the check is against the current stored status only.
4. `transitionTo` returns `true` when the transition is permitted — including a transition to the same state, which is a successful no-op that leaves `modifiedAt` unchanged — and `false` when it is forbidden (for example, a transition to a different state out of a terminal state). If `true`, persist the resulting Task through the Repository exactly once. If `false`, leave stored state unchanged and return the not-permitted outcome.

**Successful result (`Applied`).** The `Task` after the transition, with the Domain-managed `modifiedAt`. For a same-state transition the returned `Task` equals the current one (no-op).

**Not-permitted result.** Identifies the `currentStatus` and the `proposedNextStatus`; stored state is unchanged.

**Not-found result.** Identifies that no Task has the given `id`; a normal, non-error outcome.

**Precondition.** `id` is valid (§5.1); `proposedNextStatus` is a valid `TaskStatus`. The existence of the Task is not a precondition — its absence yields the not-found outcome.

**Postcondition.** On `Applied`, the current state equals `proposedNextStatus` (or is unchanged for a same-state no-op); on any other outcome, the stored state is unchanged.

**Exception safety.** Strong for failures before and during the Repository write — on any such failure the prior stored state is fully preserved (ADR-CONTRACT-001 §6.2/§6.3). Exceptions outside the contract's error categories (§6.3) that could escape after a successful write are not covered by this guarantee; the phase-qualified semantics are stated in §7.1.

This operation enforces the controlled boundary: the Domain checks the transition (§2.1), the Repository writes only the result of a permitted operation (§2.1), and Task Management reports admissibility only — it never advises or decides whether the transition should occur (§2.3, §1.2).

### 4.4 Result shape (observable semantics)

The result of each operation is a value that identifies a **kind** and carries the relevant observable payload:
- `Create`: `Created` (the created `Task` copy) or `Conflict` (the existing `Task` copy).
- `Get`: `Found` (the current `Task` copy) or `NotFound`.
- `Transition`: `Applied` (the updated `Task` copy), `NotPermitted` (the `currentStatus` and `proposedNextStatus`), or `NotFound`.

The exact C++ type of each result is **provisional** and deferred to Level 4; the observable semantics above are binding.

## 5. Preconditions, postconditions, and invariants

### 5.1 Preconditions

A **valid `id`** is a non-empty string that is not solely whitespace (Domain validity; consistent with ADR-CONTRACT-001 §3.4). This criterion is common to all three operations:

- `Create`: `id` and `description` are valid (non-empty, not solely whitespace). The common textual limits in §3.1 are **not** a Task Management precondition: inputs within the common limits are accepted by every conforming Repository, and inputs beyond them are passed through to the Repository, which may accept or reject them with `StorageError` (see §3.1).
- `Transition`: `id` is valid; `proposedNextStatus` is a valid `TaskStatus`.
- `Get`: `id` is valid.

An empty or whitespace-only `id` is invalid input (error category 1 in §6.3) at any of the three operations and is rejected before any Repository access. No implementation may silently assume undocumented preconditions (ADR-STD-001 §3.3).

### 5.2 Invariants (the controlled-boundary guarantees)

1. **No arbitrary direct save.** No operation exposes a raw repository write. The only operations that change persisted Task state are `Create` and `Transition`.
2. **Domain-checked transitions.** Every requested transition is checked against the Domain rules against the current stored state before any write.
3. **Authorized writes only.** The Repository is written only as the result of a permitted `Create` or `Transition`.
4. **`reconstitute` is restore, not a shortcut.** `Task::reconstitute()` is used internally only to reconstruct stored state for observation; no operation lets a consumer persist arbitrary state through a `reconstitute`-like path.
5. **Control is not a decision.** Task Management reports whether a transition is permitted; it never advises, recommends, ranks, or decides whether a transition should occur. The engineering decision remains with the consumer (the Orchestrator).
6. **Invariant preservation.** Task domain invariants hold after every operation and on every read-back.

## 6. Results and error semantics

This contract distinguishes three dimensions that must not be conflated:

- **Operation results** — the observable outcome returned by an operation call. These are normal outcomes, never errors.
- **Causes of normal results** — the reasons an operation returns a normal result. A Domain rule violation, for example, is the cause of a `NotPermitted` result; it is expressed *through* that result, not through an exception.
- **Error categories** — failures in the ADR-STD-001 §3.4 sense that cause an operation to throw. They reuse the Repository error taxonomy (`RepositoryError` / `StorageError`, ADR-CONTRACT-001 §5).

### 6.1 Operation results

Every operation returns exactly one of the following normal results:

- `Created` (`Create`) — the new Task was persisted.
- `Conflict` (`Create`) — a Task with that `id` already exists; the existing record is left unchanged.
- `Found` (`Get`) — a copy of the current Task.
- `NotFound` (`Get`, `Transition`) — no Task has the given `id`.
- `Applied` (`Transition`) — the transition was permitted and persisted.
- `NotPermitted` (`Transition`) — the Domain rules did not permit the requested transition from the current stored state; the stored state is unchanged.

`Conflict` and `NotPermitted` are normal results, not errors. `NotPermitted` reports that the Domain disallowed the requested transition; the *reason* for that result is a Domain rule violation (cause §6.2 below), but the result itself is normal and is never surfaced as an exception.

### 6.2 Causes of normal results

These are the reasons an operation returns a normal result. They are not errors and never cause an exception; they are expressed *through* the returned result.

- **Domain rule violation.** The reason a `Transition` returns `NotPermitted`: the Domain rules do not permit the transition from the current stored state. This cause is expressed through the `NotPermitted` result (§6.1), not through an exception.

### 6.3 Error categories

1. **Invalid input / violated preconditions.** An invalid `id` (§5.1), or a `proposedNextStatus` that is not a valid `TaskStatus`. Rejected before any write, reported as `std::invalid_argument` (Project Owner decision, 2026-12-12, following ADR-CONTRACT-001 §5). No new exception type is introduced. This category is distinct from the normal `NotPermitted` result (§6.1), from infrastructure failures surfaced as `StorageError` (category 2), and from unexpected programming errors (category 3).
2. **Infrastructure / operational failures.** Repository open/read/write/schema failures, surfaced as `StorageError` (a subclass of `RepositoryError`).
3. **Unexpected programming errors.** Internal defects; not normal outcomes; never masked as a normal result.

An error MUST NOT be reported as a successful operation result, and a `NotPermitted` result MUST NOT be reported as an infrastructure failure (error category 2).

## 7. Side effects and guarantees

### 7.1 Exception safety and atomicity, per operation

The strong guarantee below is stated per phase of an operation: failures before the Repository write, the write itself, and completion after a successful write. It is not inferred from the Repository guarantee alone (ADR-CONTRACT-001 §6.2/§6.3), which covers the write phase only.

- **`Create`:** strong for failures before and during the Repository write. An invalid `id`/`description` is rejected before any Repository access (§5.1, §6.3 category 1): no record is created and stored state is unchanged. A failure of the existence-check read (§4.1) occurs before any write: stored state is unchanged. If the Repository write fails, the prior repository state is fully preserved and no record is created (ADR-CONTRACT-001 §6.2 strong guarantee). A conflict on an existing `id` leaves the existing record unchanged.
- **`Get`:** non-mutating. It never changes logical repository contents; on an infrastructure failure it throws and returns no half-read Task.
- **`Transition`:** strong for failures before and during the Repository write. The Domain check runs on a copy obtained from `Get` (a non-mutating read), so an invalid `proposedNextStatus` is rejected before any write (§5.1, §6.3 category 1) and a Domain-check failure leaves stored state unchanged with no write having occurred. A read failure occurs before any write: stored state is unchanged. The Repository is written at most once, and if the write fails the Repository's strong guarantee (ADR-CONTRACT-001 §6.2/§6.3) preserves the prior state. A non-success outcome (`NotPermitted`, `NotFound`) leaves stored state unchanged.
- **Completion after a successful write.** After the Repository write succeeds, the operation's remaining work is to return its result; no further state change occurs. No exception of this contract's error taxonomy (§6.3) can escape at that point: category 1 (`std::invalid_argument`) is rejected before any write, and category 2 (`StorageError`) arises only from the Repository write, which has already succeeded. Exceptions outside the taxonomy — for example, `std::bad_alloc` while constructing the returned `Task` copy, a failure mode recognised in ADR-CONTRACT-001 §6.3 — are **not covered** by this guarantee; behaviour for such an exception after a committed write is unspecified. The contract does not require that no exception escape after a successful write, and makes no claim beyond the phases stated above.

### 7.2 Persistence and adapter-specific durability

A successful `Create` or `Transition` writes the resulting Task through the configured Repository adapter exactly once. "Persisted" means written through to that adapter; it does **not** by itself promise survival across a process restart. Restart durability is adapter-specific and is a common guarantee only for adapters that provide it (for example, the SQLite adapter, ADR-CONTRACT-001 §8.2), not for the InMemory adapter (ADR-CONTRACT-001 §8.1). This contract makes no durability promise beyond what the selected adapter provides.

### 7.3 Timestamp semantics and determinism

`Create` and `Transition` obtain their timestamps from the Domain, which uses the system clock. The Domain guarantees `modifiedAt >= createdAt` and does not let `modifiedAt` move backwards on clock regression. Task Management fabricates no timestamps. Because timestamp values depend on a nondeterministic source (the wall clock), any observable behavior that would depend on those values must be controllable, testable, and reproducible under a controlled or injected clock, per ADR-STD-001 §3.5. How the Domain's time source is exposed as controllable or injectable is **not** defined here; it is an open design question, deferred to Level 4, to be resolved within the determinism requirement of this section without weakening it.

### 7.4 Concurrency and thread-safety

Neither the Domain nor the Repository adapters provide thread-safety; concurrent access is unsupported and unspecified. Task Management inherits this: no thread-safety guarantee is made. If concurrency is ever supported, the guarantees in this section and the verification strategy (§10) must change (ADR-STD-001 §3.5).

### 7.5 Idempotency

`Create` is not idempotent: a second call for an existing `id` returns a conflict and changes no state.

`Transition(id, proposedNextStatus)` is **idempotent in its effect on Task state, when applied repeatedly without an intervening state change**: the second and subsequent applications are same-state no-ops (see §4.3), so repeated application converges to the same state as a single application. This is a claim about the resulting Task state only. It is **not** a claim that every call returns the same result — every application returns `Applied`, while subsequent applications are same-state no-ops — and it is **not** a guarantee when other operations change the Task state between calls.

### 7.6 Retry safety

Retry behaviour follows from the per-operation guarantees (§7.1) and the idempotency claims (§7.5); it is not inferred from the absence of asynchronous operations.

- **After a failure (exception).** A retry after an exception is safe only insofar as the failed call did not commit its state change before the exception escaped. For every exception of this contract's error taxonomy (§6.3), that condition holds: such exceptions arise only before or during the Repository write, and the strong guarantee (§7.1) preserves the prior stored state in both phases (`Create`: no record is created; `Transition`: the existing record is unchanged), so retrying re-attempts from the preserved state. For exceptions outside the taxonomy (§7.1 — completion phase), the preceding call may have committed its state change before the exception escaped; retry safety for such an exception is not guaranteed. `Get` is non-mutating (§7.1); a retry after any exception it throws has no effect on stored state. No partial state results from a failed operation in either case.
- **`Create`.** A retry after success returns `Conflict` and changes no state (§7.5): repeated calls converge to the same stored state (the Task exists), though the returned result differs (`Created` then `Conflict`).
- **`Transition`.** A retry with the same `id` and `proposedNextStatus` is a same-state no-op after the first application (§7.5): repeated application converges to the same state and returns `Applied`. This holds **only when no intervening operation changes the Task state**; if the state changed between calls, retry safety is not guaranteed (§7.5).
- **`Get`.** Non-mutating (§7.1); a retry has no effect on stored state.

This contract does not define transactional grouping for retries and specifies no retry limit or back-off (consistent with ADR-CONTRACT-001 §6.4).

### 7.7 Transaction boundaries

Atomicity is per-operation (§7.1): each successful `Create` or `Transition` performs exactly one Repository write (§7.2), and for failures before and during the Repository write the prior stored state is fully preserved (§7.1). **No multi-operation transaction boundary is specified by this contract.** Each operation is an independent unit; there is no transaction spanning multiple operations (for example, `Create` followed by `Transition`). This is consistent with the Repository contract, which provides no multi-operation transaction boundary (ADR-CONTRACT-001 §6.2).

### 7.8 Timeout and cancellation

Timeout and cancellation behaviour is **not provided** by this interface and is unspecified. The interface exposes only the by-value operations of §4, which return a result or throw (§13); §11 excludes parallel execution and coordination, and no asynchronous or cancellable surface is specified. No timeout, cancellation token, or interruption mechanism is part of this contract.

## 8. Independence from engineering authority and from other state

### 8.1 Independence from engineering decisions

Task Management mediates *how* a permitted change is carried out; it does not exercise the intellectual authority to decide *what* should change. A consumer supplies intent (the proposed next state); Task Management supplies admissibility and controlled execution. This preserves the Level 2 separation between the Orchestrator's intellectual responsibility and the controlled boundary that executes it.

### 8.2 Independence from other state

- Changing Task state does not create, modify, or delete Stored Objects.
- Changing Task state does not modify interaction-thread history.
- Task Management does not read engineering intent from Task state, nor does it report engineering assessment.
- Relationships between Tasks and Stored Objects, threads, or execution activities are managed outside this contract.

## 9. Relationship to ADR-CONTRACT-001

Task Management is built on top of the Task Repository. It consumes `TaskRepository` (ADR-CONTRACT-001) as an internal dependency and does not restate, extend, or override that contract.

- The Repository contract fixes the common guarantees between interchangeable persistence implementations.
- This contract fixes the controlled-application boundary above the Repository.
- Task Management is the sole writer to the Repository on behalf of consumers; it applies the Domain check that the Repository itself does not perform (ADR-CONTRACT-001 §4.2).

The two contracts are distinct and complementary. This contract is **not** an expansion of ADR-CONTRACT-001, and ADR-CONTRACT-001 does not authorize consumers to bypass the Task Management boundary.

## 10. Conformance and verification

Per ADR-STD-001 §5, every supported interface has an associated verification strategy, proportionate to its tier (Tier 2 — internal component interface). The applicable verification methods for this contract are identified below; the detailed guarantee-to-method mapping and verification design remain open (OQ-6) and are not fixed by this contract. The same contract-test suite should be executable against any implementation of this boundary. Contract tests must derive expected behavior from this contract, not from the implementation being tested, and must verify externally observable behavior (ADR-STD-001 §5).

Applicable verification includes:

- **State-transition and invariant tests:** every permitted and forbidden transition from every current status, verified to match the Domain entity's own `transitionTo` (the single source of truth for admissibility and application); a forbidden transition returns `NotPermitted`, and a same-state transition returns `Applied` as a no-op.
- **Controlled-boundary tests:** no operation persists an arbitrary caller-constructed `Task`; only `Create` and `Transition` change persisted state; there is no raw `save` operation.
- **Control-is-not-a-decision tests:** no operation returns a recommendation, suggestion, or ranking; `Transition` returns only admissibility.
- **Restore-vs-lifecycle test:** no operation lets a consumer restore arbitrary state through a `reconstitute`-like path; `reconstitute` is not exposed.
- **Error-semantics tests:** the three categories (§6) are distinguishable — invalid input is observable as `std::invalid_argument` (category 1); a `NotPermitted` result is never an infrastructure error, and an infrastructure failure is never reported as `Applied`.
- **Atomicity/exception-safety tests:** verify that, for failures before and during the Repository write, the prior stored state is unchanged — `Create`: no record is created; `Transition`: the existing record is unchanged (§7.1 strong guarantee). They do not establish a guarantee for exceptions outside the contract's error categories (§6.3) that escape after a successful write (the completion phase of §7.1).
- **Independence tests:** a Task state change does not alter Stored Objects or interaction-thread state.

## 11. Explicitly out of scope

This contract does not define:

- executor, dependency, or resource assignment;
- task decomposition, hierarchy, or scheduling;
- parallel execution or coordination;
- result integration or acceptance;
- independent quality assessment or context separation;
- Stored Object, provenance, or interaction-thread state;
- administrative Task deletion, archival, retention, or field-level modification (v1 exposes only `Create`, `Get`, and `Transition`); a future surface of this kind, if introduced, must honor the same controlled-boundary invariants;
- listing, querying, or filtering across many Tasks (a future query surface, if introduced, must honor the same controlled-boundary invariants);
- authorization and access control beyond "authorized consumer" (a future refinement belongs to a separate contract);
- the internal structure, message schema, or topology of Task Management.

These subjects require separate design decisions where applicable.

## 12. Architectural placement

Task Management is a **Level 3 architectural element** (Level 3 §6.2.4). Its concrete boundary — component identity, permitted dependencies, and the single-writer relationship to the Repository — is established under Owner authorisation (2026-12-10) and recorded in the component inventory (`docs/architecture/component-boundaries.md`, `adr_task_management`); see also the boundary-establishment record (`docs/architecture/task-management-boundary-establishment-task.md`).

What is **deferred to Level 4** is the internal structure of Task Management, the precise set of permitted operations, and the interaction mechanisms through which it is reached. This contract specifies the externally observable interface only; it does not fix that internal design.

The precise permitted-operation set in §4 is a provisional specification of the boundary. It may be refined at Level 4 **within** the responsibility and boundary fixed at Level 3 §6.2.4, but it must **not** expand Task Management's authority — in particular, it must not give Task Management the power to make engineering decisions or to persist state without Domain validation.

### 12.1 Lifecycle precondition

This contract must not be advanced to `Review` or `Approved`, and implementation must not begin against it, until:

- the concrete Task Management component boundary (namespace, type, permitted dependencies) is established at Level 4; and
- that element is recorded in the component inventory (see ADR-STD-001 §2).

Establishing the concrete boundary is a Level 4 task and is a precondition for advancing this contract. It does not change the semantics stated in this document.

## 13. Object ownership and lifetime

- `Create`, `Get`, and `Transition` take their inputs by value — `id` for every operation, `description` for `Create`, and `proposedNextStatus` for `Transition`. The outcomes that carry a Task — `Created` and `Conflict` (`Create`), `Found` (`Get`), and `Applied` (`Transition`) — return a `Task` **copy** by value; `NotFound` and `NotPermitted` carry no Task (§4.4). Task Management neither borrows nor retains caller-owned input data across a call, and no operation accepts a `Task` from the caller (consistent with ADR-CONTRACT-001 §6.1).
- The caller owns the returned copy; Task Management retains ownership of its own stored copy. Mutating a returned copy does not change stored state.
- No operation exposes or transfers ownership of internal storage. No caller-owned resource is retained or transferred.
- **Copy-cost model.** Copying is part of the interface behaviour: the outcomes that carry a `Task` — `Created` and `Conflict` (`Create`), `Found` (`Get`), and `Applied` (`Transition`) — each return a `Task` copy by value (§4.4); `NotFound` and `NotPermitted` carry no Task. Each returned copy is an independent value — mutating it does not change stored state (above). A copy carries the Task's fields as defined by the Domain model (§3); the textual contribution of its fields is bounded by the limits of §3.1 (at most 4096 bytes of `id`, at most 1 MiB of `description`), so the `description` field can dominate the size of a returned copy. These limits bound only the textual contribution; they do not bound the complete in-memory size of a `Task` object (other fields — status and timestamps — also occupy space). No performance, allocation-count, or move-semantics guarantee is made; those are implementation concerns outside this contract.

## 14. Compatibility and versioning

- The observable interface is stable. A change to observable behavior — what an operation returns, when it returns `Applied`/`NotPermitted`/`NotFound`, what it throws, or the set of permitted operations — is a **contract change** even if signatures are unchanged (ADR-STD-001 §3.6).
- This contract makes no promise about on-disk format, schema, or internal versioning; such concerns are adapter-specific and out of scope (ADR-CONTRACT-001 §7).
- Breaking changes require the change process in ADR-STD-001 §7 and Project Owner approval (§10.1). No component may independently redefine the semantics of this shared interface (ADR-STD-001 §7).

---

*Approved — Project Owner decision (2026-12-12; ADR-STD-001 §6, §10.1). Lifecycle: Owner Review → Review (2026-12-12, administrative advancement) → Approved.*
