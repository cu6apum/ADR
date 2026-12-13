# ADR-CONTRACT-006 — Executor Interface Contract

**Document ID:** ADR-CONTRACT-006
**Document Version:** 0.1
**Interface Contract Version:** 0.1
**Interface:** `adr::executor` — the Executor interface of component `adr_executor_adapter` *(component identity recorded in the component inventory, 2026-12-13 — see §13; the primary C++ type spelling is deferred to Level 4 / implementation within the recorded boundary)*
**Status:** Draft
**Classification:** Tier 2 — Internal Component Interface *(per Owner authorisation of 2026-12-13; classification confirmation is Project Owner authority under ADR-STD-001 §10.1 — see §0)*
**Governing Standard:** ADR-STD-001 v1.0
**Scope:** The boundary through which ADR delegates engineering work to a replaceable execution environment: acceptance of an identified assignment, coordination of its execution, reporting of outcomes and evidence, and operation within authority constraints established by ADR.

> This contract specifies *what* the Executor boundary guarantees to its consumers. It does not change or extend ADR-CONTRACT-001 (Task Repository), ADR-CONTRACT-002 (Stored Object), ADR-CONTRACT-003 (Task Management), ADR-CONTRACT-004 (Model Provider Adapter), or ADR-CONTRACT-005 (Result Store); it does not fix the internal design of the Executor or of its concrete integration; and it does not expose any execution-environment HTTP API as an ADR contract. It was drafted under the Owner authorisation of 2026-12-13 (recording of the agreed `adr_executor_adapter` boundary; drafting of this contract); it is **not approved** and authorises no implementation (ADR-STD-001 §6).

---

## 0. Classification rationale (Tier 2 — per Owner authorisation; confirmation is Owner authority)

Per ADR-STD-001 §9, a **Tier 3** interface is one exposed *beyond its owning component* for use by authorized external components or integrations; a **Tier 2** interface is an internal component interface between a producer and its consumers *within* the architecture.

This interface is consumed within the ADR architecture by the composition context (`adr_task_execution` uses the Executor through its interface — Owner decision, 2026-12-13) and by no external integrator at this stage. The Owner authorisation of 2026-12-13 directs this contract as **Tier 2**; formal classification confirmation is Project Owner authority under ADR-STD-001 §10.1 and is recorded when the lifecycle advances (§13.1). If the interface is ever exposed beyond the ADR process, it is reclassified to Tier 3 at that point. The specification depth below is proportionate to the criticalness, complexity, and blast radius of a delegated-execution boundary: a multi-state execution lifecycle with evidence availability, authority-enforcement claims, and an external execution environment — broader than a single-operation transport boundary (ADR-CONTRACT-004), narrower than a full Execution Management architecture (deferred, Level 3 §6.3) (ADR-STD-001 §9).

## 1. Purpose and terminology

### 1.1 Purpose

This contract defines the ADR-facing boundary of a **replaceable execution capability** through which ADR delegates engineering work to an execution environment. The Executor accepts delegated work, coordinates its execution in an execution environment — which may include its own model loop, tools, workspace, sessions, and other runtime facilities — reports execution outcomes, and makes relevant evidence available to ADR. The initial concrete execution environment is OpenCode, accessed through its external API; that integration is **private to the concrete adapter implementation** (§2.2, §13). The boundary is deliberately not reduced to a prompt-to-text call: delegated engineering work has an execution lifecycle, evidence, authority constraints, and failure modes that a text-in/text-out interface cannot represent.

Level 3 grounding: §6.3 lists executors among the deferred execution-infrastructure resources — "resources to which execution work is allocated" (Level 2 §3.3) — whose concrete decomposition is design work. This contract and the recorded component boundary (`docs/architecture/component-boundaries.md`, `adr_executor_adapter`, 2026-12-13) are that work. The analytical capability matrix (`docs/adr-executor-capability-matrix-opencode.md`) informed the semantics; it is analysis material for the Owner, not an approved architectural decision, and no OpenCode-specific operation list is copied into this contract.

### 1.2 Terminology — five distinct concepts

These concepts are distinct and must not be collapsed, and no one-to-one identity relationship between them is implied:

- **ADR Task.** An ADR-owned unit of work whose lifecycle is governed by Task Management (ADR-CONTRACT-003) under the authority of the Orchestrator. A Task is **not** delegated to the Executor as an object, and the Executor never owns or mutates it (§9).
- **Execution Assignment.** The semantic unit of this contract: a particular piece of engineering work delegated to an Executor (§3.1). **Execution Assignment is a candidate concept**, not an approved ADR domain entity: its final domain status and detailed representation are not assumed approved by this contract or by any research material. The contract uses it as the semantic unit of delegation only.
- **Execution-environment session context.** A runtime execution context inside the concrete execution environment (in the current concrete integration, an OpenCode Session). It is **not** an ADR Task, never owns ADR Task lifecycle, and is **not disclosed as a mandatory entity of this general contract** — its identifiers and mechanics are adapter-private (§3.7). One assignment may involve several session contexts, and one session context may host work of several assignments; the contract defines no fixed mapping.
- **Executor.** The replaceable ADR-facing execution capability defined by this contract — the boundary itself.
- **Concrete adapter implementation.** The private integration translating this ADR-facing contract into the operations of one concrete execution environment (currently the OpenCode HTTP integration, PRIVATE per the recorded boundary). Its routes, identifiers, schemas, and runtime types never cross this boundary (§3.7, §13).

Additional terms:

- **Consumer.** Any authorized actor (initially the composition context `adr_task_execution`) that invokes the Executor through its declared boundary.
- **Outcome facts — admitted / started / completed / result-available / indeterminate.** Distinct facts that must not be conflated (§3.2): an assignment being *admitted* is not equivalent to its execution having *started*; a started execution reaching an idle state is not equivalent to the assignment being *completed*; a completed execution is not equivalent to its *result being available* to ADR; and where the facts are absent or contradictory, the outcome is *indeterminate* — never guessed (§3.2, §7).

## 2. Responsibility and boundary

### 2.1 Responsibility

The Executor is responsible for:

- accepting an identified Execution Assignment — delegated engineering work with caller-supplied materials and authority constraints (§3.1);
- coordinating the assignment's execution in the execution environment, including any model loop, tools, and session contexts the environment provides internally (§3.2);
- reporting the execution outcome, distinguishing admitted / started / completed / indeterminate, and never reporting an unestablished outcome as completed (§3.2);
- making execution results, reports, artifacts, and supporting evidence available to ADR (§3.3);
- making execution progress observable during execution (§3.4);
- accepting interruption requests and reporting their disposition, as an optional capability whose semantics are mandatory where supported (§3.5);
- operating within the authority constraints established by ADR for the assignment, and not claiming that restrictions were applied unless it can establish that they are enforced (§6);
- declaring which optional capabilities the concrete implementation supports, so the consumer knows what it may rely on (§3.8).

### 2.2 Boundary by ownership

- the **Executor** (this contract) owns acceptance of delegated work, coordination of its execution, outcome reporting, and evidence availability;
- **Task lifecycle** is owned by ADR and governed through Task Management (ADR-CONTRACT-003) and the Domain (`adr::core`) — untouched by this contract (§9);
- **durable persistence of results on the ADR side** is owned by the Result Store (ADR-CONTRACT-005) — the Executor makes results and evidence *available*; it does not persist ADR result records, and availability here implies no durability guarantee of its own (§3.3);
- **direct model interaction for ADR intellectual work** is owned by the Model Provider Adapter boundary (ADR-CONTRACT-004) — an independent capability (§2.3);
- **result acceptance, quality control, and engineering decisions** belong to ADR / the Owner (Level 4 §3.8; Quality Control separation, Level 1 §6) — the Executor does not substitute for them (§2.3);
- **the execution environment's internal state** — session contexts, internal jobs, internal persistence of the environment, permission mechanics — is **private to the concrete adapter implementation** (§3.7).

### 2.3 Explicit exclusions (what the Executor does NOT do)

The Executor does **not**:

- own, read, write, or mutate any ADR Task state; it performs no Task lifecycle operation and infers no Task completion (§9);
- depend mandatorily on the ModelRunner (ADR-CONTRACT-004): the execution environment may run its own model loop, tools, and internal model selection; ADR retains the option of invoking ModelRunner directly for intellectual work that does not require delegation. No mandatory dependency between the two contracts exists, and this contract designs no direct ModelRunner path;
- perform independent quality control, accept or judge results, or confer approval/acceptance/correctness status on anything (§3.3);
- durably persist ADR result records — that is ADR-CONTRACT-005; the Executor's reporting ends at "result and evidence made available" (§3.3);
- introduce provenance, derivation, or relationship graphs between results or assignments;
- promise exactly-once execution, universal idempotency, automatic isolation, or guaranteed recovery (§8);
- constitute a broad asynchronous execution framework: the core semantics cover synchronous delegation with outcome reporting; observation, interruption, and recovery semantics are defined so that future background execution remains conceptually possible without being specified here (§3.4, §3.5, §8.4);
- know what an ADR Task is beyond an opaque correlation reference supplied by the caller (§3.1); it has no dependency on `adr_core`, the repository, Task Management, the Result Store, or the provider adapter (§13).

## 3. Operations and data

The operations below are specified at the semantic level. The exact C++ spelling of the operations and their types is provisional (deferred to Level 4 / implementation within the semantics fixed here); the observable semantics are binding (pattern: ADR-CONTRACT-003 §4.4; ADR-CONTRACT-004 §3.1).

### 3.1 Assignment acceptance: `submit(assignment) → Admission`

One operation accepts one Execution Assignment. Synchronous admission; the admission call returns when the assignment is admitted or rejected — it does not wait for execution to complete (§3.2).

**Assignment content.**
- *Work description* — required. The engineering work to be performed, as caller-supplied text. Must be non-empty and not solely whitespace — the established ADR textual-validity convention (ADR-CONTRACT-001 §3.4; ADR-CONTRACT-003 §5.1).
- *Materials and context* — optional. Caller-supplied materials the work is to be performed with (instructions, references, attachments as text or references thereto). ADR controls what is transferred; the Executor does not acquire ADR's internal context by itself.
- *Authority constraints* — optional but semantically significant: the restrictions within which the work is to be performed (§6). A constraint the concrete adapter cannot establish as enforced must not be silently dropped: the outcome reports it as not established (§6.3).
- *Task correlation reference* — optional. An opaque caller-supplied string correlating the assignment with its originating ADR Task. The Executor does not interpret it, does not validate it against any Task, and performs no Task access (§9). ADR-side association of results with Tasks remains the Result Store's concern (ADR-CONTRACT-005 §3.1).

**Admission.** On success, returns an **admission record**: an Executor-assigned **assignment reference** — a unique, opaque-to-caller correlation identity for the admitted assignment — and the admission state. Admission establishes that the assignment was **admitted** with that reference. Admission is **not** execution start and **not** completion (§1.2, §3.2).

**Rejection.** An assignment that cannot be admitted (invalid content, environment refusing admission) is reported as a rejection outcome with the reason category (§7.2); no assignment reference is created for a rejected assignment.

### 3.2 Execution status and outcome: `status(assignmentRef) → ExecutionState`

Returns the execution state of one admitted assignment. The observable states:

- `Accepted` — admitted; execution start not yet established;
- `Running` — execution started and not terminally concluded;
- `Completed` — terminally concluded **with the outcome substantiated by the correlation facts below**;
- `Failed` — terminally concluded negatively, with the failure evidence available (§3.3);
- `Unavailable` — the execution environment could not be reached or the query failed; carries fact limits (§7.2);
- `Indeterminate` — the facts required for a reliable outcome are absent or contradictory (§3.2 correlation rule).

An assignment reference that does not correspond to any admitted assignment yields the normal non-error outcome `UnknownAssignment` (pattern: ADR-CONTRACT-003 §4.2 `NotFound`) — it is not an error and not `Indeterminate`: the facts are not ambiguous, the reference was simply never admitted. The same reference semantics apply to `result`, `observe`, and `interrupt` (§3.3–§3.5).

**Correlation rule (binding).** `Completed` (and `Failed`) may be reported **only** when the outcome is substantiated by facts correlated to the specific assignment: (1) admission of that assignment reference; (2) execution start after that admission; (3) a terminal execution conclusion after that start. A prior successful outcome of an earlier assignment or session context says nothing about this assignment; an idle state is not a completion; one concluded model turn is not the conclusion of all delegated or descendant work (§3.8). Where these facts are absent or contradict each other, the state **must** be `Indeterminate` — the outcome remains indeterminate rather than being guessed (evidence basis: the false-positive completion scenario identified in the OpenCode research — an old successful outcome coexisting with an idle state while a newly admitted message had not yet been executed).

**Descendant work.** Completion of one model turn, or of a parent session context, is not completion of all delegated or descendant work. Where the concrete environment supports internal delegation (§3.8), the reported outcome must account for descendant work; where it cannot establish that accounting, the state is `Indeterminate`.

### 3.3 Results and evidence: `result(assignmentRef) → ResultReport`

Returns the result report of one assignment. The contract keeps the following items **separate**; a consumer must not infer one from another:

- the **execution outcome** — the substantiated state of §3.2;
- the **explanatory report or summary** — the environment's own account of what was done; it is material for ADR evaluation, not a conclusion about correctness;
- **generated or modified artifacts** — the work products, as available materials (for example diffs and file changes);
- **supporting evidence** — execution materials substantiating the outcome (for example tool results and execution transcripts), as available;
- the **fact of persistence** — whether these materials have been persisted, and where. The Executor's availability statement is not an ADR-side durability guarantee: durable persistence of results is ADR-CONTRACT-005 (§2.2).

**Availability semantics.** Evidence is reported **as available**: the execution environment may not retain all materials indefinitely (event-payload retention and transcript availability are environment facts, verified to be non-guaranteed in the current concrete integration). **Absence of evidence does not establish absence of work**, and presence of evidence does not establish correctness. A `Completed` state with unavailable evidence is reported as such — the outcome stands on the §3.2 correlation facts, and the evidence gap is reported explicitly (ADR-STD-001 §8: intentionally unspecified retention behaviour is documented here, not left to interpretation).

**No status conferred.** A result report establishes execution facts only. It confers no approval, acceptance, correctness, or Task completion (§2.3; Level 4 §3.8), and it is input to ADR decision-making — not an instruction to transition anything (§9).

### 3.4 Observation: `observe(assignmentRef) → progress` — core semantics

While an assignment is executing, the Executor makes its progress observable (state changes, notable execution events). The event vocabulary, transport, and mechanics are **adapter-private** (§3.7); the contract fixes only that observation reflects the assignment's actual execution and that reported states obey §3.2. **No guaranteed long-term replay of historical events is provided**: observation covers the execution as it is retained by the environment; a consumer must not infer from a gap in observed events that no work occurred (verified: historical event payloads were not recoverable in the tested configuration of the current concrete integration).

### 3.5 Interruption: `interrupt(assignmentRef) → InterruptionAck` — semantics mandatory where supported, capability optional

An interruption **request** is accepted and acknowledged. The acknowledgement establishes that the request was made and its disposition; it is **not** a confirmed completion: interrupted work may leave partial effects, and the assignment's state afterwards is subject to the §3.2 semantics (`Completed`/`Failed` only on substantiated terminal facts, otherwise `Indeterminate`). **Interruption is not equivalent to failure or cancellation**, and no operation of this contract cancels an ADR Task (§9). Where the concrete implementation does not support active interruption, it declares so (§3.8); a request to an implementation that cannot interrupt is reported as not supported — never silently absorbed.

### 3.6 Adapter-private surface (never part of this contract)

The following are private to the concrete adapter implementation and must not appear in the ADR-facing interface: execution-environment session/message/job identifiers, event names and stream mechanics, internal persistence schemas, permission-ruleset syntax, transport details (HTTP routes, authentication), and environment runtime types. The contract is sufficiently general to permit another Executor implementation **without requiring it to emulate the internals of any particular environment** — a different execution environment is a different adapter behind the same semantics (replaceability, §13).

### 3.7 Capability classification — core, optional, adapter-private

- **Core semantics (mandatory for every implementation):** assignment acceptance with correlation identity (§3.1); outcome reporting distinguishing admitted / started / completed / indeterminate (§3.2); results and evidence availability with the separations of §3.3; progress observation during execution (§3.4); error and fact-limit semantics (§7); the authority-establishment rule (§6.3); no-silent-discard reporting (§8.4).
- **Optional capabilities:** continuation and branching of execution contexts; internal delegation (child session contexts, subagent work); model and agent selection inside the environment; workspace and worktree operations beyond the assignment's workspace context (§5); background jobs and deferred delivery; active interruption (§3.5). The concrete implementation must **declare** which optional capabilities it supports, so the consumer knows what it may rely on (the declaration mechanism is adapter-internal; the obligation to declare is contractual). An optional capability that is not declared must not be assumed; a consumer must not infer support from silence.
- **Adapter-private:** everything of §3.6.

### 3.8 Data ownership and lifetime

- Inputs are taken by value; the component retains no caller-owned resource across a call.
- Returned reports, evidence materials, and admission records are owned copies; mutating a returned copy does not affect environment state.
- The assignment reference is opaque-to-caller; the Executor assigns and interprets it. No operation exposes or transfers ownership of internal storage or environment resources.

## 4. Preconditions, postconditions, and invariants

### 4.1 Preconditions

- `submit`: the work description is valid (§3.1: non-empty, not solely whitespace); supplied authority constraints are well formed; the component is constructed with a valid environment configuration (§13). An invalid assignment is rejected before any admission attempt (§7.1); no implementation may silently assume undocumented preconditions (ADR-STD-001 §3.3).
- `status`, `result`, `observe`, `interrupt`: the supplied assignment reference is either a reference of an admitted assignment or yields the normal `UnknownAssignment` outcome (§3.2) — an unknown reference is not a precondition violation.

### 4.2 Postconditions

- `submit` success: an admission record with a unique assignment reference is returned; exactly one admission attempt was performed; admission alone started no execution work beyond what the environment's admission entails (§3.1).
- `submit` rejection: no assignment reference was created; the reason category is reported (§7.2).
- `status`: no state is modified; the reported state obeys the §3.2 correlation rule.
- `result`: no state is modified; the report reflects the materials available at call time (§3.3).
- `observe`: no state is modified; reported progress reflects actual execution (§3.4).
- `interrupt`: the request's disposition is reported; it is not a confirmed completion (§3.5).

### 4.3 Invariants

1. **No Task lifecycle mutation.** No operation reads, writes, or infers ADR Task state (§9).
2. **Outcomes are never guessed.** Where the §3.2 correlation facts are absent or contradictory, the state is `Indeterminate` — never `Completed`, never `Failed`.
3. **Admission is not completion.** A successful admission is never reported as execution start or completion (§3.1, §3.2).
4. **Authority and isolation claims require establishment.** A restriction is reported as applied only if enforcement is established (§6.3); workspace isolation is claimed only if established (§5).
5. **No silent discard.** Pending work and incomplete evidence are reported with their disposition; they are never silently discarded (§8.4).
6. **No status conferred.** No outcome or report implies approval, acceptance, correctness, or Task completion (§3.3).
7. **No ADR-side persistence.** The component persists no ADR result records (§8.1).

## 5. Workspace context and isolation

- An assignment carries the **workspace context** it is to be performed in (for example a working directory or repository reference), as caller-supplied material.
- The Executor reports the workspace context actually used, as available evidence (§3.3).
- **A separate execution session context does not by itself imply an isolated workspace**: session contexts of the same environment may share a working directory (verified in the current concrete integration), and workspace separation is an explicit operation of the environment, not an automatic consequence of accepting an assignment.
- **No isolation is promised unless the adapter can establish it.** Where the concrete implementation cannot establish workspace isolation for an assignment, it must not claim that the assignment was executed in an isolated workspace (the §6.3 establishment rule applies to workspace claims as well).

## 6. Authority and permission constraints

### 6.1 ADR-established authority

The Executor operates within authority constraints established by ADR (§3.1). These constraints are part of the assignment, not a property the Executor may relax on its own initiative. How a concrete adapter realises them internally is adapter-private (§3.7); what is contractual is the reporting obligation below.

### 6.2 Native permission mechanisms are not ADR authority

A concrete execution environment's native permission mechanism (rulesets, approval prompts, allow/ask/deny policies) is an **implementation capability, not proof that ADR's authority model is enforced correctly**. Configured permissions, saved approvals, tool discoverability, and provider configuration **do not constitute authorization**. This contract makes no claim that any environment's native permission system is equivalent to ADR authority.

### 6.3 The enforcement-establishment rule (binding)

**If the concrete adapter cannot establish that the required restrictions are applied, it must not claim that the assignment was executed within those restrictions.** An outcome report states, per authority constraint, whether enforcement is established; a constraint whose enforcement is not established is reported as such — never silently dropped, never implied by the absence of a violation.

**Verified evidence motivating this rule (current concrete integration, preserved as a recorded security finding):** a restriction expressed using the tool name `bash` did not match the environment's actual tool name `shell`; execution proceeded **without** the expected permission request. Correcting the tool name caused the permission request to appear. A silent ruleset-matching failure of this kind means a configured restriction can be inoperative while everything appears normal. The finding is cited as evidence from the OpenCode research/PoC; the rule of §6.3 is general and applies to any concrete adapter.

### 6.4 No sandbox claim

This contract does **not** claim that any execution environment provides a complete hostile-code sandbox. No such guarantee is verified for the current concrete integration, and none may be inferred from this contract's silence.

## 7. Error semantics (ADR-STD-001 §3.4)

### 7.1 Category 1 — invalid input / violated preconditions

An invalid assignment (§4.1) is rejected **before any admission attempt**, reported as `std::invalid_argument` (the established pattern of ADR-CONTRACT-001 §5 and ADR-CONTRACT-003 §6.3; no new exception type is introduced). Invalid environment configuration is rejected at construction.

### 7.2 Categories 2/4 — infrastructure and operational failures

Operational failures are reported as **outcomes of the operations** (§3), never as successful completion and never silently converted between categories (ADR-STD-001 §3.4):

- `Unavailable` (status query, §3.2) — the execution environment could not be reached or the query failed. **Fact limits:** this outcome establishes that the query was attempted and no state was obtained. It does **not** establish whether the assignment is admitted, running, completed, or affected in any way; the assignment's true state may remain unknown.
- Admission rejection (§3.1) — the environment refused admission; carries the reason category as reported by the environment, normalised to the contract's categories. No assignment reference is created.
- Evidence unavailability (§3.3) — a normal reported condition of `result`, not an error: the outcome stands on §3.2 facts, and the evidence gap is stated explicitly.
- `UnknownAssignment` (§3.2) — a normal non-error outcome for a reference that was never admitted; not a failure category.

### 7.3 Category 3 — domain rule violations

Not applicable: the component enforces no ADR domain rules; it coordinates execution and reports (§2.3). Authority-constraint enforcement reporting follows §6.3 — a constraint reported as "enforcement not established" is a reported fact, not a domain-rule violation of this component.

### 7.4 Category 5 — unexpected programming errors

Internal defects; not normal outcomes; never masked as a failure outcome, an `Indeterminate` state, or successful completion. If continuing threatens the integrity of reported outcomes, fail-fast applies (ADR-STD-001 §3.4).

## 8. Side effects and guarantees (ADR-STD-001 §3.5)

### 8.1 Persistent state modifications

The Executor performs **no ADR-side persistent-state modification**: it persists no result records (§2.2; ADR-CONTRACT-005 owns that). The execution environment maintains its own internal state (session contexts, internal persistence); that state is private to the concrete adapter (§3.7) and its retention behaviour is an environment fact reported through §3.3 availability semantics — not a guarantee of this contract.

### 8.2 Atomicity and transaction boundaries

**No multi-operation transaction boundary is specified**: there is no transaction spanning multiple assignments or operations (consistent with ADR-CONTRACT-001 §6.2, ADR-CONTRACT-003 §7.7, ADR-CONTRACT-004 §6.2, ADR-CONTRACT-005 §6.2). Admission is per-assignment; execution side effects in the environment are **not atomic in the rollback sense** — once work has started, its effects cannot be rolled back by this component, and no compensating action is specified.

### 8.3 Idempotency — not promised; operation-specific retry semantics

**No universal idempotency and no exactly-once execution is promised.** Retry semantics are **operation-specific** (verified in the current concrete integration: repeating some operations is safe with no state change and a different response shape; repeating others yields "not found"; a repeated submission with the same caller-supplied identity during execution did not spawn a second execution). This contract therefore specifies **no safe-replay guarantee for any operation**: a repeated operation may have a safe effect without returning the same response, and a consumer must not treat repetition as a transactional replay.

### 8.4 Recovery and interruption limits

- **Recovery is at-least-once**: after a crash or restart of the execution environment, pending work may be resumed, and **external side effects may occur before a crash and may be repeated during recovery**. No exactly-once claim is made.
- **Interruption is not necessarily equivalent to failure or cancellation** (§3.5): an interrupted assignment may have partial effects, and its post-interruption state follows §3.2.
- **Pending work and incomplete evidence must not be silently discarded**: an implementation reports the disposition of pending or incomplete work (resumed, outstanding, lost-as-far-as-known) through the §3.2/§3.3 outcomes; silent discard is prohibited (invariant 5, §4.3).
- **No guaranteed recovery from any failure is promised**: where facts are ambiguous after a failure, the outcome is `Indeterminate` (§3.2).

### 8.5 Ordering guarantees

None specified across separate assignments: the contract defines per-assignment semantics; no ordering guarantee between concurrent or successive assignments is made. Within one assignment, the §3.2 fact order (admission → start → terminal conclusion) is the correlation basis, not a scheduling guarantee.

### 8.6 Concurrency and thread-safety

No thread-safety guarantee is made; concurrent invocation support is not part of the core contract. Concurrent execution of multiple assignments is an optional capability (§3.7); where supported, per-assignment correlation (§3.2) remains independent per assignment reference, and no workspace-isolation claim follows from concurrency alone (§5). If concurrency is ever made core, this section and the verification strategy (§11) must change (ADR-STD-001 §3.5).

### 8.7 Determinism and nondeterministic inputs

Execution outcomes are **nondeterministic inputs**; this contract explicitly defines that dependency (ADR-STD-001 §3.5). The component guarantees only: outcomes follow the §3.2 correlation rule; indeterminate is reported as indeterminate; failures are reported as failures; no silent discard (§8.4). It guarantees **nothing** about work quality, correctness, or acceptance (§3.3). Contract tests exercise this interface against a **controlled/fake execution environment** with defined behaviour, so observable behaviour at the boundary is deterministic and reproducible under controlled inputs (pattern: ADR-CONTRACT-004 §6.9; ADR-STD-001 §3.5, §5).

### 8.8 Exception safety and copy-cost model (ADR-STD-001 §3.2)

**Exception safety, per operation.** Category-1 errors (`std::invalid_argument`) are thrown before any admission attempt (§7.1); operational failures are result outcomes, not exceptions (§7.2). Exceptions outside the contract's error taxonomy — for example `std::bad_alloc` while constructing a returned report copy, a failure mode recognised in ADR-CONTRACT-001 §6.3 — are not covered by any guarantee; behaviour beyond the exception escaping is unspecified (explicitly documented per ADR-STD-001 §8). This contract does not claim a stronger guarantee than it provides.

**Copy-cost model.** Copying is part of the interface behaviour: reports, evidence materials, and admission records are returned as independent owned copies (§3.8). Their size is bounded by the environment's materials; this contract fixes no byte limits, so evidence material can dominate the size of a returned copy. No performance, allocation-count, or move-semantics guarantee is made (pattern: ADR-CONTRACT-003 §13; ADR-CONTRACT-004 §6.10).

## 9. Task lifecycle ownership (binding separation)

The Executor **must not own or mutate ADR Task lifecycle**. Task state changes remain governed by the existing Task Management contract (ADR-CONTRACT-003) and the authority of the Orchestrator. An Executor report — any outcome, state, or evidence — is **input to ADR decision-making, not an instruction to transition the Task automatically** (Level 4 §3.8: completion of an execution activity does not, by itself, imply completion of the corresponding Task; a mechanical status transition triggered solely by an executor completion signal is insufficient). No operation of this contract reads, writes, or infers Task state; the Task correlation reference (§3.1) is opaque and uninterpreted. Independent QC and result acceptance remain with ADR / the Owner (§2.3).

## 10. Compatibility and versioning (ADR-STD-001 §3.6)

- The observable interface is stable. A change to observable behavior — what an operation returns, when each state occurs, what it throws, the operation set, or the optional-capability declaration obligation — is a **contract change** even if signatures are unchanged.
- This contract makes no promise about any execution environment's wire protocols, API operation lists, session mechanics, or on-disk formats; such concerns are private implementation details of the concrete adapter (§3.7) and out of scope.
- Breaking changes require the change process in ADR-STD-001 §7 and Project Owner approval (§10.1). No component may independently redefine the semantics of this shared interface (ADR-STD-001 §7).

## 11. Conformance and verification (ADR-STD-001 §5, Tier 2 proportionate)

The same contract-test suite should be executable against any implementation of this boundary, driven by a controlled/fake execution environment with defined behaviour (§8.7). Contract tests must derive expected behavior from this contract, not from the implementation being tested, and must verify externally observable behavior (ADR-STD-001 §5). Applicable verification includes:

- **Admission-vs-completion test:** a successful admission is never observed as execution start or completion; `Completed` appears only after the §3.2 correlation facts hold.
- **Indeterminate-outcome tests:** with admission facts present but start/terminal evidence absent or contradictory, the state is `Indeterminate` — never `Completed`, never `Failed`; a prior successful outcome of an earlier assignment does not influence the reported state.
- **Idle-is-not-complete test:** an environment idle state without substantiated terminal facts yields a non-terminal or `Indeterminate` state (§3.2).
- **Unknown-reference test:** a reference that was never admitted yields the normal `UnknownAssignment` outcome — not an error, not `Indeterminate` (§3.2).
- **Evidence-availability tests:** a `Completed` outcome with unavailable evidence reports the gap explicitly; absence of evidence is never reported as absence of work (§3.3).
- **Authority-establishment test:** where the fake environment cannot establish enforcement of a supplied constraint, the outcome reports the constraint as not established (§6.3) — including the silent-mismatch scenario shape (a restriction keyed to a name the environment does not use must not be reported as enforced).
- **No-sandbox / no-isolation-claim test:** no outcome claims workspace isolation or sandbox protection unless established (§5, §6.4).
- **No-silent-discard test:** pending or incomplete work after interruption or failure is reported with its disposition (§8.4).
- **Interruption-disposition test:** an interruption acknowledgement is never observed as confirmed completion; post-interruption state follows §3.2 (§3.5).
- **Task-independence test:** no operation reads, writes, or infers Task state; the Task correlation reference is returned uninterpreted (§9).
- **Optional-capability declaration test:** an implementation that does not support an optional capability declares so; a request to it is reported as not supported, never silently absorbed (§3.5, §3.7).
- **No-ADR-persistence test:** the component performs no ADR-side persistent-state modification (§8.1).

## 12. Explicitly out of scope

This contract does not define:

- Task lifecycle, completion inference, or acceptance decisions (§9);
- independent quality control or result evaluation (§2.3);
- durable ADR-side result persistence — ADR-CONTRACT-005 owns it (§2.2, §8.1);
- provenance, derivation, or relationship graphs between results or assignments (§2.3);
- a direct ModelRunner path or any mandatory ModelRunner dependency (§2.3; ADR-CONTRACT-004 unchanged);
- exactly-once execution, universal idempotency, automatic isolation, or guaranteed recovery (§8.3, §8.4, §5);
- a broad asynchronous execution framework, background-job semantics, or streaming delivery — optional capabilities only (§3.7); future background execution, interruption, and recovery remain conceptually possible under §3.4/§3.5/§8.4 without being specified here;
- multiple Executors, routing, registries, or generic executor frameworks: replaceability is structural — a different execution environment is a different adapter behind the same semantics (§3.6, §13);
- any execution-environment HTTP route, identifier, schema, or runtime type (§3.6);
- the internal structure of the Executor or of its concrete integration (§13).

These subjects require separate design decisions where applicable.

## 13. Architectural placement

The Executor is a declared component boundary recorded in the component inventory (`docs/architecture/component-boundaries.md`, `adr_executor_adapter`, 2026-12-13) under explicit Project Owner decision recording an already agreed boundary. Level 3 grounding: §6.3 lists executors among the deferred execution-infrastructure resources whose concrete decomposition is design work — this contract and the recorded boundary are that work; Level 4 §4.4 scopes execution-infrastructure integration to the particular resource being integrated, which this contract does (the ADR-facing semantics are general; the OpenCode integration is the current concrete resource).

Permitted dependencies (recorded boundary): **PRIVATE** on the concrete OpenCode HTTP client/integration only. **No dependency on `adr_task_management`, `adr_result_store`, or `adr_provider_adapter`** (Owner decision, 2026-12-13). The component does not know what an ADR Task is (§2.3, §9). `adr_task_execution` — the initial Composition Root — uses the Executor through this interface (Owner decision, 2026-12-13; additive to the ARCH-PROPOSAL-008 slice, whose scope and decisions are unchanged).

What is **deferred to Level 4 / implementation** is the internal structure of the Executor and its concrete integration — session-context mapping, evidence collection mechanics, authority-enforcement realisation, the primary C++ type spelling, and the exact operation spellings of §3 within the semantics fixed here. This contract specifies the externally observable interface only.

### 13.1 Lifecycle precondition

The component boundary is **established and recorded** (2026-12-13); the precondition pattern of ADR-CONTRACT-003 §12.1 is therefore already satisfied for this contract. The contract carries status **Draft**. Advancement to `Review` and then `Approved`, the Tier 2 classification confirmation, and any implementation require explicit Project Owner decisions under ADR-STD-001 §6 and §10.1. Implementation MUST NOT begin against this unapproved contract (ADR-STD-001 §6).

---

*Draft — authored under the Owner authorisation of 2026-12-13 (recording of the agreed `adr_executor_adapter` component boundary in the protected component inventory; drafting of this contract). Informed by the capability matrix prepared for Owner analysis (`docs/adr-executor-capability-matrix-opencode.md` — analysis material, not an approved decision) and the OpenCode research/PoC evidence of 2026-12-07/08. The contract is **not approved**; it authorises no implementation (ADR-STD-001 §6), and the author (an automated agent) did not and cannot self-approve it or confirm its classification (ADR-STD-001 §10.1). Lifecycle: Draft (2026-12-13); document and interface contract versions 0.1.*
