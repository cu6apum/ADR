# Level 4 Design Proposal — `adr_task_management` Pre-Implementation Questions
**OQ-12 (realization) · OQ-3 (result types) · OQ-4 (clock) · OQ-6 (verification)**

> **Provenance:** saved locally at Owner instruction, 2026-12-12. Base snapshot: branch `review`, HEAD `9b9e350bea7f802fe01f78b09ac3d1e4720848a7`, clean tracked tree. This file is a standalone Strata proposal, not an `ARCH-PROPOSAL-NNN` record and not a committed project record; committing it requires explicit Owner authorisation. Advisory only — it constitutes no approval and changes no status.

**Status of this document:** standalone proposal for Project Owner review. Advisory only (ADR-STD-001 §10.1: "Recommendations, reviews, and verification reports from agents are advisory evidence. They do not constitute approval."). No repository file was created or modified in its preparation; no ARCH-PROPOSAL-008 was allocated.

**Epistemic labels used throughout:** **[ESTABLISHED]** = recorded decision/fact with source; **[RECOMMENDED]** = proposal requiring Owner decision; **[ASSUMPTION]** = working premise, flagged; **[UNRESOLVED]** = open, escalated not resolved.

**Sources re-read at HEAD** (not taken from the previous assessment): ADR-contract-003.md (full, 349 lines), interface-contract-standard.md (full), task-repository-contract.md (full), adr-level-4-detailed-design.md (§§3–5, 9–11), adr-level-3-implementation-architecture.md (§§6.2.4, 7.1, 8.2–8.3), component-boundaries.md (full), task-management-boundary-establishment-task.md (full), task-management-component-boundary.md / ARCH-PROPOSAL-007 (full), include-root-m1-task.md (full), implementation-inventory.md (§§7, 10, 11 — actual path `docs/implementation/`), CMakeLists.txt (full), CMakePresets.json, src/core/task.{hpp,cpp} (full), src/repo/task_repository.hpp (full), adapter headers, tests/ inventory, bookmarks.md (checkpoint 2026-12-12).

---

## 0. Mandatory contract-fidelity checks (derived before any test was proposed)

Expected behavior re-derived directly from approved C3. One correction to a prior artifact, one genuine interpretive point, one mandated-ordering note.

### F-1 — Same-state Transition **performs exactly one Repository write** [ESTABLISHED — and a correction]

- C3 §4.3 step 4 (line 134): "`transitionTo` returns `true` when the transition is permitted — **including a transition to the same state**, which is a successful no-op that leaves `modifiedAt` unchanged … **If `true`, persist the resulting Task through the Repository exactly once.**"
- Domain confirms the premise: `transitionTo` returns `true` for same-state without touching `modifiedAt` (`src/core/task.cpp:83–85`).
- Therefore: same-state Transition → result `Applied` → **exactly one `save` call** (writing the unchanged Task back), stored contents identical, `modifiedAt` unchanged. Consistent with §7.2 (line 228, "writes … exactly once" for a successful Transition) and §7.5 (line 242, "every application returns `Applied`").
- **Correction:** the previous assessment report (Strata readiness assessment, 2026-12-12) listed a test "same-state no-op + zero writes". **That was wrong** and is superseded here: the contract-faithful expectation is **one save call, zero state change**. The no-op applies to Task state and `modifiedAt`, not to the write count.

### F-2 — Invalid `proposedNextStatus`: contract mandates **before any write**, not before any Repository access [ESTABLISHED]

- §5.1 (line 169): empty/whitespace-only **`id`** "is rejected **before any Repository access**" — for all three operations.
- §6.3 category 1 (line 209): invalid `id` **or** invalid `proposedNextStatus` — "Rejected **before any write**."
- §7.1 Transition bullet (line 223): "an invalid `proposedNextStatus` is rejected **before any write** … a Domain-check failure leaves stored state unchanged with no write having occurred."
- The asymmetric wording is real: for invalid `id`, zero Repository calls are mandated; for invalid `proposedNextStatus`, only zero **writes** are mandated. A test asserting **zero total Repository calls** for invalid `proposedNextStatus` would have **no contract basis** (STD-001 §5, line 206: expectations must not rely on assumptions absent from the contract).
- Design consequence [RECOMMENDED]: the implementation validates `proposedNextStatus` **early** (before any Repository access) — this satisfies both mandates and avoids a pointless read. Contract tests then assert: throws `std::invalid_argument`, **zero writes**, stored state unchanged. The zero-**read** property is **design-derived**, testable as such, but must be labeled design-level, not contract-level.

### F-3 — Narrow interpretive point: missing Task **+** invalid `proposedNextStatus` [UNRESOLVED — reported, not silently resolved]

Two clauses pull in different directions for this one combination (valid `id`, no stored Task, invalid `proposedNextStatus`):

- §4.3 Precondition (line 142): "`id` is valid (§5.1); **`proposedNextStatus` is a valid `TaskStatus`**. The existence of the Task is **not** a precondition — its absence yields the not-found result." → Reading **A**: input validity is a precondition; a violated precondition is rejected (§6.3 cat. 1) → **throws `std::invalid_argument`**, regardless of Task existence.
- §4.3 Behavior step 2 (line 132): "If no Task has that `id`, return the not-found outcome." → Reading **B**: if the validity check is placed after the read, step 2 fires first → returns **`NotFound`**.

Reading A is the better-supported reading — the contract's explicit sentence ("existence is **not** a precondition") exists precisely to distinguish input validity (precondition → error) from existence (normal result), and §6.3 names category 1 "violated preconditions … rejected." Reading B requires treating a documented precondition as checkable only mid-behavior. However, the contract never states the check **ordering** for `proposedNextStatus` (it does for `id`, §5.1), and the two readings differ observably (exception vs normal result) — interoperability-relevant under STD-001 §8 (lines 248–252: ambiguity "MUST be resolved before implementation"; participants "MUST NOT independently choose semantics").

**This proposal does not resolve it silently.** [RECOMMENDED] Resolution: record Reading A (validate all inputs before any Repository access; invalid `proposedNextStatus` throws regardless of Task existence) in the design record, **with explicit Owner confirmation** — one sentence eliminates the ambiguity before implementation.

### F-4 — Create ordering: validation necessarily precedes the existence-check read [ESTABLISHED, design note]

§4.1 Behavior (line 104) narrates "Read … Otherwise, constructs … and persists," while §5.1 (line 169) and §7.1 Create bullet (line 221) mandate invalid `id`/`description` "rejected **before any Repository access**." Not a conflict — §4.1 narrates the valid-input path; the MUST-level clauses govern invalid input. Design consequence: `Create` **constructs the Task through the Domain first** (construction is the Domain's own validation path and throws `std::invalid_argument`, `task.cpp:33–42`), then performs the existence check, then saves. For valid inputs this is observationally identical to the §4.1 sequence; for invalid inputs it is the only conforming order. The discarded-Task-on-Conflict case has no observable effect (no Repository access yet at throw time; on Conflict the constructed copy is dropped unsaved).

### F-5 — Write/read accounting per outcome (the table tests must encode) [ESTABLISHED]

| Operation / outcome | `get` reads | `save` writes | Source |
|---|---|---|---|
| Create → Created | 1 (existence check) | **1** | §4.1:104, §7.2:228 |
| Create → Conflict | 1 | **0** | §4.1:102 ("record left unchanged"), §6.1:193 |
| Create → invalid input (cat. 1) | **0** | 0 | §5.1:169, §7.1:221 |
| Get → Found | 1 | 0 | §4.2:118 |
| Get → NotFound | 1 | 0 | §4.2:116, §7.1:222 (non-mutating) |
| Get → invalid id | **0** | 0 | §5.1:169 |
| Transition → Applied | 1 | **1** | §4.3:131–134, §7.2:228 |
| Transition → Applied (same-state) | 1 | **1** (state unchanged) | §4.3:134, F-1 |
| Transition → NotPermitted | 1 | **0** | §4.3:134, §7.1:223 |
| Transition → NotFound | 1 | **0** | §4.3:132, §7.1:223 |
| Transition → invalid id | **0** | 0 | §5.1:169 |
| Transition → invalid `proposedNextStatus` | contract-unspecified (design: 0) | **0** | §6.3:209, §7.1:223, F-2/F-3 |
| Any → StorageError from read | 1 (attempted) | 0 | §7.1:221, 223 |
| Any → StorageError from write | 1 | 1 (attempted, failed) | §7.1:221, 223 |

Exception-safety claims in tests stay phase-qualified per §7.1 (lines 217–224): strong **for failures before and during the Repository write**; out-of-taxonomy exceptions after a committed write (e.g. `bad_alloc` constructing the returned copy) are **not covered** and must not be asserted away.

**No inconsistency found between the assignment's fidelity list and the approved contract** — items 1, 2, 3, 5, 6, 7 of the assignment are confirmed against C3; item 4's "do not claim zero total Repository calls" is confirmed as contract-correct (F-2), with F-3 reported as the one genuine interpretive point.

---

## 1. OQ-12 — Component realization

### Current status [ESTABLISHED]

- **Open.** ARCH-PROPOSAL-007 §12 (line 358): "Does Task Management require compiled code, or is a header-only realization acceptable? … Until answered, D cannot be claimed as the sole option."
- The boundary itself is **not** open: established 2026-12-10, identity `adr::app::TaskManagement` confirmed by Owner verdict 2026-12-11, dependency set `adr_core` + `adr_repo_api` (internal, non-consumer-facing), no adapters (`component-boundaries.md:53–62`; boundary task §9.2:166–171). What is open is the **Group-2 implementation form**: target type, translation unit, header/source location — explicitly **not recorded** (`component-boundaries.md:64–67`; ARCH-PROPOSAL-007 §6:237–247).
- The CMake expression of the Repository dependency is recorded as **provisional**: `PRIVATE (LINK_ONLY)` "is the correct form **for a STATIC target** … if OQ-12 resolves in favour of a header-only (INTERFACE) realization, the dependency takes a different form" (`component-boundaries.md:76–87`).
- Recorded gate: "blocks claiming D as the sole option" (boundary task §8:145); bookmarks:34 lists it among the implementation gates.

### The invariant any realization must preserve [ESTABLISHED]

`component-boundaries.md:180` (Invariants): "A consumer of `adr_task_management` does **not** receive the Repository (`adr_repo_api`) as a compile or interface dependency through it. A link-only dependency … may remain … that does not grant compile-time access to repository headers." Plus `:88–93`: preservation "must be demonstrated for the selected mechanism after the target is created."

### Actual graph and exposure evidence [ESTABLISHED]

Current `CMakeLists.txt` (8 targets, 9 edges per `component-boundaries.md:159`): `adr_core` STATIC exporting `PUBLIC ${src}/core` (lines 16–22); `adr_repo_api` INTERFACE exporting `INTERFACE ${src}/repo`, INTERFACE-linking `adr_core` (lines 31–35); adapters link `adr_repo_api` PUBLIC (lines 42, 52–53); `adr` links only `adr_core` (line 59). Note: ARCH-PROPOSAL-007 §8.2 (line 277) claims `adr_core` exports `${src}` and thereby exposes repo headers — **stale after M1**; the current root is `${src}/core` only (`CMakeLists.txt:19–21`; M1 task §2:46–49). The leakage analysis below uses the current graph; the conclusion is unchanged.

**M1 negative check — run on exactly the candidate STATIC configuration** (`include-root-m1-task.md` §6.4:129–143 probe definition: STATIC component, PUBLIC core, PRIVATE repo_api; consumer links component + core only):
- component's own translation unit **can** include `task_repository.hpp` (exit 0);
- consumer **cannot** — `fatal error: 'task_repository.hpp' file not found` (exit 1) (§9.2:194–197).

### Alternatives

**Option S — compiled STATIC** `adr_task_management`:
- `PUBLIC adr_core` (the public API returns `Task` by value and takes `TaskStatus` — C3 §4.4, §13:336 — so consumers need the complete Domain type at compile time; Domain headers are *not* the Repository, so this does not touch the invariant).
- `PRIVATE (LINK_ONLY) adr_repo_api` — the recorded provisional expression; include usage requirements do **not** propagate to consumers (M1-verified, above). Link-level nuance is already encoded in the invariant: a link-only reference may remain (`component-boundaries.md:124–128`).
- Public header `src/app/task_management.hpp` **forward-declares** `namespace adr::repo { class TaskRepository; }` — sufficient for the A1 constructor signature (non-owning `TaskRepository&`, `component-boundaries.md:95–99`); the complete type is needed only in the translation unit, which includes `task_repository.hpp` through the PRIVATE edge.
- Trade-offs: one TU to compile and maintain; no header-only convenience; the link-level residue (recorded, invariant-compliant).

**Option H — header-only INTERFACE**:
- To implement the contract's operations, every operation must be an inline definition; calling `repo_.get()/save()` requires the **complete** `TaskRepository` type; therefore the public header must include `task_repository.hpp`; therefore every consumer must receive the `${src}/repo` include root — either from the component's own export or from an INTERFACE link to `adr_repo_api`. An INTERFACE library has **no mechanism to hide usage requirements from its consumers** — that is what "interface" means. Both routes hand consumers compile-time access to the Repository **through** Task Management: a direct violation of the invariant (`component-boundaries.md:88–93, 180`).
- The only escape hatches (templating on the repository type; pimpl-in-header) are speculative machinery — forbidden by Level 4 §4.4 (line 150: "avoid speculative abstractions, unnecessary generalization") and disproportionate under §4.6.
- Trade-offs: none gained here; the boundary record itself anticipated this: "a plain INTERFACE dependency propagates its usage requirements … and could therefore violate the invariant; the INTERFACE label alone guarantees nothing" (`component-boundaries.md:80–83`). This proposal's analysis upgrades that caution to a concrete propagation argument.

### Recommendation [RECOMMENDED — Owner decides]

**Option S (STATIC)**, with the wiring `PUBLIC adr_core` + `PRIVATE (LINK_ONLY) adr_repo_api` and a forward-declaring public header. Rationale: it is the only option of the two that can satisfy the recorded invariant with current CMake mechanics; its mechanism already has direct experimental evidence (M1 §9.2); it keeps the option-D boundary exactly as recorded, converting the provisional expression into the final one without reopening anything. Option H should be recorded as **rejected on invariant grounds**, not on preference — which is also what closes OQ-12's governance consequence (option B's feasibility question, ARCH-PROPOSAL-007 §4 B:137, §5:174): once H is rejected for Task Management, the "B remains open" caveat loses its subject for this component.

**Honest limits of the enforcement** (must be recorded, not overstated): STATIC+PRIVATE delivers declared-graph + compile-isolation enforcement, per STD-001 §2:48 (privacy "determined by architectural component boundaries and declared dependencies, not merely by file names…"). It does **not** deliver mechanical impossibility: a target may explicitly link `adr_repo_api` or an adapter (the composition/wiring role — residual gap 1, `component-boundaries.md:129–132`, assembly place deferred per OQ-1), and adapter-to-adapter header isolation remains consciously deferred (`:133–136`; M1 §9.3:200–202).

---

## 2. OQ-3 — Concrete result types

### Current status [ESTABLISHED]

- **Open**, gated "before implementation" (boundary task §8:141; ARCH-PROPOSAL-007 §12:349: "Must be fixed before implementation; Level 4 §3.2 requires concrete interface definitions").
- C3 §4.4 (lines 150–157): the observable result vocabulary is **binding** — `Create`: Created/Conflict; `Get`: Found/NotFound; `Transition`: Applied/NotPermitted/NotFound — but "The exact C++ type of each result is **provisional** and deferred to Level 4."
- Payload requirements [ESTABLISHED]: Created carries the created `Task` copy; Conflict carries the **existing** `Task` copy (§4.1:101–102, §4.4:153); Found carries a copy (§4.2:115); Applied carries the updated copy (§4.3:136); **NotPermitted carries `currentStatus` and `proposedNextStatus`** (§4.3:138); NotFound and NotPermitted carry no Task (§4.4:155, §13:336 — after the 2026-12-12 fix). Inputs are taken **by value** (§13:336). Returned Tasks are independent copies (§13:337).

### Design constraint

STD-001 §8 (lines 248–252) forbids the implementer from choosing the types unilaterally: the result type **is** the observable interface shape. This proposal proposes; the Owner decides.

### Alternatives

**Option RT-1 — one small outcome struct per operation** (recommended shape below):

```cpp
// src/app/task_management.hpp  (proposed — naming is an implementation detail)
#pragma once
#include "task.hpp"                       // adr::core::Task, TaskStatus (adr_core PUBLIC root)
#include <optional>
#include <string>

namespace adr::repo { class TaskRepository; }   // fwd-decl only — no repo include in public header

namespace adr::app {

struct CreateResult {
    enum class Kind { Created, Conflict };       // §6.1:192–193
    Kind kind;
    core::Task task;                             // copy — both kinds carry a Task (§4.4:153)
};

struct GetResult {
    enum class Kind { Found, NotFound };         // §6.1:194–195
    Kind kind;
    std::optional<core::Task> task;              // present iff Found (§4.4:154)
};

struct TransitionResult {
    enum class Kind { Applied, NotPermitted, NotFound };   // §6.1:196–197
    Kind kind;
    std::optional<core::Task> task;              // present iff Applied (§4.3:136)
    core::TaskStatus currentStatus{core::TaskStatus::Pending};       // meaningful iff NotPermitted (§4.3:138)
    core::TaskStatus proposedNextStatus{core::TaskStatus::Pending};  // meaningful iff NotPermitted
};

class TaskManagement {
public:
    explicit TaskManagement(repo::TaskRepository& repository);   // A1 injection, non-owning
    CreateResult       Create(std::string id, std::string description);
    GetResult          Get(std::string id);
    TransitionResult   Transition(std::string id, core::TaskStatus proposedNextStatus);
    // No other public members — §2.3:63–64 (no raw save), §5.2:173–176, §13:336 (no Task input).
};

} // namespace adr::app
```

- Every outcome of §4.4/§6.1 is preserved with its exact payload semantics; `Kind` names mirror the contract vocabulary verbatim so contract tests map 1:1 to §6.1.
- Fields outside the active kind are default-constructed and documented "meaningful iff <kind>" — the discipline a Tier 2 internal interface can carry without variant machinery.
- No new abstraction, no registry, no visitor — Level 4 §4.4:150 and §4.6:165–169 satisfied; STD-001 §3:67 (Tier 2 proportionality).

**Option RT-2 — `std::variant` payload types** (e.g. `variant<CreatedPayload, ConflictPayload>`): type-safe (wrong-payload reads impossible), but roughly doubles the type count (6+ small structs) for a three-operation internal interface. Proportionality says no; recorded as the safer-but-heavier alternative.

**Option RT-3 — `std::expected`-style success/error**: **rejected on contract grounds** — NotFound/NotPermitted/Conflict are normal results, "never errors" (§6:184, §6.1:199); an expected-style dichotomy would misrepresent the contract's three-dimensional structure (§6:182–186: results vs causes vs error categories). Also not in C++20.

**Option RT-4 — one unified result type for all operations**: rejected — conflates three per-operation vocabularies (§6.1 is per-operation: "Every operation returns exactly one of the following"), invites kind-mismatch defects, and buys nothing.

**Option RT-5 — exceptions for normal outcomes**: rejected — directly contradicts §6.1 (results are normal outcomes; `NotPermitted` "is never surfaced as an exception", §6.1:199) and §6.3:213.

### Related design point — input validation mechanism [RECOMMENDED]

- **Invalid id/description:** `Create` validates through the Domain's own construction path (throws `std::invalid_argument`, `task.cpp:22–28, 33–42`) — single source of truth, zero duplication, and satisfies F-4's validate-before-access ordering.
- **Valid `id` for Get/Transition:** the Domain exposes **no** id-validity predicate (`validateIdentity`/`isBlank` are in an anonymous namespace, `task.cpp:10–29`). Two options: **(i)** a small TM-local predicate mirroring the Domain rule (non-empty, not all-whitespace, `std::isspace` on `unsigned char` — `task.cpp:12–17`), with contract tests pinning the boundary behaviour (empty, whitespace-only, valid) — no `adr_core` change; or **(ii)** an additive Domain helper in `adr_core` (single source of truth) — **changes `adr_core`**, requires Owner authorisation, and re-runs domain tests. **Recommend (i)** for the first increment (proportionality; the rule is 3 lines and test-pinned); record (ii) as the cleaner long-term option if the validity rule ever changes.
- **Invalid `proposedNextStatus`:** use the Domain's existing mechanism — `statusName(static_cast<TaskStatus>(v)) == "Unknown"` (`task.hpp:22–33`; the same check `reconstitute` uses, `task.cpp:69`). No `adr_core` change.

---

## 3. OQ-4 — Clock injection

### Current status [ESTABLISHED]

- **Open.** ARCH-PROPOSAL-007 §12:350; C3 §7.3 (line 232) defers the mechanism to Level 4 "to be resolved within the determinism requirement of this section **without weakening it**."
- K1 recorded as a **candidate, not a decision**: "K1 (explicit clock injection into Domain operations) remains a candidate, not an accepted decision (Owner verdict 2026-12-11); **to be revisited after the boundary review completes**" (boundary task §9.4:187). The boundary review completed with the C3 approval (2026-12-12, bookmarks:33) — **this pass is that revisitation.**

### Current timestamp behaviour (code evidence) [ESTABLISHED]

| Point | Behaviour | Source |
|---|---|---|
| Primary constructor | `createdAt_ = Clock::now(); modifiedAt_ = createdAt_;` — **exact equality** | `task.cpp:39–40` |
| Explicit-timestamp constructor | validates `modifiedAt >= createdAt`, throws otherwise; status = Pending | `task.cpp:44–59` |
| `transitionTo` same-state | returns `true`, **`modifiedAt` untouched** | `task.cpp:83–85` |
| `transitionTo` applied | `modifiedAt_ = std::max(modifiedAt_, Clock::now())` — monotonic, **not strictly advancing** | `task.cpp:96` |
| `reconstitute` | restores exact stored timestamps | `task.cpp:61–78` |

The only clock sources in the Domain are the two `Clock::now()` calls (`task.cpp:39, 96`); `Task::Clock` is a hard-wired alias for `std::chrono::system_clock` (`task.hpp:86`).

### What determinism actually requires — the decisive analysis

C3 §7.3's binding clause: "any observable behavior that would depend on those values must be controllable, testable, and reproducible under a controlled or injected clock." The question is: **which contract-guaranteed observable behaviours depend on clock *values*?** Enumerating every time-related guarantee in C3:

| Contract guarantee | Type | Testable without injection? |
|---|---|---|
| `Created`: `createdAt`/`modifiedAt` "set by the Domain" (§4.1:101) | constructor sets them **equal** | exact equality — deterministic |
| Same-state no-op: "`modifiedAt` unchanged" (§4.3:134) | exact preservation | exact equality — deterministic |
| Applied: "Domain-managed `modifiedAt`" (§4.3:136) + §7.3 "Domain guarantees `modifiedAt >= createdAt` and does not let `modifiedAt` move backwards" | **relational** | inequality — deterministic |
| `modifiedAt >= createdAt` invariant (§7.3:232) | relational | deterministic |
| Timestamp round-trip through Repository | C1's guarantee, already runtime-tested (C1 §9, shared contract) | yes (not TM's burden) |

**No contract-guaranteed behaviour depends on uncontrolled clock values.** Strict advancement on an applied transition is *not* a contract guarantee — `max(old, now)` may legitimately keep the old value when the clock has not advanced (`task.cpp:96`) — so nothing is lost by not being able to assert it. Exact timestamp values are never guaranteed to any consumer. The wall-clock dependency itself is **explicitly defined by the contract** (§7.3 exists precisely to state it), which is the condition STD-001 §3.5:153 sets ("unless the contract explicitly defines these dependencies and their effects on behavior").

### Alternatives

**Option K0 — no mechanism; Domain as-is** [RECOMMENDED]:
- Verification uses equality and relational assertions only (table above). The suite is run-to-run reproducible; no test outcome depends on wall-clock values.
- §7.3 interpretation (the decision the Owner is asked to confirm): the clause is satisfied **vacuously-but-strongly** — no guaranteed behaviour requires clock control to verify; the dependency is contract-defined; behaviour is testable and reproducible.
- Changes: **nothing.** No `adr_core` change, no boundary change, no new authorisation beyond the TM task itself.

**Option K1 — explicit clock injection into Domain operations** (the recorded candidate):
- Additive overloads only: a time-source parameter for `Task` construction and for `transitionTo`; existing call sites and behaviour unchanged; existing domain tests unchanged.
- **Changes `adr_core`** — an implemented, tested component outside C3's scope. Per project discipline this requires explicit Owner authorisation (the candidate status is recorded precisely for this, boundary task §9.4:187) and a domain-test re-run.
- Gains: value-level determinism (exact expected timestamps), strict-advancement tests, reproducibility of stored timestamp values.
- Does not change any contract or boundary: C3 §3 delegates the state model to the Domain; an additive overload preserves every existing observable behaviour; C1's references to `Task` are unaffected. Within Level 4 authority (L4 §5:197 — design decisions inside established boundaries; not I/O, so `adr_core`'s "No I/O" responsibility, `component-boundaries.md:16`, is untouched).

**Option K2 — TM-level clock injection**: infeasible. C3 §7.3:232: "Task Management fabricates no timestamps"; TM cannot stamp or supply time to `transitionTo` without Domain support — which collapses it into K1.

**Option K3 — global test hook in the Domain** (mutable clock function pointer): rejected — global state, worse encapsulation, and still an `adr_core` change; strictly dominated by K1.

### Recommendation [RECOMMENDED — Owner decides]

**K0 for the first implementation increment**, with the §7.3 interpretation recorded explicitly in the design record, and **K1 recorded as a deferred additive option**: if future contract work ever needs value-level timestamp guarantees, K1 can be added later without reworking any K0-era test (additive overloads invalidate nothing). This is the proportionate choice (L4 §4.6), it touches no established component, and it unblocks the increment immediately. The Owner is asked to **confirm the K0 interpretation of §7.3** or to authorise K1 now; either answer closes OQ-4.

---

## 4. OQ-6 — Verification design

### Current status [ESTABLISHED]

- **Open**, gated "before implementation" (boundary task §8:143). C3 §10 (line 288): the verification methods are identified but "the detailed guarantee-to-method mapping and verification design remain open (OQ-6)." Level 4 §3.7 (lines 94–106) is exactly this deliverable.
- **Nothing exists for TM**: no target, no source, no test (inventory §10:393–394 "Not implemented"; `component-boundaries.md:20`). What exists is the **pattern**: `tests/repository_contract.hpp` (226 lines — check/failure counters at :24–32, per-run delta accounting at :90, :223) and the strict-flag CTest setup.

### Governing verification rules [ESTABLISHED]

- Expectations derive from the **contract**, not the implementation; observable behaviour only (STD-001 §5:200–202, §1:18).
- Fixtures must not rely on implementation-specific assumptions absent from the contract (STD-001 §5:206) — this is what forbids the zero-read assertion for invalid `proposedNextStatus` at contract level (F-2).
- A component must not be accepted solely on its own implementation-specific tests passing (STD-001 §5:208; §10.1:301 — the implementation author is not the sole acceptor) → an **independent verification step** is part of the plan.
- C3 §10:288: "The same contract test suite should be executable against any implementation of this boundary" — one TM implementation exists; the harness pattern keeps the door open without speculative machinery.

### Design — two evidence levels

**Level A — unit/contract level** (single process; new executable `adr_task_management_tests`, CTest-registered like the existing three):

*Test doubles (new, test-local — no production change):*
1. **Counting/fault repository** implementing `adr::repo::TaskRepository`: counts `get`/`save`/`remove` **separately** (F-5 table), records every saved Task, and can be armed to throw `StorageError` on `get` or on `save`. This is the instrument for every write-count, zero-write, and failure-path expectation.
2. **Real `InMemoryTaskRepository`** for one end-to-end smoke (Create → Transition → Get round-trip through a real adapter), proving the fake is not the only substrate.

*Test cases (each cites its contract source):*

| # | Case | Expectations (contract-derived) |
|---|---|---|
| T1 | **Transition matrix** — all 36 (from, to) pairs over the 6 statuses, through TM | Oracle = the Domain entity's own `transitionTo` (§4.3:133 "single source of truth"; §10:292 sanctions verification "to match the Domain entity's own `transitionTo`"). Allowed → `Applied`, **1 save**, stored == returned; same-state → `Applied`, **1 save** (F-1), `modifiedAt` **exactly** unchanged, stored contents identical; forbidden → `NotPermitted`, **0 saves**, payload carries (`currentStatus`, `proposedNextStatus`) (§4.3:138), stored unchanged |
| T2 | **Write-count discipline** — every outcome of F-5 | Reads and writes asserted **separately**; zero-write outcomes: Conflict, NotPermitted, NotFound, all cat.-1 rejections |
| T3 | **Create** | Created → 1 save, Task `Pending`, `createdAt == modifiedAt` (exact, `task.cpp:39–40`); Conflict → 0 saves, existing record identical in **all** fields (§4.1:102; C1 full-replace semantics make this observable), result carries the existing copy |
| T4 | **Get copy semantics** | Found → copy; mutate the returned copy (via `transitionTo` on it) → stored state unchanged on re-Get (§4.2:118, §13:337); NotFound → 0 writes |
| T5 | **Precondition rejection** | Empty/whitespace-only `id` on **each** operation → `std::invalid_argument` + **zero Repository access** (§5.1:169); invalid `description` on Create → same (§7.1:221); invalid `proposedNextStatus` (`static_cast<TaskStatus>(99)`) → `std::invalid_argument` + **zero writes** + stored unchanged (§6.3:209, §7.1:223); read count asserted only at design level (F-2/F-3) |
| T6 | **Error taxonomy** | Armed fake throws `StorageError` on `get` → propagates as `StorageError`, 0 writes, state unchanged; on `save` → propagates after **exactly one** save attempt — TM does not retry or re-save; category separation: `invalid_argument` ≠ `StorageError` ≠ normal result; `NotPermitted` never an exception; infrastructure failure never reported as `Applied` (§6.3:213) |
| T7 | **Exception-safety phase discipline** | Tests assert only §7.1's phase-qualified guarantees: before-write failures (validation, read failure) → no write, state unchanged; during-write → exactly one save attempt, exception propagates. **Recorded limit:** the state-preservation-on-save-failure property belongs to C1 (§6.2/§6.3) and is **source-verified only** (C1 §10.5:282–283; matrix row C14:306) — the fake demonstrates TM's behaviour, **not** the adapter's preservation; no test may claim the strong guarantee runtime-verified |
| T8 | **Determinism (K0)** | Only the equality/relational timestamp assertions of T1/T3; no wall-clock-value assertions anywhere; suite reproducible run-to-run |
| T9 | **Structural inspection items** (absence cannot be runtime-proved — "Inspect" per the C1 §11:289 legend) | TM public API exposes no `save`/`remove`/`reconstitute` path, no operation accepts a caller `Task` (§2.3:63–64, §5.2:173–176, §13:336); no advisory/recommendation/ranking surface (§5.2:177, §10:294); no multi-operation transaction surface (§7.7:257); no timeout/cancellation surface (§7.8:261). Method: header review + compile-time usage probes in the test TU |
| T10 | **Independence** | "A Task state change does not alter Stored Objects or interaction-thread state" (§10:298) is **vacuous at code level** (neither exists) → inspection item: TM's dependency set is `adr_core` + `adr_repo_api` only — covered by probe P1 |

**Level B — component-boundary / build probes** (integration evidence; one-shot, recorded in the implementation task report — permanent automation deliberately deferred, M1 §9.4:206):

| # | Probe | Pass criterion |
|---|---|---|
| P1 | `cmake --graphviz` after wiring, diffed against the declared graph (`component-boundaries.md:141–163`) | Edges `adr_task_management → adr_repo_api` (visibility per the OQ-12 decision) and `→ adr_core` present; **no** TM→adapter edge; existing 9 edges unchanged; owed per `:107–110, 157–163` |
| P2 | **Negative include probe on the real target**: consumer TU linking only `adr_task_management` (+ `adr_core`) attempts `#include "task_repository.hpp"` | Compile fails (`file not found`) — the M1 §9.2:194–197 pattern, on the actual target |
| P3 | **Positive probe**: consumer TU constructs `TaskManagement`, calls all three operations, handles all result kinds — with **no** repository header included | Compiles and links |
| P4 | **Link-level observation** (record only, not pass/fail): whether a link-only `adr_repo_api` reference remains in the consumer's link interface | Observation; the invariant does not forbid it (`component-boundaries.md:124–128, 180`) |

### What can be verified without changing existing components [ESTABLISHED — fact]

**Everything in Levels A and B.** No `adr_core` change (K0), no C1/adapter change, no existing-test change. New artefacts only: `src/app/task_management.{hpp,cpp}`, the test double + suite under `tests/`, one CMake target block, probe configurations (out-of-tree). The known unverifiables are **recorded, not concealed** (L4 §6:211 criterion 7): value-level timestamp determinism (K0 scope); runtime fault injection into a real adapter (C1 §10.5 stays open); concurrency (§7.4 out of scope); multi-operation transactions (§7.7 unspecified); permanent probe automation (deferred).

---

## 5. Required Owner decisions / authorisations

| # | Decision | Recommendation | Source of the gate |
|---|---|---|---|
| D1 | **OQ-12:** STATIC vs header-only | **STATIC** (only invariant-compatible option; M1 evidence) — record H as rejected on invariant grounds | ARCH-PROPOSAL-007:358; boundary task §8:145 |
| D2 | **OQ-3:** result-type shape (RT-1) + validation mechanism (TM-local id predicate (i)) | **RT-1 + (i)**; RT-2/(ii) recorded as alternatives | C3 §4.4:157; boundary task §8:141 |
| D3 | **OQ-4:** confirm the K0 interpretation of §7.3, or authorise K1 now | **K0**; K1 recorded as deferred additive option (requires `adr_core` authorisation if ever taken) | C3 §7.3:232; boundary task §9.4:187 |
| D4 | **F-3 interpretation:** record Reading A (invalid `proposedNextStatus` throws regardless of Task existence) | **Record Reading A** — STD-001 §8 requires resolution before implementation; one sentence | C3 §4.3:132 vs :142; STD-001:248–252 |
| D5 | **OQ-6:** approve the verification design; decide the record form (design-decision record per L4 §5:197; proposal-plus-task pattern per the ARCH-PROPOSAL-007 precedent; identifier from `docs/identifier-register.md` — next free `ARCH-PROPOSAL-NNN` is 008, but **no number is allocated by this document**) | **Approve as designed**; record form Owner chooses | C3 §10:288; boundary task §8:143 |
| D6 | **Authorisation** to (a) commit the design record, and (b) launch the narrowly scoped implementation task of §6 | Sequential: D1–D5 first, then authorise | project practice (STD-001 §10.1:303–305) |

No other decision is required. OQ-5 (ordering statement) needs no new decision — the events of 2026-12-10/12 executed the intended ordering; recording it can ride along in the design record. OQ-8 is fixed (identifier register + commit `9d38e5d`); OQ-11 was resolved by the 2026-12-12 Tier 2 decision (C3 §0:20).

---

## 6. Minimal implementation sequence and verification plan

**Sequence (dependency-driven; each step's deliverable and gate):**

0. **Owner decides D1–D5** → design record committed (D6a). *Gate: nothing before this.*
1. **Wiring + implementation task** (single narrow task, authorised under D6b):
   - CMake: `adr_task_management` STATIC per D1; `PUBLIC adr_core`, `PRIVATE (LINK_ONLY) adr_repo_api`; test target `adr_task_management_tests` under `BUILD_TESTING`.
   - `src/app/task_management.hpp`: forward-declared `TaskRepository`; result types per D2; `TaskManagement` class per RT-1.
   - `src/app/task_management.cpp`: internal order **Get → Create → Transition**; validate-first ordering (F-4); early input validation (F-2 design choice); `transitionTo` delegated to the Domain — no re-derived rules (§4.3:133); exactly-once write per §7.2.
   - *No* consumer wiring (assembly place deferred, OQ-1); *no* `adr_core` change (unless D3 authorises K1 — then as a separate, explicitly scoped addition).
2. **Contract test suite** per §4 Level A (T1–T10), built with the project's strict flag set (`-Wall -Wextra -Wpedantic -Wconversion -Wshadow`), out-of-tree per AGENTS.md; ctest green.
3. **Boundary probes P1–P4** executed and recorded in the task report (Level B).
4. **Independent verification** (STD-001 §5:208, §10.1:301): acceptance by a party other than the implementation author, against C3 §10 + this design.
5. **Record synchronisation** (protected records — each needs its own authorisation, listed here so it is not forgotten, **not** part of the implementation scope): `component-boundaries.md` TM row (type "open (OQ-12)" → decided form; declared edge → real, graphviz-verified), `implementation-inventory.md` §7/§10/§11.

**Out of scope for the increment (recorded, not deferred silently):** Composition Root / `adr`-executable wiring; Stored Object Storage (paused track); Orchestrator/execution-management design; adapter-to-adapter header isolation; query/delete/list surfaces (C3 §11:310–311); permanent probe automation (M1 §9.4); concurrency.

---

## 7. Architectural gaps requiring return to Level 3

**None.** Verified against the escalation triggers (L4 §8:233–244):

- The OQ-12 resolution stays **inside** option D: the target form is Group-2, explicitly reserved for Level 4 (`component-boundaries.md:64–67`; ARCH-PROPOSAL-007 §6:237–247). No boundary, dependency-set, or invariant change.
- OQ-3 types: C3 §4.4:157 defers them to Level 4 by its own text. No contract change.
- OQ-4: C3 §7.3:232 defers the mechanism to Level 4. K0 changes nothing; K1 is additive within `adr_core`'s established responsibility (no I/O introduced; `component-boundaries.md:16` untouched) — within L4 §5:197 authority.
- OQ-6: Level 4 §3.7:94–106 is precisely this deliverable's home.
- F-3: resolved by recorded interpretation (D4), not by architectural change.
- The TM-local id-predicate duplication (D2 option (i)) is a local design concern, test-pinned; option (ii) would be an additive `adr_core` change inside existing boundaries — either way, not Level 3.

**One conditional path to flag:** if the Owner were to choose **header-only (Option H) against the evidence in §1**, the propagation argument shows it collides with the recorded invariant (`component-boundaries.md:88–93, 180`). That would not be a Level 3 return but would require **reopening the boundary record** — a boundary-level decision with its own authorisation chain. This proposal's recommendation exists to make that path unnecessary.

---

## Summary for the Owner

| Question | Status | Recommendation | Owner action |
|---|---|---|---|
| OQ-12 realization | Open (ARCH-PROPOSAL-007:358) | **STATIC** + `PRIVATE (LINK_ONLY)` repo edge + forward-declaring public header; header-only rejected on invariant grounds | D1 |
| OQ-3 result types | Open, before-implementation (boundary task §8:141) | **RT-1** (three outcome structs, contract-named kinds) + TM-local id predicate + `statusName`-based status check | D2 |
| OQ-4 clock | Open; K1 candidate (boundary task §9.4:187) | **K0** — no mechanism; all contract-guaranteed timestamp behaviours are equality/relational and deterministically testable; K1 kept as deferred additive option | D3 |
| OQ-6 verification | Open, before-implementation (boundary task §8:143) | **Two-level design**: contract suite T1–T10 (counting/fault doubles; InMemory smoke) + boundary probes P1–P4; known unverifiables recorded | D5 |
| F-3 interpretive point | Reported, not resolved | **Record Reading A** (invalid `proposedNextStatus` → `invalid_argument` regardless of Task existence) | D4 |

With D1–D5 decided, the Owner can authorise a single narrowly scoped implementation task (§6 steps 1–4) with no further exploratory cycle. This document is advisory evidence only; it constitutes no approval and changes no status.