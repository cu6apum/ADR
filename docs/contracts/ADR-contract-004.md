# ADR-CONTRACT-004 — Model Provider Adapter Interface Contract

**Document ID:** ADR-CONTRACT-004
**Document Version:** 0.1
**Interface Contract Version:** 0.1
**Interface:** `adr::provider::ModelProviderAdapter` *(component identity recorded in the component inventory, 2026-12-13 — see §10)*
**Status:** Approved
**Classification:** Tier 2 — Internal Component Interface *(confirmed by Project Owner decision, 2026-12-13 — see §0)*
**Governing Standard:** ADR-STD-001 v1.0
**Scope:** The boundary through which an authorized consumer performs one synchronous submission to one configured external model provider and receives the provider's response as an opaque-to-ADR text result.

> This contract specifies *what* the Model Provider Adapter boundary guarantees to its consumers. It does not select a provider, does not change or extend ADR-CONTRACT-001 (Task Repository), ADR-CONTRACT-002 (Stored Object), or ADR-CONTRACT-003 (Task Management), does not define the Result Store boundary (ADR-CONTRACT-005), and does not fix the internal design of the adapter. It was drafted under the Owner authorisation of 2026-12-13 (D6, limited to drafting) and **approved by the Project Owner on 2026-12-13** (ADR-STD-001 §6, §10.1); the approval authorises implementation against this contract under ADR-STD-001 §6, and no implementation has been authorised or begun by it.

---

## 0. Classification rationale (Tier 2 — confirmed by Project Owner, 2026-12-13)

Per ADR-STD-001 §9, a **Tier 3** interface is one exposed *beyond its owning component* for use by authorized external components or integrations; a **Tier 2** interface is an internal component interface between a producer and its consumers *within* the architecture.

This interface is consumed within the ADR architecture by the composition context (`adr_task_execution`, ARCH-PROPOSAL-008 D3) and by no external integrator at this stage; ARCH-PROPOSAL-008 §6.1 records "Tier 2 expected". The classification is **Tier 2**, confirmed by Project Owner decision (2026-12-13; ADR-STD-001 §10.1). If the interface is ever exposed beyond the ADR process, it is reclassified to Tier 3 at that point. The specification depth below is proportionate to the criticalness, complexity, and blast radius of a single-operation external-transport boundary (ADR-STD-001 §9).

## 1. Purpose and terminology

### 1.1 Purpose

This contract defines the boundary through which one existing model provider is invoked: one synchronous submission of a work statement, and capture of the provider's response as an opaque-to-ADR text result. The component owns request assembly, transport to the configured provider, and response capture. It is the ADR-side boundary of an external dependency (ADR-STD-001 §2: external provider adapters are within the standard's scope).

### 1.2 Terminology

- **Consumer.** Any authorized actor (in the first slice, the composition context `adr_task_execution`) that invokes the adapter through its declared boundary.
- **Work statement.** The text submitted for execution: the Task's description plus any caller-supplied context. The adapter does not know what a Task is; it receives and returns text (§2.3).
- **Provider response.** The text returned by the configured external provider, captured as received. "Opaque-to-ADR": ADR attaches no semantic interpretation to it.
- **Invocation facts — instructed / sent / processed.** Three distinct facts that must not be conflated (ARCH-PROPOSAL-008 §5.2): the adapter being *instructed* to perform an invocation is not equivalent to the request being *sent* to the provider, nor to the provider having *processed* it. A failure outcome of this contract establishes neither that the request was sent nor that it was processed (§5.2).

## 2. Responsibility and boundary

### 2.1 Responsibility

The Model Provider Adapter is responsible for:

- assembling the request from the caller-supplied work statement and optional context;
- transporting the request to the one configured external model provider;
- capturing the provider's response as received, without semantic transformation;
- reporting failure outcomes as failure outcomes — never as successful completion.

### 2.2 Boundary by ownership

- the **provider adapter** (this contract) owns request assembly, transport, and response capture;
- **Task lifecycle** is owned by Task Management (ADR-CONTRACT-003) and the Domain (`adr::core`) — untouched by this contract;
- **result persistence** is owned by the Result Store (ADR-CONTRACT-005) — the adapter persists nothing (§6.1);
- the **Domain model** (`adr::core`) is not depended on by this component (§10).

### 2.3 Explicit exclusions (what the adapter does NOT do)

The adapter does **not**:

- know what a Task is — it receives and returns text; it has no dependency on `adr_core`, the repository, or Task Management;
- persist anything — response capture ends at "response received"; persistence is ADR-CONTRACT-005;
- perform retries — no implicit retry exists (§6.4);
- provide cancellation, interruption, or timeout — explicitly not provided (§6.7);
- provide streaming or asynchronous execution — the single operation is synchronous and single-shot;
- select among multiple providers, route requests, or maintain registries — provider selection is a composition-level choice (§3.2); no generic provider framework is part of this boundary (ARCH-PROPOSAL-008 §4.2);
- assess, accept, or judge response quality, correctness, or fitness — those lie outside the component (Level 4 §3.8; Quality Control separation, Level 1 §6).

## 3. Operations and data

### 3.1 The operation: `submit`

One operation — `submit(request) → response`. Synchronous, single-shot. The exact C++ spelling of the operation and its types is provisional (deferred to Level 4 / implementation within the semantics fixed here); the observable semantics below are binding (pattern: ADR-CONTRACT-003 §4.4).

**Request.**
- *Work statement text* — required. The text submitted for execution.
- *Caller context text* — optional. Additional caller-supplied context.

**Response on success.** The response text plus the identity of the configured provider. The adapter is configured for exactly one concrete provider (§3.2); for every outcome in which the provider responded (`Succeeded`, `ProviderError`), that configured identity is known and is recorded from the configuration — it is not obtained from provider-supplied response metadata. The response text is the provider's response **as received** — no semantic transformation, no trimming, no re-encoding beyond transport necessity.

**Failure outcomes.** Reported as failure outcomes (§5); response text — including provider-supplied error detail text — is present only when the provider returned one. The configured provider identity is recorded for `ProviderError` (the provider responded); for `ProviderUnavailable` no response was received, so provider identity need not be recorded in the outcome.

**Input validity.** The work statement text must be non-empty and not solely whitespace — the established ADR textual-validity convention (ADR-CONTRACT-001 §3.4; ADR-CONTRACT-003 §5.1). Caller context, when supplied, is not validity-checked: it is transported as given. This contract fixes **no byte limits of its own** on request or response text; provider-side limits are external facts, and a provider-side rejection is reported through the failure outcomes of §5.2, never as successful completion and never as silent truncation by the adapter.

**Result shape (observable semantics).** The operation's observable outcome is one of:
- `Succeeded` — the provider returned a response; carries the response text (as received) and the configured provider identity;
- `ProviderError` — the provider returned a refusal or error response; carries provider-supplied error detail text when the provider returned one, and the configured provider identity (the provider responded, so its identity is known);
- `ProviderUnavailable` — the provider could not be reached or the transport failed; carries no response text, and provider identity need not be recorded in the outcome (no response was received).

`Succeeded` is the only outcome that constitutes successful completion. A failure outcome is never reported as `Succeeded`, and no failure category is silently converted into another (ADR-STD-001 §3.4).

### 3.2 Configuration and provider selection boundary

The component is configured with **one existing model provider** — endpoint and credential configuration supplied at construction by the authorized consumer. Invalid configuration is rejected at construction (error category 1, §5.1); a constructed component holds a usable configuration.

Provider selection is **not** this component's responsibility: the composition context selects the concrete adapter configuration (Level 3 §10, "Replaceable model providers"). Which existing provider the first slice integrates is an Owner decision (ARCH-PROPOSAL-008 §13 Q1, open) and is deliberately **not** decided by this contract: the boundary is provider-agnostic, and no provider name, vendor, or model appears in the contract's observable semantics. Replaceability is preserved structurally: a different provider is a different configuration of the same boundary, or a different adapter behind the same semantics.

### 3.3 Data ownership and lifetime

- Inputs are taken by value; the component retains no caller-owned resource across a call.
- The response text of a `Succeeded` outcome is an owned copy returned to the caller; mutating it does not affect any stored state (the component stores none, §6.1).
- No operation exposes or transfers ownership of internal storage.

## 4. Preconditions, postconditions, and invariants

### 4.1 Preconditions

- A valid work statement (§3.1): non-empty, not solely whitespace. An invalid request is rejected before any transport attempt (§5.1).
- The component is constructed with a valid provider configuration (§3.2).

No implementation may silently assume undocumented preconditions (ADR-STD-001 §3.3).

### 4.2 Postconditions

- `Succeeded`: the returned text is the provider's response as received; the call performed exactly one invocation attempt (§6.4).
- `ProviderError`: the provider returned a refusal or error response; the call performed exactly one invocation attempt.
- `ProviderUnavailable`: no response was received; whether the request was sent or processed is **unknown** (§1.2, §5.2).

### 4.3 Invariants

1. **No semantic transformation.** The returned text of a `Succeeded` outcome equals the provider's response as received.
2. **Failures are failures.** A failure is never reported as successful completion (§3.1, §5).
3. **One attempt per call.** Each `submit` call performs at most one invocation attempt; no implicit retry exists (§6.4).
4. **No persistence.** The component modifies no persistent state (§6.1).
5. **No Task awareness.** No operation accepts, returns, or interprets Task state (§2.3).

## 5. Error semantics (ADR-STD-001 §3.4)

This contract distinguishes the five categories as follows.

### 5.1 Category 1 — invalid input / violated preconditions

An invalid work statement (§4.1) is rejected **before any transport attempt**, reported as `std::invalid_argument` (Project Owner decision pattern established for ADR-CONTRACT-001 §5 and ADR-CONTRACT-003 §6.3; no new exception type is introduced). Invalid provider configuration is rejected at construction (§3.2).

### 5.2 Categories 2/4 — infrastructure and operational failures

Provider-side failures are reported as **failure outcomes of the operation** (§3.1), not as exceptions and never as successful completion:

- `ProviderUnavailable` — the provider could not be reached or the transport failed. **Fact limits (ARCH-PROPOSAL-008 §5.2, BF-2):** this outcome establishes that the adapter was instructed to perform an invocation and that no response was received. It does **not** establish that the request was sent, nor that the provider processed it; after a transport failure (for example during local preparation or connection establishment) those facts may remain unknown. The absence of response text likewise does not establish that no invocation was attempted.
- `ProviderError` — the provider returned a refusal or error response. This outcome establishes that the provider responded (the request reached the provider); it carries no judgment about the work statement's content beyond what the provider's response states.

No silent conversion between categories occurs (ADR-STD-001 §3.4): a transport failure is never reported as `ProviderError`, and a provider error response is never reported as `ProviderUnavailable`.

### 5.3 Category 3 — domain rule violations

Not applicable: the component enforces no domain rules; it transports text (§2.3).

### 5.4 Category 5 — unexpected programming errors

Internal defects; not normal outcomes; never masked as a failure outcome or as successful completion. If continuing threatens integrity, fail-fast applies (ADR-STD-001 §3.4).

## 6. Side effects and guarantees (ADR-STD-001 §3.5)

### 6.1 Persistent state modifications

**None.** The component persists nothing; its boundary ends at "response received". Persisting the response is a separate concern with separate durability semantics (ADR-CONTRACT-005); merging them would couple transport failure to storage failure (ARCH-PROPOSAL-008 §5.1).

### 6.2 Atomicity and transaction boundaries

What this contract guarantees is exactly the following: each `submit` call performs **at most one invocation attempt** (§4.3), and the component performs no retry and no compensating action. An external provider call is **not atomic in the rollback sense**: once a request has been sent, its side effects at the provider cannot be rolled back by this component, and no transactionality or rollback guarantee exists on the provider side — a failure outcome (§5.2) records what happened; it undoes nothing. **No multi-operation transaction boundary is specified**: there is no transaction spanning multiple submissions (consistent with ADR-CONTRACT-001 §6.2 and ADR-CONTRACT-003 §7.7, which likewise specify no multi-operation boundary).

### 6.3 Idempotency

`submit` is **not idempotent**: each call is a new invocation attempt, and the provider may return a different response for repeated submissions (§6.6). No exactly-once claim is made (ARCH-PROPOSAL-008 §5.2).

### 6.4 Retry safety

**No implicit retry exists.** A retry is a fresh `submit` call with its own outcome. Retry safety beyond that statement is **not guaranteed**: after a `ProviderUnavailable` outcome, the provider may have processed the request even though no reliable response was received (§5.2); a repeated submission is therefore a new invocation, not a safe replay. This contract specifies no retry limit, back-off, or transactional grouping for retries (consistent with ADR-CONTRACT-001 §6.4).

### 6.5 Ordering guarantees

None specified across calls: the contract defines a single synchronous operation; no ordering guarantee between separate submissions is made or needed by the first slice.

### 6.6 Resource ownership, limits, and consumption

Inputs and outputs are owned copies (§3.3). No contract-level byte limits, quotas, or consumption guarantees are fixed; provider-side limits are external facts (§3.1). Externally observable resource consumption beyond one transport attempt per call is unspecified; no other limit or quota is specified by this contract.

### 6.7 Timeout and cancellation

Timeout and cancellation behaviour is **not provided** by this interface and is **unspecified** (explicitly documented per ADR-STD-001 §3.5 and §8, following the recorded precedent of ADR-CONTRACT-003 §7.8). No timeout parameter, cancellation token, or interruption mechanism is part of this contract; the single operation is synchronous and single-shot. A caller that requires timeout behaviour must not infer it from this contract's silence.

### 6.8 Concurrency and thread-safety

No thread-safety guarantee is made; concurrent invocation support is not part of this contract. The first slice performs one synchronous invocation at a time (ARCH-PROPOSAL-008 §5.1). If concurrency is ever supported, this section and the verification strategy (§8) must change (ADR-STD-001 §3.5).

### 6.9 Determinism and nondeterministic inputs

A model response is a **nondeterministic input**; this contract explicitly defines that dependency (ADR-STD-001 §3.5). The component guarantees only:

- the returned text of a `Succeeded` outcome is the provider's response as received (§4.3);
- failures are reported as failure outcomes, never as successful completion (§5);
- no retry is performed implicitly (§6.4).

It guarantees **nothing** about response quality, correctness, or acceptance — those lie outside the component (Level 4 §3.8; Quality Control separation, Level 1 §6). The use of an external provider does not exempt the boundary from deterministic and reproducible testing: contract tests exercise this interface against a **controlled/fake provider** with defined responses, so observable behaviour at the boundary is deterministic and reproducible under controlled inputs (ADR-STD-001 §3.5, §5; ARCH-PROPOSAL-008 §5.1).

### 6.10 Exception safety and copy-cost model (ADR-STD-001 §3.2)

**Exception safety, per operation.** `submit` is the only operation and holds no persistent state to preserve (§6.1). Category-1 errors (`std::invalid_argument`) are thrown before any transport attempt (§5.1); operational failures are result outcomes, not exceptions (§5.2). Exceptions outside the contract's error taxonomy — for example `std::bad_alloc` while constructing the returned text copy, a failure mode recognised in ADR-CONTRACT-001 §6.3 — are not covered by any guarantee; because no persistent state exists, no partial state remains to preserve, and behaviour beyond the exception escaping is unspecified. This contract does not claim a stronger guarantee than it provides (ADR-STD-001 §3.2).

**Copy-cost model.** Copying is part of the interface behaviour: the response text of a `Succeeded` outcome — and the provider-supplied error detail text of a `ProviderError` outcome, when present — are returned to the caller as independent owned copies (§3.3). The size of these copies is bounded by the provider response size; this contract fixes no byte limits (§3.1, §6.6), so the response text can dominate the size of a returned copy. No performance, allocation-count, or move-semantics guarantee is made; those are implementation concerns outside this contract (pattern: ADR-CONTRACT-003 §13).

## 7. Compatibility and versioning (ADR-STD-001 §3.6)

- The observable interface is stable. A change to observable behavior — what `submit` returns, when each outcome occurs, what it throws, or the operation set — is a **contract change** even if signatures are unchanged.
- This contract makes no promise about provider wire protocols, request/response encodings, or on-disk formats; such concerns are private implementation details of the concrete provider client (Level 5) and are out of scope.
- Breaking changes require the change process in ADR-STD-001 §7 and Project Owner approval (§10.1). No component may independently redefine the semantics of this shared interface (ADR-STD-001 §7).

## 8. Conformance and verification (ADR-STD-001 §5, Tier 2 proportionate)

The same contract-test suite should be executable against any implementation of this boundary, driven by a controlled/fake provider with defined responses (§6.9). Contract tests must derive expected behavior from this contract, not from the implementation being tested, and must verify externally observable behavior (ADR-STD-001 §5). Applicable verification includes:

- **Outcome tests:** a defined provider response yields `Succeeded` with the text as received; a provider refusal/error response yields `ProviderError`; an unreachable provider or transport failure yields `ProviderUnavailable`. The three outcomes are distinguishable; a failure is never observed as `Succeeded`.
- **Invalid-input tests:** an empty or whitespace-only work statement is rejected with `std::invalid_argument` before any transport attempt (observable as zero external requests under the controlled provider).
- **No-retry test:** one `submit` call produces exactly one invocation attempt at the controlled provider boundary, including after a failure outcome.
- **No-transformation test:** the returned text equals the controlled provider's response byte-for-byte.
- **Fact-limits test:** a `ProviderUnavailable` outcome carries no claim of sent/processed status (§5.2) — verified as absence of response text and absence of any success indication.
- **Persistence-isolation test:** the component performs no persistent-state modification (§6.1).

## 9. Explicitly out of scope

This contract does not define:

- streaming, retries, cancellation, asynchronous execution (§2.3, §6.4, §6.7);
- multiple providers, routing, registries, generic provider frameworks (§2.3);
- Task awareness, result persistence, result acceptance, or quality assessment (§2.3);
- timeout behaviour (§6.7 — explicitly not provided);
- the internal structure, transport mechanics, or provider-client design of the adapter (Level 4 / Level 5 detail);
- which existing provider is integrated (ARCH-PROPOSAL-008 §13 Q1 — Owner decision, open).

These subjects require separate design decisions where applicable.

## 10. Architectural placement

The Model Provider Adapter is a declared component boundary recorded in the component inventory (`docs/architecture/component-boundaries.md`, `adr_provider_adapter`, 2026-12-13) under Owner authorisation, on the basis of ARCH-PROPOSAL-008 (D1 accepted; proposal approved as a whole 2026-12-13). Level 3 grounding: §6.3 lists model providers among deferred execution-infrastructure elements whose concrete decomposition is design work — this contract and the recorded boundary are that work; §10 preserves "Replaceable model providers" as an extension point, which §3.2 keeps structurally open.

Permitted dependencies (recorded boundary): **PRIVATE** on the concrete provider SDK/HTTP client of the one configured provider only. No dependency on `adr_core`, `adr_repo_api`, either adapter, Task Management, or the Result Store. The component does not know what a Task is (§2.3).

What is **deferred to Level 4 / implementation** is the internal structure of the adapter — provider-client configuration mechanics, transport implementation, and the exact C++ spelling of §3.1 within the semantics fixed here. This contract specifies the externally observable interface only.

### 10.1 Lifecycle precondition

The component boundary is **established and recorded** (2026-12-13); the precondition pattern of ADR-CONTRACT-003 §12.1 is therefore already satisfied for this contract. Lifecycle: advanced from `Draft` to `Review` by Project Owner decision (2026-12-13; administrative advancement), then **approved by the Project Owner on 2026-12-13** (ADR-STD-001 §6, §10.1). Under ADR-STD-001 §6 the `Approved` status authorises implementation against this contract; that authorisation is not self-executing — no implementation work has been authorised or begun by this decision, and any implementation requires a separate explicit Owner authorisation.

---

*Approved — Project Owner decision (2026-12-13; ADR-STD-001 §6, §10.1). Authored under the Owner authorisation of 2026-12-13 (D6, limited to contract drafting per ARCH-PROPOSAL-008); at the Review stage the Tier 2 classification was confirmed and STRATA finding F-1 (provider-identity wording, §3.1) resolved. The approval authorises implementation against the contract under ADR-STD-001 §6; no implementation has been authorised or begun by this decision. The author (an automated agent) did not and cannot self-approve this contract (ADR-STD-001 §10.1). Lifecycle: Draft → Review (2026-12-13, administrative advancement) → Approved (2026-12-13); contract and interface versions unchanged at 0.1.*