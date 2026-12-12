# ADR-CONTRACT-005 — Result Store Interface Contract

**Document ID:** ADR-CONTRACT-005
**Document Version:** 0.1
**Interface Contract Version:** 0.1
**Interface:** `adr::result::ResultStore` *(component identity recorded in the component inventory, 2026-12-13 — see §11)*
**Status:** Approved
**Classification:** Tier 2 — Internal Component Interface *(confirmed by Project Owner decision, 2026-12-13 — see §0)*
**Governing Standard:** ADR-STD-001 v1.0
**Scope:** The boundary through which an authorized consumer durably persists execution results and their association with the originating Task, and retrieves stored results independently of any Task access.

> This contract specifies *what* the Result Store boundary guarantees to its consumers. It does not change or extend ADR-CONTRACT-001 (Task Repository), ADR-CONTRACT-002 (Stored Object), or ADR-CONTRACT-003 (Task Management); it does not define the Model Provider Adapter boundary (ADR-CONTRACT-004); and it does not fix the internal design or storage mechanism of the Result Store. It was drafted under the Owner authorisation of 2026-12-13 (D6, limited to drafting) and **approved by the Project Owner on 2026-12-13** (ADR-STD-001 §6, §10.1); the approval authorises implementation against this contract under ADR-STD-001 §6, and no implementation has been authorised or begun by it.

---

## 0. Classification rationale (Tier 2 — confirmed by Project Owner, 2026-12-13)

Per ADR-STD-001 §9, a **Tier 3** interface is one exposed *beyond its owning component* for use by authorized external components or integrations; a **Tier 2** interface is an internal component interface between a producer and its consumers *within* the architecture.

This interface is consumed within the ADR architecture by the composition context (`adr_task_execution`, ARCH-PROPOSAL-008 D3) and by no external integrator at this stage; ARCH-PROPOSAL-008 §6.2 records "Tier 2 expected". The classification is **Tier 2**, confirmed by Project Owner decision (2026-12-13; ADR-STD-001 §10.1). The specification depth below is proportionate to the criticalness, complexity, and blast radius of a durable-persistence boundary (ADR-STD-001 §9).

## 1. Purpose and terminology

### 1.1 Purpose

This contract defines the boundary through which execution results are durably persisted and independently retrieved, with their association to the originating Task. The Result Store owns the persisted execution-result records and their Task association.

**Architectural principle (approved, ARCH-PROPOSAL-008 §5.2):** the Result Store supports the **independent existence, retrieval, and further development of results, without making the Task a container for them**. The Task entity carries no result field; the association is data owned by this component (§3.1). Future relationships between results (derivation, aggregation, supersession) remain a future design task and are not part of this contract (§9).

### 1.2 Terminology

- **Consumer.** Any authorized actor (in the first slice, the composition context `adr_task_execution`) that invokes the Result Store through its declared boundary.
- **Execution result.** The record of one execution outcome: the invocation outcome, the response text when one was returned, the originating Task identifier, provider identity when known, and the creation timestamp (§3.2).
- **Result reference.** The store-assigned identifier of a persisted result record (§3.3), usable for retrieval after application restart.
- **Task association.** The data link between a result record and its originating Task id (§3.1). It is **not** a field of Task, **not** part of ADR-CONTRACT-001, and **not** a Stored Object relationship (ADR-CONTRACT-002 untouched).
- **Invocation facts — instructed / sent / processed.** Three distinct facts that must not be conflated (ARCH-PROPOSAL-008 §5.2): the adapter being *instructed* to perform an invocation is not equivalent to the request being *sent*, nor to the provider having *processed* it. A stored record reflects what was recorded about one invocation attempt; it establishes none of these facts by itself beyond its recorded outcome (§3.2, §6.2).

## 2. Responsibility and boundary

### 2.1 Responsibility

The Result Store is responsible for:

- durable persistence of execution results and their association with the originating Task;
- retrieval of stored results by Task id and by result reference, independently of any Task access;
- persistence confirmation: a successful store operation reports that the result was durably persisted and retrievable after application restart (§6.2);
- all-or-nothing semantics per store operation: no partial record is reported as successful (§6.2).

### 2.2 Boundary by ownership

- the **Result Store** (this contract) owns persisted execution-result records and their Task association;
- **Task lifecycle** is owned by Task Management (ADR-CONTRACT-003) and the Domain (`adr::core`) — untouched;
- **Task record persistence** is owned by the Repository (ADR-CONTRACT-001) — untouched; a Task transition never modifies or deletes stored results, and a Task removal does not automatically delete its results (§8.2);
- **result production** is owned by the Model Provider Adapter boundary (ADR-CONTRACT-004) — this component neither invokes providers nor interprets content.

This separation is between **architectural responsibilities** recorded as component boundaries (ADR-STD-001 §2; `docs/architecture/component-boundaries.md`, 2026-12-13). The Result Store is **not** a second Task repository: the name "store" is used deliberately, and "repository" remains established vocabulary tied to `TaskRepository` and ADR-CONTRACT-001 (ARCH-PROPOSAL-008 §5.2).

### 2.3 Explicit exclusions (what the Result Store does NOT do)

The Result Store does **not**:

- own, read, write, or interpret any Task state; it performs no Task lifecycle or state-transition operation;
- validate that a supplied Task id refers to a real Task — it accepts an id string; ensuring the id refers to a real Task is the caller's responsibility (the composition context obtains it through Task Management) (§3.1);
- decide or imply result approval, acceptance, correctness, or completion of the originating Task (§6.3);
- make engineering decisions of any kind;
- perform automatic deletion, archival, or retention — those are administrative operations over stored data, distinct from Task lifecycle transitions (Level 3 §6.3 roadmap category) and outside this contract (§8.3);
- interpret result content — the response text is stored and returned as opaque data;
- introduce provenance, derivation, aggregation, or supersession relationships between results (§9);
- inherit any Stored Object semantics — ADR-CONTRACT-002 remains Draft/gated and untouched; result records are not Stored Objects (§9).

## 3. Operations and data

### 3.1 Task association

Stored as data owned by this component: each result record carries the **Task identifier** it belongs to, supplied by the caller as a string. The association is not a field of Task (the Task model is untouched), not part of ADR-CONTRACT-001, and not a Stored Object relationship. The store does not validate Task existence (§2.3). **A Task may have multiple results**; no one-to-one Task–Result relationship is imposed (Owner decision, ARCH-PROPOSAL-008 §13 Q4 resolved 2026-12-13).

### 3.2 Record content

A result record carries, at minimum:

- the **Task identifier** (string, as supplied by the caller);
- the **outcome representation** — the record stores the invocation outcome **type**: `Succeeded`, `ProviderError`, or `ProviderUnavailable` (the outcome kinds of ADR-CONTRACT-004 §3.1) — and the **response text when the provider returned one**: on `Succeeded` the response text is available and stored; a `ProviderError` record stores provider-supplied error detail text when the provider returned one, and may store none; a `ProviderUnavailable` record stores no response text. The outcome type carries the fact content: a `ProviderError` record establishes that the provider responded; a `ProviderUnavailable` record establishes only that no response was received — whether the request was sent or processed remains unknown (§1.2). **Absence of response text must not be interpreted in either direction** (ARCH-PROPOSAL-008 §5.2): it does not establish that the request was sent or processed, and it does not establish that no invocation was attempted;
- the **provider identity**, when known — recorded when the producing invocation's outcome carries it; absent when not known;
- the **creation timestamp** — assigned by the store at persistence time (§6.5).

The exact C++ record type is provisional (deferred to Level 4 / implementation within the semantics fixed here); the observable content and semantics above are binding (pattern: ADR-CONTRACT-003 §4.4). No speculative metadata, schema extension, or relationship field is part of this contract (§9).

### 3.3 Operations

Three operations. The exact C++ spelling is provisional (§3.2); the observable semantics are binding.

**`store(record) → Stored(reference)`** — persists one result record. On success, returns a **result reference**: a store-assigned identifier of the persisted record, unique among stored results, usable for retrieval (§3.4) after application restart (§6.2). The caller does not supply the reference; the caller does not supply the creation timestamp (§6.5). A successful store is all-or-nothing: no partial record is reported as successful (§6.2).

**`getByTaskId(taskId) → results`** — returns the result records associated with the given Task id. A Task id with no stored results yields an empty result set — a normal outcome, not an error. This is the association query; it does not load or modify any Task (§8.1).

**`getByReference(reference) → Found(result) | NotFound`** — returns the single result record with the given reference. An unknown reference yields `NotFound` — a normal, non-error outcome (pattern: ADR-CONTRACT-003 §4.2 `NotFound`).

**Retrieval independence.** Results are independently retrievable: a consumer accesses a single result by reference without loading or carrying all results of the Task, and no operation of this contract loads results as a side effect of any Task access — Task access belongs to Task Management and the Repository, which know nothing of this component (§8.1). The architectural principle of §1.1 holds at the operation level: results exist, are retrieved, and can be further developed independently of the Task.

### 3.4 Data ownership and lifetime

- Inputs are taken by value; the component retains no caller-owned resource across a call.
- Returned records are owned copies; mutating a returned copy does not change stored state.
- The result reference is an opaque-to-caller identifier; the component assigns and interprets it. No operation exposes or transfers ownership of internal storage.

## 4. Preconditions, postconditions, and invariants

### 4.1 Preconditions

- `store`: the record carries a valid Task identifier — non-empty and not solely whitespace (the established ADR textual-validity convention, ADR-CONTRACT-001 §3.4; ADR-CONTRACT-003 §5.1) — and a well-formed outcome representation (§3.2). An invalid record is rejected before any persistence attempt (§5.1).
- `getByTaskId`: the Task identifier is valid (§4.1 pattern for `store`).
- `getByReference`: no precondition beyond a supplied reference value; an unknown reference is the normal `NotFound` outcome (§3.3), not a precondition violation.

This contract fixes **no byte limits of its own** on stored text fields; storage-mechanism limits are private implementation facts (§6.2, §11). No implementation may silently assume undocumented preconditions (ADR-STD-001 §3.3).

### 4.2 Postconditions

- `store` success: the record is durably persisted (§6.2) and retrievable by the returned reference, including after application restart; exactly one record was created.
- `getByTaskId`: the returned set equals the stored records associated with that Task id at call time; no state is modified.
- `getByReference` `Found`: the returned record equals the stored record; no state is modified.

### 4.3 Invariants

1. **Immutability of stored records.** A stored record is never modified by any operation of this contract; there is no update operation (§9).
2. **Association integrity.** A result record's Task identifier is fixed at persistence and never changes.
3. **No Task coupling.** No operation reads, writes, or infers Task state; no Task access triggers any load of results (§8.1).
4. **All-or-nothing persistence.** No partial record is ever reported as successfully stored (§6.2).
5. **No lifecycle meaning.** No stored record, and no retrieval outcome, implies approval, acceptance, correctness, or Task completion (§6.3).

## 5. Error semantics (ADR-STD-001 §3.4)

### 5.1 Category 1 — invalid input / violated preconditions

An invalid Task identifier (§4.1) or a malformed record is rejected **before any persistence attempt**, reported as `std::invalid_argument` (the established pattern of ADR-CONTRACT-001 §5 and ADR-CONTRACT-003 §6.3; no new exception type is introduced).

### 5.2 Categories 2/4 — infrastructure and operational failures

Storage-mechanism failures (open/read/write failures of the private mechanism) are reported as `ResultStoreError` — a component-local error type defined by this contract. **No repository error type is reused**: the component has no dependency on `adr_repo_api` or either adapter (§11), and `StorageError` belongs to the Repository domain. A storage failure never yields a successful store confirmation, and no partial record is reported as stored (§4.3).

### 5.3 Category 3 — domain rule violations

Not applicable: the component enforces no domain rules; it stores and retrieves records (§2.3). Task-existence validation is explicitly **not** a domain rule of this component (§3.1).

### 5.4 Category 5 — unexpected programming errors

Internal defects; not normal outcomes; never masked as a normal result or as a successful store. If continuing threatens the integrity of stored state, fail-fast applies (ADR-STD-001 §3.4).

## 6. Side effects and guarantees (ADR-STD-001 §3.5)

### 6.1 Persistent state modifications

A successful `store` is the only operation that modifies persistent state: it creates exactly one record. Retrieval operations are non-mutating. No operation deletes, archives, or modifies a stored record (§4.3, §8.3).

### 6.2 Atomicity, transaction boundaries, and durability

**Atomicity is per store operation:** each successful `store` creates exactly one record; on any failure the operation leaves no partial record reported as successful (all-or-nothing per store operation, ARCH-PROPOSAL-008 §5.2). **No multi-operation transaction boundary is specified** — there is no transaction spanning multiple store operations (consistent with ADR-CONTRACT-001 §6.2 and ADR-CONTRACT-003 §7.7).

**Durability guarantee (stated by this contract itself).** A successful `store` guarantees that:

- the result content has been persisted **outside transient process memory**;
- the returned result reference can be used to retrieve the record **after an ADR application restart**;
- the record remains associated with the same Task identifier.

This wording follows the established pattern of ADR-CONTRACT-002 §7 (cited as an example of how such a guarantee is expressed; C2 itself is Draft and establishes no approved guarantee). Restart durability is **not** inherited from the general Repository Contract: ADR-CONTRACT-001 §7 is version-agnostic about on-disk format, schema, and persistence versioning, and established restart durability in ADR is an adapter-specific property (ADR-CONTRACT-001 §8.2, `SQLiteTaskRepository`). This contract therefore states the guarantee itself; the concrete mechanism is a private implementation detail (§11) and the mechanism choice (SQLite assumed for the slice — ARCH-PROPOSAL-008 §13 Q5, open) is not fixed by this contract. The guarantee does not, by itself, cover physical destruction or loss of the underlying storage infrastructure (pattern: ADR-CONTRACT-002 §7).

### 6.3 Persistence confers no status

**Storing a result confers no approval or acceptance status on it and establishes no provenance or derivation relationship between stored items** (ARCH-PROPOSAL-008 §5.2; Level 4 §3.8: completion of an execution activity does not, by itself, imply completion of the corresponding Task). A persisted result establishes that the result was stored — not that the Task was completed, accepted, or correct. No operation of this contract infers or reports Task lifecycle state.

### 6.4 Idempotency and retry safety

`store` is **not idempotent**: each successful call creates one new record; a repeated store of equivalent content creates a second record with a distinct reference. No exactly-once claim is made (ARCH-PROPOSAL-008 §5.2). Retry safety: after a failed `store` (no record reported as stored, §6.2), a repeated store is a fresh attempt that creates at most one record; no partial state results from a failed operation. Retrieval operations are non-mutating; a retry has no effect on stored state. This contract specifies no retry limit or back-off (consistent with ADR-CONTRACT-001 §6.4).

### 6.5 Timestamp semantics and determinism

The creation timestamp is assigned by the store at persistence time, from the system clock. This is an **explicit nondeterministic dependency** (ADR-STD-001 §3.5): observable behavior that would depend on timestamp values must be controllable, testable, and reproducible under a controlled clock in contract tests; no ordering guarantee across results is specified by this contract (retrieval order of `getByTaskId` is unspecified). The store fabricates no other time-dependent behavior.

### 6.6 Resource ownership and limits

Inputs and outputs are owned copies (§3.4). No contract-level byte limits, quotas, or consumption guarantees are fixed; storage-mechanism limits are private implementation facts. Externally observable resource consumption beyond the stated per-operation effects (§6.1) is unspecified.

### 6.7 Timeout and cancellation

Timeout and cancellation behaviour is **not provided** by this interface and is **unspecified** (explicitly documented per ADR-STD-001 §3.5 and §8, following the recorded precedent of ADR-CONTRACT-003 §7.8). No timeout parameter, cancellation token, or interruption mechanism is part of this contract.

### 6.8 Concurrency and thread-safety

No thread-safety guarantee is made; concurrent access is unsupported and unspecified (consistent with ADR-CONTRACT-003 §7.4). The first slice performs one synchronous store and retrieval at a time. If concurrency is ever supported, this section and the verification strategy (§8) must change (ADR-STD-001 §3.5).

### 6.9 Exception safety and copy-cost model (ADR-STD-001 §3.2)

**Exception safety, per operation.** `store`: strong for failures within this contract's error taxonomy (§5) — on any such failure no partial record is reported as successful and the stored state is unchanged (§6.2 all-or-nothing); category-1 errors are rejected before any persistence attempt (§5.1), and storage failures are reported as `ResultStoreError` (§5.2). Exceptions outside the taxonomy — for example `std::bad_alloc`, a failure mode recognised in ADR-CONTRACT-001 §6.3 — are not covered; behaviour beyond the exception escaping is unspecified. `getByTaskId` and `getByReference`: non-mutating — on a storage failure they throw `ResultStoreError` and return no half-read record; no state is changed. This contract does not claim a stronger guarantee than it provides (ADR-STD-001 §3.2).

**Copy-cost model.** Copying is part of the interface behaviour: each retrieval returns independent owned copies of the records (§3.4), including their response text; `getByTaskId` returns a set of such copies for the associated records. The size of these copies is bounded by the stored content — this contract fixes no byte limits (§4.1) — so the response text can dominate the size of a returned record. No performance, allocation-count, or move-semantics guarantee is made; those are implementation concerns outside this contract (pattern: ADR-CONTRACT-003 §13).

## 7. Compatibility and versioning (ADR-STD-001 §3.6)

- The observable interface is stable. A change to observable behavior — what an operation returns, when `NotFound` occurs, what it throws, or the operation set — is a **contract change** even if signatures are unchanged.
- This contract makes no promise about on-disk format, schema, or internal versioning of the storage mechanism; such concerns are private implementation details and out of scope (the durability guarantee of §6.2 is stated independently of them).
- Breaking changes require the change process in ADR-STD-001 §7 and Project Owner approval (§10.1). No component may independently redefine the semantics of this shared interface (ADR-STD-001 §7).

## 8. Relationship to Task state and to other components

### 8.1 Independence from Task access

Results are independent of Task state transitions: a Task transition never modifies or deletes stored results; retrieving results is never a side effect of accessing a Task. Task access belongs to Task Management and the Repository, which have no dependency on this component (§11). This mirrors the recorded principle that lifecycle operations and stored-content operations are distinct (ADR-CONTRACT-002 §8 states the same shape for Stored Objects; this contract defines its own semantics and does not inherit C2's).

### 8.2 Task removal

A Task removal (ADR-CONTRACT-001 `remove`) does **not** automatically delete its results. Result deletion, if ever needed, is a separate administrative operation outside this contract (§8.3).

### 8.3 Retention, archival, and deletion

The component performs **no automatic deletion, archival, or retention**. These are administrative operations over stored data — the Level 3 §6.3 "persistence beyond the repository" roadmap category — distinct from Task lifecycle transitions, and outside this contract's operation set. Any future administrative surface, if introduced, must honor the invariants of §4.3 and requires a separate design decision; it is not specified here.

## 9. Explicitly out of scope

This contract does not define:

- result approval, acceptance, correctness, or completion decisions (§6.3);
- provenance, derivation, aggregation, or supersession relationships between results — future relationships between results remain a future design task (ARCH-PROPOSAL-008 §5.2); no result-dependency graph or provenance system is introduced;
- speculative APIs, schemas, metadata models, or algorithms for future extensions;
- Task lifecycle or state-transition responsibilities (§2.3);
- content interpretation of stored results;
- deletion, archival, or retention policies (§8.3);
- Stored Object semantics — ADR-CONTRACT-002 remains Draft/gated; result records are not Stored Objects, and C2's versioning semantics are not implied (ARCH-PROPOSAL-008 §5.2);
- asynchronous execution, streaming, or intermediate/partial results produced during long-running execution — the first slice persists one result per invocation. The current boundary does not limit a Task to a single result or to a single execution stage (multiple results per Task are already permitted, §3.1); future capabilities of this kind may require contract evolution and are not specified here (ARCH-PROPOSAL-008 §5.2, future extensibility — preserved as architectural freedom, not as a guarantee against change);
- the internal structure or storage mechanism of the Result Store (§11).

These subjects require separate design decisions where applicable.

## 10. Conformance and verification (ADR-STD-001 §5, Tier 2 proportionate)

The same contract-test suite should be executable against any implementation of this boundary. Contract tests must derive expected behavior from this contract, not from the implementation being tested, and must verify externally observable behavior (ADR-STD-001 §5). Applicable verification includes:

- **Persistence-and-restart test:** a stored result is retrieved by reference after an application restart (process boundary), with content and Task association intact (§6.2) — the slice's capability 6 (ARCH-PROPOSAL-008 §10).
- **Association tests:** multiple results per Task are stored and retrieved independently; `getByTaskId` returns exactly the associated records; an id with no results yields the empty set (normal outcome).
- **Retrieval-independence test:** no operation loads results as a side effect of Task access; a single result is retrievable by reference without loading the Task's other results (§3.3).
- **All-or-nothing test:** a failed store leaves no partial record reported as successful (§6.2).
- **Error-semantics tests:** the categories (§5) are distinguishable — invalid input is observable as `std::invalid_argument`; an unknown reference yields the normal `NotFound`, never an error; a storage failure is reported as `ResultStoreError` and never as a successful store.
- **No-status test:** no stored record or retrieval outcome implies approval, acceptance, correctness, or Task completion (§6.3); a failure record with absent response text carries no sent/processed claim (§3.2).
- **Immutability test:** no operation modifies or deletes a stored record (§4.3).

## 11. Architectural placement

The Result Store is a declared component boundary recorded in the component inventory (`docs/architecture/component-boundaries.md`, `adr_result_store`, 2026-12-13) under Owner authorisation, on the basis of ARCH-PROPOSAL-008 (D2 resolved: Outcome A confirmed — no Level 3 amendment necessary; Candidate C approved as a distinct boundary; proposal approved as a whole 2026-12-13). Level 3 grounding: §6.3 includes persistence of execution results — the outcome of execution work and its association with the originating Task — in the deferred "persistence beyond the repository" category, whose concrete decomposition is design work; §9.4 requires explicit ownership of persisted result state at the boundary — this contract and the recorded boundary provide it.

Permitted dependencies (recorded boundary): **PRIVATE** on the concrete storage mechanism only (e.g. SQLite — mechanism choice is a contract/Level 5 stage detail, ARCH-PROPOSAL-008 §13 Q5 open). No dependency on `adr_core`, `adr_repo_api`, either adapter, Task Management, or the Model Provider Adapter.

What is **deferred to Level 4 / implementation** is the internal structure of the Result Store — storage-mechanism integration, record encoding, and the exact C++ spelling of §3.3 within the semantics fixed here. This contract specifies the externally observable interface only.

### 11.1 Lifecycle precondition

The component boundary is **established and recorded** (2026-12-13); the precondition pattern of ADR-CONTRACT-003 §12.1 is therefore already satisfied for this contract. Lifecycle: advanced from `Draft` to `Review` by Project Owner decision (2026-12-13; administrative advancement), then **approved by the Project Owner on 2026-12-13** (ADR-STD-001 §6, §10.1). Under ADR-STD-001 §6 the `Approved` status authorises implementation against this contract; that authorisation is not self-executing — no implementation work has been authorised or begun by this decision, and any implementation requires a separate explicit Owner authorisation.

---

*Approved — Project Owner decision (2026-12-13; ADR-STD-001 §6, §10.1). Authored under the Owner authorisation of 2026-12-13 (D6, limited to contract drafting per ARCH-PROPOSAL-008); at the Review stage the Tier 2 classification was confirmed. The approval authorises implementation against the contract under ADR-STD-001 §6; no implementation has been authorised or begun by this decision. The author (an automated agent) did not and cannot self-approve this contract (ADR-STD-001 §10.1). Lifecycle: Draft → Review (2026-12-13, administrative advancement) → Approved (2026-12-13); contract and interface versions unchanged at 0.1.*