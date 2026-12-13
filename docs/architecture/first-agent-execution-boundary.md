# Architecture Proposal — First Working ADR Agent: Task Execution through One Model Provider

- **Document ID:** ARCH-PROPOSAL-008 (approved 2026-12-13; no ADR number assigned; no contract identifier allocated or reserved by this document)
- **Status:** **Approved** by the Project Owner (2026-12-13) — the proposal as a whole is approved. The approval changes no contract status and authorises no implementation: the two new contracts must enter the ADR-STD-001 §6 lifecycle (Draft → Review → Approved) before implementation begins. **D6 was authorised for contract drafting on 2026-12-13** (limited to drafting): ADR-CONTRACT-004 and ADR-CONTRACT-005 were drafted, then advanced to **Approved** (Owner decisions, 2026-12-13). Implementation of the provider-adapter slice was separately authorised and completed on 2026-12-13 (commit `ca03eb3`; independent STRATA review PASS; Q1 resolved — STRATA selected); implementation of the result store, the composition executable, and the rest of the slice remains **not authorised**. Owner decisions recorded: **D1, D3, D4, D5 accepted (2026-12-12)**; **D2 resolved (2026-12-13)** — Outcome A confirmed by the Owner (no Level 3 amendment necessary; the committed Level 3 clarification resolves the identified ambiguity) and Candidate C approved as a distinct Result Store architectural boundary (§5.2 decision block, §13); **proposal approved as a whole (2026-12-13)**. Remaining open: confirmation of the unresolved questions (§13 — Q1, Q2 and Q4 resolved; Q3, Q5, Q6 open); inventory recording and all protected-record updates require separate authorisation (§14).
- **Revision:** 10 (2026-12-13) — documentation synchronisation after the `adr_provider_adapter` implementation (commit `ca03eb3`): stale statements corrected — contracts 004/005 status (Draft → Approved, Owner decisions 2026-12-13); implementation-authorisation state (the provider-adapter slice separately authorised and implemented; the rest of the slice not authorised); the Document-ID status marker. No decision, constraint, exclusion, or scope change; Q1 unchanged (Revision 9); the proposal remains **Approved**. Revision 9 (2026-12-13) — Q1 resolved: the Owner selected **STRATA** as the initial backend for `adr_provider_adapter` (local server, OpenAI-compatible HTTP API); recorded after the implementation commit `ca03eb3` (first slice of `adr_provider_adapter` under Approved ADR-CONTRACT-004). The §13 Q1 entry and the related status statements synchronized. Status remains **Approved**; Q3, Q5, Q6 remain open; no contract change and no scope expansion made by this recording. Revision 8 (2026-12-13) — D6 recorded as **authorised for contract drafting** (limited to drafting): ADR-CONTRACT-004 and ADR-CONTRACT-005 drafted, status **Draft**; the §13 D6 row and the related status statements synchronized. Contract review/approval, implementation authorisation, and scope expansion remain not authorised. Revision 7 (2026-12-13): Q2 resolved: the Owner confirmed the final component names (`adr_provider_adapter`, `adr_result_store`, `adr_task_execution`); under separate Owner authorisation the component boundaries were recorded in `component-boundaries.md` and the OQ-1 assembly-place condition resolved in `task-management-component-boundary.md` §12. Status remains **Approved**; D6 remains deferred; no contract identifier allocated; no implementation authorised. Revision 6 (2026-12-13): Owner approved the proposal as a whole; status **Proposed → Approved**. Approval scope recorded: no contract status change and no implementation authorisation (the ADR-STD-001 §6 contract lifecycles precede implementation; D6 remains deferred); Q4 resolved, Q1/Q2/Q3/Q5/Q6 remain open; inventory recording and protected-record updates require separate authorisation (§14). Revision 5 (2026-12-13): Owner D2 decision recorded: Outcome A confirmed (no Level 3 amendment necessary) and Candidate C approved as a distinct Result Store architectural boundary (§5.2 decision block, §13); the future-extensibility path recorded without expanding the current slice scope; Q4 resolved consistently with multiple results per Task. The proposal remains **Proposed** — the D2 decision approves the boundary direction only; it does not approve the proposal as a whole and authorises no implementation or contract drafting. Corrective pass (same day, within Revision 5): the §5.1 provider cross-reference corrected to Q1; the §5.4.2 gate caveat and the §4.1 Candidate C marking synchronized with the D2 decision; the independent-existence principle stated explicitly in §5.2. Revision 4 (2026-12-13): §5.4.2 synchronized with the committed Level 3 clarification (commit `c7666e0`): the residual-ambiguity caveat recorded as resolved by the Owner-reviewed amendment of Level 3 §6.3/§11; the STRATA-divergence paragraph updated accordingly; both hunks accepted by Owner. The proposal remains **Proposed** — acceptance of this synchronization does not imply approval of the proposal. Revision 3 (2026-12-12): Owner decisions D1/D3/D4/D5 recorded as accepted; D2 limited Level 3 sufficiency assessment performed per Owner instruction (Outcome A — no Level 3 change necessary; recorded in §5.4.2, this document being the architectural pipeline record for the decision); D6 explicitly deferred. Revision 2 (2026-12-12): corrective pass addressing STRATA findings BF-1/BF-2, strengthened result-store justification, failure/restart observable limits; the §5.2 invocation-fact micro-correction was accepted.
- **Date:** 2026-12-12
- **Language:** English, matching the existing architectural records in `docs/architecture/` (the template, ARCH-PROPOSAL-007, is English).
- **Applies to:** the first end-to-end ADR task execution slice; Level 1 §4.1, §5.4; Level 2 §2, §3.3; Level 3 §5, §6.1, §6.3, §7.1, §10, §11, §12; Level 4 §3.8, §8, §9; ADR-STD-001 §2, §6, §9, §10.1; ADR-CONTRACT-001 (unchanged), ADR-CONTRACT-002 (unchanged, still Draft and gated), ADR-CONTRACT-003 (unchanged, Approved).
- **Scope:** the component boundaries, responsibilities, dependencies, and lifecycle policy of the smallest vertical slice that realises: accept one engineering Task → persist it → move it to InProgress through an explicit Task Management operation → invoke one existing model provider synchronously, once → persist the returned result and its association with the Task → recover the Task and its result after application restart. This document **implements nothing**: no production code, no CMake change, no header, no contract draft, and no edit to any inventory, boundary record, or architecture document is made by it. A separate task carries out whatever the Owner later authorises.

---

## 1. Status and decision sought

This proposal was submitted for Project Owner review and decision (ADR-STD-001 §10.1). Since submission, the Owner has decided (§13): **D1 accepted** (model provider boundary, §5.1/§6.1); **D3 accepted** (composition context / initial Composition Root, §5.3/§9); **D4 accepted** (operator-driven lifecycle policy, §8); **D5 accepted** (exclusions, §11). **D2** was accepted with a precise instruction: conduct a limited Level 3 sufficiency assessment of the result-store boundary (§5.4.2). That assessment is performed here and records **Outcome A — no Level 3 change necessary**. The Owner has since decided (2026-12-13): **Outcome A confirmed** and **Candidate C approved** — the Result Store is accepted as a distinct architectural responsibility and boundary, separate from Task Repository and Task Management (§5.2 decision block, §13). **D6 was authorised for contract drafting on 2026-12-13** (limited to drafting): ADR-CONTRACT-004 and ADR-CONTRACT-005 were drafted, then approved (Owner decisions, 2026-12-13; §13). The Owner has since approved the proposal as a whole (2026-12-13); that approval authorises no implementation and no contract work (§13). Implementation of the provider-adapter slice was separately authorised and completed (2026-12-13, commit `ca03eb3`); no other implementation has begun.

Still sought from the Owner: confirmation of the unresolved questions listed in §13 (Q1, Q2 and Q4 resolved; Q3, Q5, Q6 open). The contract review/approval decisions were taken (ADR-CONTRACT-004/005 Approved, 2026-12-13); implementation authorisation was given separately for the provider-adapter slice (implemented, commit `ca03eb3`) — the rest of the slice remains gated.

Facts, proposals, open questions, and assumptions are distinguished throughout: **[fact]** — verified against the repository at HEAD `e27541e`; **[proposal]** — a decision this document asks the Owner to make; **[open]** — unresolved, not decided here; **[assumption]** — stated for review, not established.

## 2. Context and verified current state

All facts below were inspected directly at HEAD `e27541e` (branch `review`); none is taken from a prior report alone.

### 2.1 Implemented and approved (working capabilities)

- **[fact]** `adr_core` (STATIC): `adr::core::Task` domain model — fields `id`, `description`, `status`, `createdAt`, `modifiedAt`; six states (`Pending`, `InProgress`, `Blocked`, `Completed`, `Failed`, `Cancelled`); nine permitted transitions; terminal states `Completed`/`Failed`/`Cancelled`; `reconstitute()` factory restores any valid stored state. **The Task model carries no result, output, or response field.**
- **[fact]** `adr_repo_api` (INTERFACE) + `adr_repo` (InMemory, STATIC) + `adr_sqlite_repo` (SQLite, STATIC): the `TaskRepository` abstraction (`save`/`get`/`remove`) governed by ADR-CONTRACT-001 (Approved, Implemented, Verified). The SQLite adapter persists complete Task records in a `tasks` table (`id`, `description`, `status`, `created_at`, `modified_at`) — durable across application restart.
- **[fact]** `adr_task_management` (STATIC): `adr::app::TaskManagement` with `create`/`get`/`transition`, RT-1 result structs, sole controlled writer to Task state (ADR-CONTRACT-003 §9). Implemented 2026-12-12 (commit `9bf20f2`); independent STRATA verification PASS; Owner-accepted. OQ-3/4/6/7/12 closed (ARCH-PROPOSAL-007 §12; commits `2485e1b`, `e27541e`).
- **[fact]** Build/test infrastructure: CMake + CTest, strict flags (`-Wall -Wextra -Wpedantic -Wconversion -Wshadow`), out-of-tree builds, contract-test pattern per ADR-STD-001 §5, independent verification process (STRATA). Ten CMake targets exist: `adr_core`, `adr_repo_api`, `adr_repo`, `adr_sqlite_repo`, `adr_task_management`, `adr`, and four test executables.

### 2.2 Application entry and composition state

- **[fact]** `src/main.cpp` (target `adr`) is a domain demonstration: it constructs a `Task`, exercises transitions, and prints. It does not use the repository or Task Management. Its dependency invariant is recorded twice: Level 3 §6.1 ("Depends only on the domain; does not depend on `adr_repo_api` or either adapter") and component-boundaries.md ("The `adr` application does not depend on `adr_repo_api` or either adapter").
- **[fact]** No Composition Root exists. ARCH-PROPOSAL-007 §12 OQ-1 resolved the injection contract (option A1: non-owning `TaskRepository&`) but **deferred the assembly place**: "The composition and injection point for Task Management remain open and will be determined when an actual application composition context is established." The dependency graph in component-boundaries.md carries the placeholder "(future consumer — not established; no Composition Root element exists at Level 3)".

### 2.3 Model provider state

- **[fact]** No model-provider integration exists in code. `docs/architecture/contracts/llm-provider.md` is an empty placeholder (0 lines); as are all files in that directory. Level 3 §6.3 lists "Model providers — replaceable providers of intellectual capabilities" among deferred execution-infrastructure elements; Level 3 §10 preserves "Replaceable model providers" as an extension point; Level 3 §11 defers their concrete design to subsequent Level 3 work.
- **[fact]** The OpenCode HTTP Adapter prototype track (`docs/adr-opencode-adapter-prototype-2026-12-08/`) is **research, not production**: phase 1 closed with Owner-accepted artefacts (retry semantics, completion rule, lock stand, external analysis); phase 2 (C++ adapter skeleton) was never opened; the track was CLOSED by Owner 2026-12-10. `EXECUTION-ASSIGNMENT-CANDIDATE.md` is a candidate with undefined architectural status. Its findings are advisory evidence for a future provider contract, not reusable infrastructure. No prototype code exists in `src/`.
- **[fact]** ADR-STD-001 §2 explicitly brings "external provider and tool adapters" within the standard's scope; §6 requires an approved contract before implementation begins (the exploratory-prototype exception is decided by Owner authority, §6/§10.1).

### 2.4 Result persistence state

- **[fact]** No component stores execution results. The Task model has no result field; ADR-CONTRACT-001 stores complete Task records only (§4.3: no field-level mutation); ADR-CONTRACT-002 (Stored Object Contract) is **Draft for Owner Review** and gated by its own §13: it "must not be advanced to Review or Approved, and implementation must not begin against it", until the Stored Object Storage component boundary is established at Level 4 and recorded in the component inventory. That boundary work is paused by Owner decision (bookmarks, 2026-12-12). C2 §1 explicitly lists "execution results" among stored-object content; C2 §8 and §11 explicitly exclude Task-to-stored-object association ("Relationships between stored objects, Tasks, threads, and execution activities are managed outside this contract").
- **[fact]** Level 3 §6.3 defers "Persistence beyond the repository — retention, cleanup, deletion, archival, and history/audit independent of working records (roadmap)". Level 1 §4.1 lists "persistent storage" among execution-infrastructure means. No Level 3 §10 extension point covers result storage specifically ("Replaceable persistence" refers to the TaskRepository abstraction).

### 2.5 Governing rules verified for this proposal

- **[fact]** ADR-STD-001 §2: "Every cross-component dependency MUST either be covered by an approved contract or be explicitly identified as an architectural violation." §6: implementation MUST NOT begin against an unapproved contract. (Note: ADR-STD-001 has no §7.1; the applicable rules are §2 and §6.)
- **[fact]** Level 3 §5 and §12: Level 3 is revisited when implementation "requires a new architectural element or boundary, changes an existing contract or interaction mechanism, or exposes a genuine architectural gap". Level 4 §9: Level 4 does not "introduce architectural elements or system-wide dependencies without Level 3 justification".
- **[fact]** Level 4 §3.8: "Completion of an execution activity does not, by itself, imply completion of the corresponding Task"; Task Management "does not independently infer task completion from execution events".
- **[fact]** Level 3 §5: "No premature abstraction. Speculative abstractions, roles, layers, registries, and generalizations are avoided." Level 3 §10: extension points trigger a return to Level 3 when they "require a new element, a new boundary, a changed contract, or a changed interaction mechanism".

## 3. Problem and architectural justification

The target scenario requires capabilities that have no architectural home today:

1. **Submission to a model provider** — no component, no contract, no code (§2.3). Under ADR-STD-001 §2/§6 this cannot be implemented as an undeclared dependency, and the closed prototype track cannot be adopted into service without re-entering the §6 lifecycle.
2. **Persistence of the model response and its association with the Task** — no storage component exists; the Task model carries no result field; C1 forbids field-level mutation of stored Tasks; C2 is gated, paused, and explicitly excludes Task association (§2.4).
3. **An assembly place** — no Composition Root exists; OQ-1's assembly-place condition is deferred until an actual composition context is established (§2.2).

The smallest slice that reaches the target capability therefore requires, at minimum: one narrow model-provider component boundary with an approved contract; one narrow result-persistence component boundary with an approved contract; and one explicitly authorised composition executable. This proposal specifies those three boundaries and the lifecycle policy of the slice, so the Owner can decide before any contract drafting or implementation begins.

The justification standard of Level 3 §5 applies: each new boundary is introduced only where an established Level 1/2 responsibility and an actual requirement justify it. The actual requirement is the Owner's stated target scenario (first end-to-end task execution through one existing model provider). The established responsibilities are: Task lifecycle control (Level 2 §3.3, Level 3 §6.2.4 — realised), execution-infrastructure means including model providers and persistent storage (Level 1 §4.1, Level 2 §2), and results as outputs of execution (Level 2 §3.3 "Results integration"; Level 4 §3.8 "resulting materials").

## 4. Alternatives considered

### 4.1 Result persistence — three candidates

**Candidate A — extend the Task domain model and change C1/C3 — REJECTED.**
Adding a result field to `adr::core::Task` would require: an `adr_core` change (the domain is the most protected layer; every adapter and test depends on it); a change to ADR-CONTRACT-001 (Approved — contracts change through the §7 lifecycle, and C1 §4.3 records "no field-level mutation"); a change to the SQLite schema and `reconstitute()`; and a change to ADR-CONTRACT-003 (Approved) if Task Management were to expose result operations. It also conflates two distinct concepts — the engineering work item (Task) and its execution output (result) — which the records keep apart (Level 4 §3.8: the executor "provides the resulting materials" separately from Task status; C2 §1.1 separates Stored Objects from result status). Blast radius: maximal; reversibility: low.

**Candidate B — use Stored Object Storage (ADR-CONTRACT-002) — REJECTED for this slice.**
C2 is Draft for Owner Review and gated by its own §13 (SOS boundary not established at Level 4; component not in the inventory); the SOS boundary track is paused by Owner decision. C2 §11 explicitly excludes Task-to-stored-object association, and C2 §8 states relationships are managed outside the contract — so even a successful SOS implementation would leave capability 5 (association) without a home and would require yet another mechanism. Adopting B would reopen the paused SOS track and import its full versioning semantics for a slice that needs one immutable response per invocation. (This proposal does not silently inherit any C2 semantics; Candidate C defines its own narrow semantics in §6.2.)

**Candidate C — a separate, narrowly scoped result-persistence component — RECOMMENDED [proposal]; APPROVED by the Owner as a boundary direction (2026-12-13, §5.2 decision block).**
One new STATIC component owning persisted execution results and their Task association; no change to `adr_core`, C1, C3, or the SOS track. Detailed in §6.2. Recommended because it is the smallest option that reaches all six target capabilities, keeps every approved contract untouched, and is additive and reversible. It was **recommended, not approved**, at proposal time; the Owner has since decided (§13, D2): Candidate C is approved as a boundary direction (§5.2 decision block).

### 4.2 Model provider — three options

**Option 1 — inline provider call inside the composition executable, no declared component — REJECTED.**
An external provider adapter is a cross-component dependency explicitly within ADR-STD-001 §2 scope; an undeclared dependency on an external service would be an architectural violation (§2: "every cross-component dependency MUST either be covered by an approved contract or be explicitly identified as an architectural violation"). It would also make the provider untestable behind a contract and bake one provider into the executable.

**Option 2 — a generic provider framework (registries, routing, multiple adapters) — REJECTED.**
Level 3 §5: "Speculative abstractions, roles, layers, registries, and generalizations are avoided." The slice needs one synchronous invocation through one existing provider; a framework is premature abstraction and would decide replaceability mechanics that Level 3 §11 defers.

**Option 3 — one narrow model-provider component boundary with a single synchronous operation — RECOMMENDED [proposal].**
Detailed in §6.1. Keeps providers replaceable at the composition level (the assembly place selects the concrete adapter — Level 3 §10 extension point preserved), keeps the interface contract-testable, and confines the slice to one invocation.

### 4.3 Composition — two options

**Option 1 — extend the existing `adr` executable — REJECTED.**
It would break the recorded invariant that `adr` depends only on the domain (Level 3 §6.1; component-boundaries.md invariants). The existing executable and its invariant remain untouched.

**Option 2 — a new, explicitly authorised wiring executable as the initial Composition Root — RECOMMENDED [proposal].**
Detailed in §9. The dependency graph already anticipates a future consumer; this is its first concrete realisation, under explicit Owner authorisation.

## 5. Recommended architecture

### 5.1 Model provider boundary [proposal]

One narrow component realising a single synchronous invocation through one existing model provider.

- **Component identity and proposed name:** CMake target `adr_provider_adapter` (STATIC); namespace `adr::provider`; primary type `adr::provider::ModelProviderAdapter`. Grounding: "model provider" is the established term for a replaceable source of intellectual capabilities (Level 2 §2 — Approved; glossary entry 7 "model"; Level 3 §6.3, §10); "adapter" is established project vocabulary for a concrete realisation behind an abstraction (the repository adapters). The empty stub file `docs/architecture/contracts/llm-provider.md` is **not** adopted as a name or a definition — it is a placeholder with no content; the stub-name question is recorded as an open item (§13, Q6). Final name confirmed by the Owner (2026-12-13, §13 Q2).
- **Responsibility:** submit one work statement (the Task's description plus any caller-supplied context) to one configured external model provider and return the provider's response as an opaque-to-ADR text result. The component owns: request assembly, transport to the configured provider, response capture. It does **not** own: Task state, Task lifecycle, result storage, result acceptance, provider selection among many, retries, routing.
- **Permitted dependencies:** PRIVATE on the concrete provider SDK/HTTP client of the one existing provider chosen by the Owner (Level 5 detail; **[resolved]** STRATA — §13, Q1); no dependency on `adr_core`, on the repository, or on Task Management. The component does not know what a Task is; it receives and returns text. This keeps it interchangeable at the composition level (Level 3 §10: replaceable model providers).
- **Minimum externally consumed interface [proposal, contract-stage detail]:** one operation — `submit(request) → response`, synchronous, single-shot. Request: work statement text (+ optional caller context). Response on success: response text plus provider-side identity information sufficient to record which provider produced it. Failure outcomes are reported as errors; response text is present only when the provider returned one, and provider identity is recorded when known (§5.2, BF-2). Full operation semantics, error taxonomy, and limits belong to the contract (later, separately authorised task), not to this proposal.
- **Error categories [proposal direction]:** at minimum — invalid input; provider unavailable/transport failure; provider-side refusal or error response. Timeout behaviour: **not provided, explicitly unspecified** — following the recorded precedent of ADR-CONTRACT-003 §7.8 (timeout and cancellation are not part of the interface; the contract states this explicitly rather than leaving it silent). **[open]** exact taxonomy — contract stage.
- **Nondeterminism and guarantees:** a model response is a nondeterministic input. The component guarantees only: the returned text is the provider's response as received (no semantic transformation); failures are reported as errors, never as successful completion; no retry is performed implicitly. It guarantees nothing about response quality, correctness, or acceptance — those are outside the component (Level 4 §3.8; Quality Control separation, Level 1 §6). Contract-stage handling of nondeterminism follows ADR-STD-001 §3.5 (deterministic and reproducible under controlled inputs wherever reasonably possible — for a model provider this means the contract defines testable behaviour at the boundary, e.g. against a controlled/fake provider, not determinism of the model itself).
- **Why persistence is not the provider's responsibility:** the component's boundary ends at "response received". Persisting the response is a separate concern with separate durability semantics (§6.2); merging them would make the provider component own Task-adjacent state, couple transport failure to storage failure, and prevent re-submission or result inspection without a provider round-trip. Level 4 §3.8 keeps executor reporting ("provides the resulting materials") distinct from Task state management; the same separation applies here.

**Explicitly excluded from this boundary:** streaming; retries; cancellation; asynchronous execution; multiple providers; routing; registries; generic provider frameworks; any Task-awareness.

### 5.2 Result persistence — Candidate C [proposal]

One narrow component owning persisted execution results and their association with Tasks.

**Owner decision (2026-12-13) — Candidate C APPROVED as a boundary direction.** The Owner confirms the D2 assessment conclusion — **Outcome A**: no Level 3 amendment is necessary; the existing Level 3 architecture, as clarified by the committed clarification (commit `c7666e0`), resolves the identified ambiguity; detailed design may proceed at Level 4. The Owner approves the Result Store as a distinct architectural responsibility and boundary, separate from Task Repository and Task Management. The approved direction:

1. The Result Store owns durable persistence and retrieval of execution results.
2. Results are associated with their originating Task; the Result Store is not responsible for Task lifecycle or state.
3. A Task may have multiple results; no one-to-one Task–Result relationship is imposed.
4. Results are independently retrievable; consumers need not load or carry all results of a Task whenever they access it.
5. Result persistence does not imply result approval, acceptance, correctness, or completion of the originating Task.
6. The Result Store makes no engineering decisions and controls no Task state.
7. Result retention, archival, and deletion remain distinct from Task lifecycle transitions.

**Future extensibility — preserved, not implemented.** The approved boundary must not unnecessarily constrain plausible future capabilities: independent and interdependent results; intermediate and partial results produced during long-running or asynchronous execution; results produced by different execution stages or executors; future relationships between results, such as derivation, aggregation, or supersession; selective retrieval of results and their relevant context. What is preserved is only the architectural freedom to add such capabilities later without redesigning the Result Store boundary. The principle to preserve especially explicitly: the Result Store supports the independent existence, retrieval, and further development of results, without making the Task a container for them. The mechanism for relationships between results is a future task. What is **not** introduced now: no result-dependency graph or provenance system; no speculative APIs, schemas, metadata models, or algorithms for these extensions. This decision does not expand the first-agent implementation scope and does not approve or implement asynchronous execution; the current slice remains exactly as specified below — one synchronous invocation, one result persisted per invocation.

- **Component identity and proposed name:** CMake target `adr_result_store` (STATIC); namespace `adr::result`; primary type `adr::result::ResultStore`. Grounding: "result" is established vocabulary (Level 2 §3.3 "Results integration — integrating outputs … into a consistent working result"; Level 4 §3.8 "the resulting materials"); "store" is used here deliberately and **not** "repository", because "repository" is established project vocabulary tied to the `TaskRepository` abstraction and ADR-CONTRACT-001 — the result store must not be read as a second Task repository. Final name confirmed by the Owner (2026-12-13, §13 Q2).
- **Ownership of persisted results:** the component owns the persisted execution result records and their Task association. Record content, at proposal level (no schema or API designed here): the Task identifier; creation timestamp; provider identity **when known**; and the outcome representation — on **success**, the response text is available and stored; on **failure**, response text may be absent, and the record still stores the invocation outcome. **Absence of response text must not be interpreted in either direction**: a failure record with no response text establishes that the adapter operation's unsuccessful outcome was recorded; it does not, by itself, establish that the request was actually sent to the provider or processed by it — after a transport failure (for example, during local preparation or connection establishment), those facts may remain unknown, and the fact that the adapter was instructed to perform an invocation is not equivalent to either of them. The absence of response text likewise does not establish that no invocation was attempted. It owns no Task state and interprets no content.
- **Task-to-result association:** stored as data owned by this component — each result record carries the Task id it belongs to. The association is **not** a field of Task (Task model untouched), **not** part of C1 (approved contract untouched), and **not** a Stored Object relationship (C2 untouched). The store does not validate Task existence: it accepts an id string; ensuring the id refers to a real Task is the caller's responsibility (the composition context obtains it through Task Management). This keeps the component free of any dependency on `adr_core`, the repository, or Task Management.
- **Retrieval after restart:** retrieval by Task id (all results associated with a Task) and by result reference. **Durability attribution (BF-1 correction):** restart durability is **not** a promise of the general Repository Contract — ADR-CONTRACT-001 §7 (Compatibility and versioning) explicitly makes the common contract version-agnostic about on-disk format, schema, and persistence versioning. Established restart durability in ADR is an **adapter-specific property**: ADR-CONTRACT-001 §8.2 records that `SQLiteTaskRepository` data "survives process restart" (written to the database file, re-read on reopen), and that the common contract does not require this of InMemory. The result store's durability guarantee must therefore be stated by **its own future contract**; ADR-CONTRACT-002 §7 is citable as an example of how such a guarantee is expressed (content persisted outside transient process memory, retrievable after application restart) — but C2 is **Draft**, and its status establishes no approved guarantee. The slice requires durable storage (capability 6); the exact guarantee wording, mechanism (e.g. SQLite — **[assumption]**), and limits are contract-stage decisions. Nothing here broadens the guarantee beyond what those sources support.
- **Durability and failure semantics [proposal direction]:** success = durably persisted and retrievable after restart; failure = no partial record reported as successful (all-or-nothing per store operation); error categories at minimum — invalid input; result not found; storage failure. Exact taxonomy and guarantees belong to the contract (later task). The component performs no automatic deletion, archival, or retention (those are administrative operations over stored data — roadmap; Level 3 §6.3 "persistence beyond the repository" category).
- **Relationship to Task lifecycle and deletion:** results are independent of Task state transitions — a Task transition never modifies or deletes stored results; a Task removal (C1 `remove`) does not automatically delete its results. Result deletion, if ever needed, is a separate administrative operation outside this slice. This mirrors the recorded principle that lifecycle operations and stored-content operations are distinct (C2 §8 states the same shape for Stored Objects; Candidate C defines its own semantics here and does not inherit C2's).
- **Permitted dependencies and boundary:** STATIC; PRIVATE on the concrete storage mechanism (e.g. SQLite); no dependency on `adr_core`, `adr_repo_api`, adapters, or Task Management. Public interface: the result record types and the store operations (contract-stage).
- **Why this does not extend the Task domain model or reopen the Stored Object Storage track:** the Task entity, `adr_core`, C1, C3, and the SQLite `tasks` schema are untouched; the SOS track (C2, boundary establishment, inventory recording) remains Draft/gated/paused exactly as it is. Candidate C adds one additive component; if the Owner later establishes SOS, the two can coexist — result records are not Stored Objects and C2's versioning semantics are not implied.

**Comparison summary (§4.1):** A changes three approved/protected layers and conflates work item with output; B reopens a paused, gated track and still leaves association homeless; C is additive, narrow, reversible, and reaches all six capabilities. **C is recommended and approved by the Owner as a boundary direction (2026-12-13, decision block above); the proposal as a whole has since been approved by the Owner (2026-12-13).**

**Observable limits — failure and restart semantics (revision 2).** The slice states its observable limitations precisely and promises nothing beyond them:

- `InProgress` with no persisted result after restart does **not** establish whether the provider was invoked.
- The provider may have processed the request even if the client received no reliable response.
- A response may have been received but lost before persistence.
- A persisted result establishes that the result was stored — **not** that the Task was completed or accepted.
- `InProgress` with a persisted result remains subject to an explicit operator decision (§8).

The slice promises **neither exactly-once invocation nor automatic recovery**. No retries, asynchronous execution, cancellation, or new lifecycle mechanism are introduced (§11).

### 5.3 Composition context [proposal]

A new, explicitly authorised wiring executable — the initial Composition Root. Detailed in §9. It assembles the existing components (Task Management, SQLite repository) with the two proposed components (provider adapter, result store) and exercises the scenario through a minimal console path. It is an assembly place, not a new permanent agent role and not an Orchestrator implementation (§9).

### 5.4 Governance assessment — how the two new boundaries are established

The two proposed components are new declared component boundaries (ADR-STD-001 §2). The governing rules pull in two directions:

- **Against automatic establishment at Level 4:** Level 3 §5/§12 — Level 3 is revisited when implementation "requires a new architectural element or boundary"; Level 4 §9 — Level 4 does not introduce architectural elements without Level 3 justification; Level 3 §11 defers "model providers" and "persistence beyond the repository" to **subsequent Level 3 work**.
- **For establishment within existing Level 3 justification:** Level 1 §4.1 establishes execution infrastructure (models, persistent storage) as a recognised enabling foundation; Level 3 §6.3 names both categories and defers their concrete decomposition (deferral to later design work is exactly what this proposal is); Level 3 §10 preserves "Replaceable model providers" as an extension point, and Level 3 §5 requires necessary integration points to be anticipated; the Task Management precedent shows a component boundary being established by a Level 4 boundary decision recorded in the inventory, without amending Level 3 — because Level 3 had already defined the element and justified it.

Note on document status **[fact]:** Level 3 is **Draft for Owner Review** (v0.1, 2026-12-06) and Level 1 is a **working architectural foundation** (not Approved); Level 2 is Approved. The assessments below are made against this effective baseline — the same baseline under which the Owner accepted D1. If Level 3 is later revised, these assessments are revisited at that time.

**Assessment and decision status, per component:**

1. **Model provider boundary — D1 ACCEPTED by Owner (2026-12-12).** The Owner accepted the boundary on the basis that `adr_provider_adapter` is a distinct component whose concrete replaceable integration can be designed at Level 4 under the existing Level 3 architecture. Per the Owner instruction, this decision is not reopened without identifying a concrete contradiction in the primary sources. The assessment that supported it: Level 1 §4.1 and Level 2 §2 (replaceable providers of intellectual capabilities); Level 3 §6.3 (model providers — deferred execution-infrastructure category) and §10 (preserved extension point "Replaceable model providers"); no new functional area, no changed established boundary, replaceability preserved.
2. **Result-persistence boundary — D2 controlled assessment performed per Owner instruction (2026-12-12).** The Owner accepted the direction of Candidate C with a precise instruction: conduct a limited architectural sufficiency assessment of the proposed `adr_result_store` boundary against the existing Level 3 architecture, distinguishing (i) an existing provision that is sufficient but needs explicit documentation, (ii) a genuine architectural gap requiring a Level 3 change, and (iii) a design detail properly belonging to Level 4. Qwen may assess and recommend; only the Owner may approve a Level 3 change. This assessment is recorded here — this document is the architectural pipeline record for the decision. It is a controlled decision gate, **not** an approved boundary.

   *Assessment basis — exact Level 3 provisions:*

   - **Level 3 §9.4 (State management)** — the decisive provision: "State that crosses or outlives a single element — Task state, shared context, **persisted results** — has an explicit owner. Ownership defines who may mutate it, under what invariants, and how other elements observe it. State ownership and its invariants are specified at the boundary." This is an existing, explicit Level 3 requirement that persisted results have a boundary-specified owner. The proposed `adr_result_store` is exactly such an owner: it would own result mutation (store), invariants (immutability, association integrity), and observation (retrieval) at its boundary. §9.4 states this cross-cutting rule in the present tense; the deferral sentence within §9.4 covers "shared-context lifecycle and persistence beyond the repository" *details*, not the ownership requirement itself.
   - **Level 3 §6.3 (Deferred elements)** — "Persistence beyond the repository" is a recognised execution-infrastructure category whose "concrete decomposition is deferred". Result persistence is persistence beyond the TaskRepository (results are not Task records; ADR-CONTRACT-001 covers complete Task records only). Designing a concrete bounded component for it is the deferred work itself — not a contradiction of the deferral.
   - **Level 1 §4.1 + Level 2 §3.3 (Approved)** — "persistent storage" is an execution-infrastructure means (Level 1 §4.1); results are execution outputs (Level 2 §3.3 "Results integration"). Together they supply the Level 1/2 responsibility grounding that Level 3 §5 (Justification) requires before a boundary is introduced. The actual requirement is the Owner's target scenario (capabilities 5–6: persist the result and its Task association; recover after restart).
   - **Level 4 §9** — Level 4 must not introduce architectural elements "without Level 3 justification". The justification identified above (§9.4 requirement + §6.3 category deferral + Level 1/2 grounding) exists in the records; the assessment concludes it is sufficient, so Level 4 specification of the concrete boundary proceeds under Owner authority — the same mechanism by which D1 was accepted and by which the Task Management boundary was recorded without amending Level 3.

   *Why existing components cannot own this responsibility without violating established boundaries or contracts:* (a) the **Task domain model** carries no result field; adding one changes `adr_core`, collides with ADR-CONTRACT-001 §4.3 (no field-level mutation) and C1's scope (complete Task records; §7 makes the common contract version-agnostic about persistence), and conflates work item with output (§4.1, Candidate A). (b) **Task Management** owns controlled Task operations and lifecycle only — Level 4 §3.8: it "does not independently infer task completion from execution events"; owning execution outputs would extend it beyond its recorded boundary (component-boundaries.md; ADR-CONTRACT-003 §9). (c) The **Repository** is governed by C1, whose operations cover Task records; storing results there would extend an approved contract's scope without passing its lifecycle (ADR-STD-001 §2, §7). (d) The **provider adapter** excludes persistence by design (§5.1): coupling transport to storage would conflate two failure domains. (e) **Stored Object Storage** (C2) is Draft and gated by its own §13, the boundary work is paused, and C2 §11 explicitly excludes Task-to-stored-object association — even a completed SOS would leave the association homeless.

   *Three-way distinction required by the Owner instruction:*

   - **Existing provision sufficient but needing explicit documentation:** Level 3 §9.4's ownership requirement for persisted results. It exists and is sufficient; this assessment documents it as the boundary justification. The documentation act is this record — no Level 3 text change.
   - **Genuine architectural gap requiring a Level 3 change:** none identified. No existing provision conflicts with the result-store boundary; no required capability is unrealisable within the established architecture (Level 4 §8 test); no established responsibility, boundary, or contract changes (Task Management stays lifecycle-only; Repository stays C1-scoped; the `adr` executable invariant is untouched; no functional area changes).
   - **Design detail properly belonging to Level 4:** the concrete component form — name, target type, dependencies, operation set, record shape, storage mechanism — and all contract content. These remain Level 4/contract-stage decisions (§5.2, §6.2, §7); D6 (contract drafting) is deferred.

   *Conclusion — Outcome A: no Level 3 change is necessary.* The existing Level 3 architecture sufficiently supports the proposed responsibility and component boundary: §9.4 requires the ownership specification the boundary provides, §6.3 defers its concrete decomposition to exactly this kind of design work, and the Level 1/2 grounding satisfies §5's justification principle. The Level 3 §10/§12 "return to Level 3" trigger is satisfied by this documented assessment: the revisit concludes that existing provisions suffice, so no Level 3 modification is required — and per the Owner instruction, Level 3 must not be modified merely to restate or reinforce an already sufficient architectural basis. The proposal continues at Level 4: the result-store boundary may be specified and recorded (component inventory, after Owner approval of the proposal) without any Level 3 edit.

   *Honest caveats (recorded, not hidden):*

   - **Residual ambiguity — resolved by the committed Level 3 clarification (2026-12-12, commit `c7666e0`):** the original caveat recorded that Level 3 §6.3's enumerated scope for "persistence beyond the repository" did not literally enumerate result storage, so Outcome A rested on reading §9.4's explicit "persisted results" mention together with §6.3's category deferral. The Owner-reviewed clarification amended Level 3 §6.3 and §11: persistence of execution results — the outcome of execution work and its association with the originating Task — is now explicitly included in that category; explicit ownership at its boundary is required (§9.4); and whether realization requires a dedicated component, and that component's identity, dependencies, and interfaces, are Level 4 design decisions subject to Owner approval. The Outcome A conclusion now rests on explicit Level 3 text rather than an interpretive reading, and the former R2 fallback route is no longer needed to resolve this ambiguity.
   - **Baseline status:** Level 3 is Draft for Owner Review, not Approved (§5.4 note above). The conclusion is relative to the effective baseline under which D1 was accepted; a future Level 3 revision reopens it.
   - **Gate preserved:** this assessment was recorded as a controlled decision gate, not an approved boundary. The Owner has since resolved D2 (2026-12-13): Outcome A confirmed and Candidate C approved as the boundary direction (§5.2 decision block, §13). The gating circumstance remains: final documentary establishment of the boundary in the component inventory still requires separate Owner authorisation (§14). The proposal as a whole has since been approved by the Owner (2026-12-13); that approval does not itself record the boundary in any protected record.

   STRATA's earlier review found this boundary genuinely ambiguous and recommended the conservative route (R2). This assessment, performed against the exact provisions above, reaches Outcome A; the divergence is recorded here rather than suppressed. The Owner subsequently resolved the ambiguity through the committed Level 3 clarification (commit `c7666e0`), which supersedes the competing readings.

Status of the governance question after this revision: **D1 accepted** (Owner, 2026-12-12); **D2 decided (2026-12-13) — Outcome A confirmed and Candidate C approved** by the Owner (§5.2 decision block, §13); the gate is closed as to the assessment conclusion and the boundary direction. No implementation begins before Owner approval of the proposal and the contract lifecycles (ADR-STD-001 §6) complete. D6 (contract drafting) was authorised on 2026-12-13, limited to drafting; both contracts were since approved (Owner decisions, 2026-12-13; §13). Implementation of the provider-adapter slice was separately authorised and completed (2026-12-13, commit `ca03eb3`); no other implementation has begun.

## 6. Component boundaries, responsibilities and dependencies

### 6.1 Proposed component: `adr_provider_adapter` (name confirmed by Owner, §5.1)

| Property | Value [proposal] |
|---|---|
| Type | STATIC |
| Responsibility | one synchronous submission to one configured external model provider; response capture |
| Namespace / type | `adr::provider` / `ModelProviderAdapter` |
| Dependencies | PRIVATE: concrete provider client of the Owner-chosen existing provider. No dependency on `adr_core`, repository, Task Management, result store |
| Consumed interface | `submit(request) → response` (single operation; contract-stage detail) |
| Exclusions | streaming, retries, cancellation, async, multi-provider, routing, registries, frameworks, Task-awareness, persistence |
| Contract required | yes — new interface contract (Tier 2 expected; identifier per the identifier register at drafting time; **not allocated by this proposal**) |

### 6.2 Proposed component: `adr_result_store` (name confirmed by Owner, §5.2)

| Property | Value [proposal] |
|---|---|
| Type | STATIC |
| Responsibility | persist execution results (immutable response text + Task id + provider identity + timestamp); retrieve by Task id / result reference |
| Namespace / type | `adr::result` / `ResultStore` |
| Dependencies | PRIVATE: concrete storage mechanism (e.g. SQLite — contract/Level 5 stage). No dependency on `adr_core`, repository, Task Management, provider adapter |
| Consumed interface | store operation + retrieval operations (contract-stage detail) |
| Exclusions | Task state, lifecycle inference, acceptance decisions, deletion/archival/retention policies, content interpretation, Stored Object versioning semantics |
| Contract required | yes — new interface contract (Tier 2 expected; identifier per the identifier register at drafting time; **not allocated by this proposal**) |

### 6.3 Existing components — unchanged

`adr_core`, `adr_repo_api`, `adr_repo`, `adr_sqlite_repo`, `adr_task_management` are used as they are. No change to any of their boundaries, contracts, or code. The `adr` executable keeps its domain-only dependency invariant (§9).

### 6.4 Dependency picture (proposed, not built)

```
adr_task_execution (EXECUTABLE — composition context, §9)
   ▲ PRIVATE ──▶ adr_task_management      (PUBLIC adr_core transitively)
   ▲ PRIVATE ──▶ adr_sqlite_repo          (concrete adapter choice: assembly place)
   ▲ PRIVATE ──▶ adr_provider_adapter     (new; PRIVATE provider client)
   ▲ PRIVATE ──▶ adr_result_store         (new; PRIVATE storage mechanism)
```

All four edges are assembly-place choices made by the composition context; no existing component gains a dependency on any other. The two new components depend on nothing inside ADR except their private concrete clients. **[proposal]** — verified against `cmake --graphviz` only when built, in a later authorised task.

## 7. Observable contracts required

Per ADR-STD-001 §2 (every cross-component dependency covered by an approved contract) and §6 (no implementation against an unapproved contract):

1. **Model-provider interface contract** — governs `adr_provider_adapter`'s consumed interface: operation set, request/response data, error taxonomy, timeout statement (expected: explicitly not provided, per the C3 §7.8 precedent), nondeterminism handling at the boundary (§3.5), verification strategy proportionate to tier (§5).
2. **Result-store interface contract** — governs `adr_result_store`: operations, record shape, association semantics, durability guarantee (retrieval after restart), failure taxonomy, verification strategy.
3. **Composition context** — no contract of its own: nothing depends on the executable; its dependencies are covered by ADR-CONTRACT-001, ADR-CONTRACT-003, and the two new contracts. Its console surface is not a cross-component interface.

Contract drafting is a **later, separately authorised task**. This proposal allocates and reserves no identifiers; the identifier register shows the next free `ADR-CONTRACT-NNN` number at drafting time. No contract status changes here; ADR-CONTRACT-001/002/003 are untouched.

## 8. Task lifecycle policy for the slice

Grounded in Level 4 §3.8 (Approved methodology): "Completion of an execution activity does not, by itself, imply completion of the corresponding Task"; Task Management "does not independently infer task completion from execution events".

**Policy — accepted by Owner (D4, 2026-12-12) — explicit, operator-driven:**

1. **Before invocation:** the Task is created (Task Management `create`, status `Pending`) and moved to `InProgress` by an **explicit Task Management transition operation** issued by the operator through the composition context. This is the only automatic-adjacent step, and it is an explicit operation, not an inference: `Pending → InProgress`.
2. **Invocation:** the provider adapter is called once, synchronously. The provider response carries **no lifecycle meaning**: no component infers Task state from it. A successful response does not complete the Task; an error response does not fail it.
3. **After invocation:** the result is persisted through the result store (association with the Task id) **regardless of outcome** — success and failure are both recorded as results; on failure, response text may be absent (§5.2). The Task state is **unchanged** by the invocation; it remains `InProgress`.
4. **Operator decision:** the transition out of `InProgress` (`Completed`, `Failed`, or `Cancelled`) is an **explicit operator decision**, carried out through a Task Management transition operation. The composition context may present the outcome and offer the operator an explicit command for it; it never issues a transition automatically. Which decision follows which outcome — and when — remains with the Owner/operator (Level 1 §5.4: execution is subject to authority constraints; Level 4 §3.8: the evaluation of execution outcome in Task context is coordination responsibility, deferred with Orchestrator design — in this slice it is simply the operator's).
5. **Restart recovery:** after application restart, the Task state is recovered through the repository (Task Management `get`), and its results through the result store. Recovery restores state; it performs no transition and makes no completion inference.

**No component may infer Task lifecycle decisions from a provider response.** This is a slice invariant, to be reflected in the contracts' verification strategies and in the composition's behaviour.

The accepted policy preserves the §5.2 fact distinctions: the adapter being instructed to invoke, the request actually being sent, and the provider processing the request are not equivalent facts — a recorded unsuccessful adapter outcome does not establish that the request was sent or processed. No retries, automatic recovery, exactly-once guarantees, or additional lifecycle states are introduced (D4 instruction).

## 9. Composition and wiring

**Composition context — accepted by Owner (D3, 2026-12-12):** a new EXECUTABLE target — name `adr_task_execution` (**final name confirmed by the Owner, §13 Q2**; the name must not be read as implementing the Execution Management element, §11) — as the initial Composition Root. The existing `adr` executable remains unchanged; the proposed scope and dependencies are preserved; no additional composition infrastructure is introduced.

- **What it assembles:** `TaskManagement` over `SQLiteTaskRepository` (durable Task persistence — restart recovery requires it); `ModelProviderAdapter` configured with the one existing provider chosen by the Owner; `ResultStore` over a durable mechanism. Injection follows the recorded A1 contract: Task Management takes a non-owning `TaskRepository&`; the composition context owns the concrete objects and their lifetimes (ARCH-PROPOSAL-007 §12 OQ-1; the repository must outlive Task Management).
- **Dependency permissions:** PRIVATE edges to `adr_task_management`, `adr_sqlite_repo`, `adr_provider_adapter`, `adr_result_store` (§6.4). Selecting the concrete repository adapter is precisely what an assembly place does; adapters remain interchangeable for every other consumer.
- **Why the existing `adr` executable and its invariant remain untouched:** the new target is separate; `adr` keeps depending only on `adr_core` (Level 3 §6.1; component-boundaries.md invariant). No existing target's dependencies change.
- **Why this is an assembly place, not a new permanent agent role or Orchestrator implementation:** the executable wires existing and proposed components and drives one scenario; it owns no coordination responsibility, makes no engineering decisions, and implements no Orchestrator internal decomposition (deferred — Level 3 §6.2.1, §11). It introduces no agent identity or topology (glossary entry 6: agent identity/topology not decided). The dependency graph's "(future consumer)" placeholder is realised by it for the first time, under explicit Owner authorisation. Whether a permanent coordinating element ever supersedes or subsumes this wiring is a future Level 3 question, not decided here.
- **OQ-1 composition-place condition:** the deferral said the assembly place "will be determined when an actual application composition context is established". This proposal establishes exactly that context. **[proposal]** With Owner approval, the OQ-1 assembly-place condition is resolved (recorded in ARCH-PROPOSAL-007 §12 and component-boundaries.md by a later authorised task — not here).
- **Minimal console-driven path:** the executable runs the scenario end-to-end: (1) accept one engineering Task (description supplied by the operator at the console or as an argument); (2) create + persist via Task Management; (3) explicit transition to `InProgress`; (4) one synchronous provider invocation; (5) persist the result + association via the result store; (6) print the outcome and the Task state; (7) on a second run, recover the Task and its result from durable storage and print them — demonstrating capability 6. The console surface is minimal (no GUI/CLI framework; the Owner-interaction element's concrete client remains deferred — Level 3 §11). Operator-driven transitions (§8.4) are offered as explicit console commands, never automatic.

## 10. Verification requirements

For the eventual implementation (later authorised task), proportionate to tier (ADR-STD-001 §5):

1. **Contract tests** for both new interfaces, derived from the contracts (not from implementations), executable against any conforming implementation — including a controlled/fake provider for the adapter contract (nondeterminism handled at the boundary, §5.1).
2. **Restart-recovery test:** Task and result persisted, application restarted (process boundary), both recovered — the scenario's capability 6, verified against durable storage.
3. **Lifecycle-policy test:** no Task transition occurs automatically as a consequence of a provider response (success or failure); transitions occur only through explicit Task Management operations (§8 invariant).
4. **Boundary probes** in the established pattern (graph consistency via `cmake --graphviz`; isolation of the new components' internals), as done for Task Management (probes P1–P4).
5. **Build discipline:** out-of-tree build, strict flags, zero warnings; CTest registration.
6. **Independent verification** (STRATA pattern) before Owner acceptance, as for commit `9bf20f2`.

## 11. Explicit exclusions

Exclusions **accepted by Owner (D5, 2026-12-12)** — the first working agent remains limited to the proposed vertical slice; scope is not expanded during corrective editing. Excluded from this proposal and the first slice (carried from the independent assessment, verified against the records):

- **Quality Control / independent evaluation** of results — context separation applies (Level 1 §6; Level 3 §6.2.3); no assessment component or mechanism here.
- **Memory and Learning** (Level 3 §6.3 deferred).
- **Provenance graph** / derivation relationships (C2 §11 excludes them; nothing here introduces one).
- **Stored Object Storage** — C2 remains Draft/gated; the SOS boundary track stays paused; no Stored Object semantics are inherited by Candidate C.
- **Full Execution Management** — resource allocation, dependency and parallelism management, executor coordination, results integration (Level 3 §6.3 deferred; AQ-002 open).
- **Result acceptance** — no component determines whether a result is accepted; "Approved Artifact" status (Level 1 §5.5) is not conferred here.
- **Automatic completion inference** — forbidden by §8 (Level 4 §3.8).
- **Streaming, retries, cancellation, asynchronous execution** (provider boundary, §5.1).
- **Multiple providers, routing, registries, generic provider frameworks** (§4.2 option 2 rejected).
- **Orchestrator internals** — planning, decomposition, conclusion (Level 3 §6.2.1, §11 deferred).
- **Owner-interaction client/transport beyond the minimal console** (Level 3 §11 deferred).
- **Task hierarchy / graph representation** (AQ-002 open, deferred).
- **Deletion, archival, retention policies** for results (administrative operations — roadmap; Level 3 §6.3 category).
- **Any change to** `adr_core`, C1, C2, C3, the `adr` executable, Level 1–4 documents, or protected records.

## 12. Consequences, risks and migration implications

**Consequences of approval (proposal approved 2026-12-13; execution gated by the contract lifecycles and separate authorisations):**

- Two new contracts enter the ADR-STD-001 §6 lifecycle (Draft → Review → Approved) before any implementation; two new components are recorded in the component inventory after establishment (protected-record updates — §14).
- The OQ-1 assembly-place condition is resolved; the composition context becomes the recorded initial Composition Root.
- The first end-to-end capability exists: Task → provider → persisted result → restart recovery, with operator-driven lifecycle.

**Risks:**

- **Governance risk:** D1 is accepted; for D2 the Owner confirmed Outcome A (no Level 3 change necessary) and approved the result-store boundary as a distinct responsibility (2026-12-13, §5.2 decision block) — the assessment gate is closed as to its conclusion and the boundary direction. The proposal as a whole has been approved (2026-12-13); inventory recording still requires separate authorisation (§14). Mitigation: the assessment cites exact provisions and states its caveats openly (§5.4.2).
- **Scope-creep risk:** the slice could be mistaken for Orchestrator or Execution Management design. Mitigation: §11 exclusions; the composition executable owns no coordination responsibility (§9).
- **Nondeterminism risk:** provider behaviour is not reproducible; contract tests must exercise the boundary against controlled inputs (fake provider), and guarantees are stated at the boundary only (§5.1).
- **Provider-choice risk:** the slice integrates one Owner-chosen existing provider; replaceability is preserved structurally (narrow interface, composition-level selection) but untested until a second provider exists — accepted for the slice, recorded here.
- **Result-store placement risk:** STRATA's earlier independent review found this boundary genuinely ambiguous and recommended the conservative route; that historical finding stands as recorded. The subsequent Owner-reviewed Level 3 clarification (commit `c7666e0`, amending §6.3 and §11) resolved the textual ambiguity: execution-result persistence and its association with the originating Task are explicitly included in the deferred category, explicit ownership of persisted result state is required at the boundary (§9.4), and whether realization requires a dedicated component — and its identity, dependencies, and interfaces — belongs to Level 4 subject to Owner approval (§5.4.2). If later Level 3 work relocates or reframes result persistence, the component boundary may need revision. Mitigation: narrow, additive, reversible design; the Owner has confirmed the Outcome A conclusion and approved the boundary direction (2026-12-13); inventory recording remains gated on separate authorisation.

**Migration implications:** none — the slice is purely additive. No existing target, contract, schema, or record changes. The `adr` executable and all existing tests are unaffected.

## 13. Owner decisions — status table

Decision structure preserved: D1–D6 remain separate decisions; they are not bundled into one approval.

| Decision | Subject | Status (as of 2026-12-13) |
|---|---|---|
| **D1** | Model provider boundary (§5.1/§6.1) + governance route | **Accepted** — `adr_provider_adapter` is a distinct component whose concrete replaceable integration can be designed at Level 4 under the existing Level 3 architecture. Not reopened without a concrete contradiction in the primary sources (§5.4.1). |
| **D2** | Result-store boundary (Candidate C) + Level 3 sufficiency check | **Resolved — Outcome A confirmed; Candidate C approved (2026-12-13).** The limited Level 3 sufficiency assessment (§5.4.2) recorded **Outcome A — no Level 3 change necessary**; the Owner confirmed that conclusion (the committed Level 3 clarification, commit `c7666e0`, resolves the identified ambiguity; detailed design may proceed at Level 4) and approved Candidate C: the Result Store is a distinct architectural responsibility and boundary, separate from Task Repository and Task Management (§5.2 decision block). The approval covers the boundary direction only — it does not approve the proposal as a whole and authorises no implementation or contract drafting (D6 was subsequently authorised for drafting on 2026-12-13, limited to drafting — see the D6 row). |
| **D3** | Composition Root (§9) | **Accepted** — separate executable `adr_task_execution` as the initial Composition Root; existing `adr` executable unchanged; proposed scope and dependencies preserved; no additional composition infrastructure. |
| **D4** | Initial Task execution lifecycle (§8) | **Accepted** — operator-driven lifecycle: create in `Pending`; explicit operator transition to `InProgress` via Task Management; one synchronous invocation of one configured provider; persist the operation outcome and any available response/result; explicit operator decision on subsequent Task state. §5.2 fact distinctions preserved (instructed / sent / processed); no retries, automatic recovery, exactly-once guarantees, or additional lifecycle states. |
| **D5** | Scope exclusions (§11) | **Accepted** — first working agent limited to the proposed vertical slice; no scope expansion during corrective editing. |
| **D6** | Contract drafting authorisation | **Authorised for drafting (2026-12-13); contracts drafted and since approved.** The Owner authorised contract drafting for the two established components, limited to drafting. ADR-CONTRACT-004 (Model Provider Adapter) and ADR-CONTRACT-005 (Result Store) were drafted on 2026-12-13; identifiers allocated per the register (004, 005); both contracts advanced to **Approved** (Owner decisions, 2026-12-13). Implementation authorisation was a separate Owner decision, given for the provider-adapter slice (implemented 2026-12-13, commit `ca03eb3`); implementation of the result store, the composition executable, and scope expansion remain **not authorised**. No implementation authorisation is granted by these decisions. |

**Overall proposal approval:** **Approved by the Owner (2026-12-13)** — the proposal as a whole. Scope of the approval: no contract status change; no implementation authorisation (the ADR-STD-001 §6 contract lifecycles precede implementation; D6 was authorised for drafting on 2026-12-13, limited to drafting — both contracts since advanced to **Approved**, Owner decisions 2026-12-13); Q1, Q2 and Q4 resolved; Q3, Q5, Q6 remain open; inventory recording and protected-record updates require separate authorisation (§14). Implementation of the provider-adapter slice was separately authorised and completed (2026-12-13, commit `ca03eb3`); the rest of the slice remains gated.

**Still sought from the Owner:** confirmation of the unresolved questions below (Q1, Q2 and Q4 are resolved — see below).

**Unresolved questions (not decided by this proposal):**

- **Q1** — Which existing model provider the first slice integrates. This proposal deliberately assumes no particular provider (not OpenCode, not any specific model or vendor); the Owner names it. **Resolved (Owner, 2026-12-13):** STRATA is the selected initial backend for `adr_provider_adapter` (local server, OpenAI-compatible HTTP API); recorded after the implementation commit `ca03eb3` (first slice under Approved ADR-CONTRACT-004). The boundary remains provider-agnostic (ADR-CONTRACT-004 §3.2): a different provider is a different configuration of the same boundary.
- **Q2** — Final names of the two components and the executable. **Resolved (Owner, 2026-12-13):** `adr_provider_adapter`, `adr_result_store`, `adr_task_execution` — the proposed names are confirmed; recorded in `component-boundaries.md`.
- **Q3** — Whether the console path offers operator transition commands in the first slice, or transitions are performed outside the executable. **[open]**
- **Q4** — Association cardinality in the result-store contract. **Resolved (Owner, 2026-12-13, consistent with the approved Candidate C direction):** a Task may have multiple results; the store does not impose a one-to-one Task–Result relationship. Slice behaviour remains one result per invocation; the concrete retrieval and record-shape details remain contract-stage (D6 deferred).
- **Q5** — Durable mechanism for the result store (SQLite assumed for the slice — **[assumption]**, §5.2); confirmed at contract/Level 5 stage.
- **Q6** — Disposition of the empty `docs/architecture/contracts/` stub files (including `llm-provider.md`): this proposal neither adopts nor deletes them; cleanup is a separate Owner decision (no unrelated cleanup performed here).

**Assumptions stated for review:** durable storage for both Task state (SQLite — required by capability 6) and results; synchronous single-shot invocation; "one existing model provider" means a provider already available to the project, with no new provider development.

## 14. Exact protected records that would need updating after approval

Recorded here so the Owner sees the full blast radius. **None of these is modified by this proposal**; each update requires separate Owner authorisation, in the order below:

1. `docs/architecture/component-boundaries.md` — new rows/sections for the two proposed components and the composition executable (after boundary establishment is authorised); OQ-1 assembly-place resolution reflected in the Task Management section.
2. `docs/architecture/task-management-component-boundary.md` §12 — OQ-1 row: assembly-place condition resolved (after D3).
3. `docs/identifier-register.md` — contract identifiers allocated when the two contracts are drafted (D6 task; not by this proposal).
4. New contract documents under `docs/contracts/` — created by the D6 task (authorised 2026-12-13, limited to drafting; both contracts created as **Draft** — see §13 D6 row), entering the §6 lifecycle.
5. `docs/implementation/implementation-inventory.md` — after implementation (not before; maintenance rule 5: planned functionality is not marked implemented).
6. `docs/bookmarks.md` — checkpoint updates (local continuity file).

---

*Approved by the Project Owner (2026-12-13). This document implements nothing and changes no contract status.*
