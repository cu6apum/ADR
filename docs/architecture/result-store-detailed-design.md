# Result Store — Detailed Design (Level 4)

**Status:** Draft for Owner Review
**Version:** 0.1
**Revision:** 3 (2026-12-13) — final corrective pass after independent STRATA review (CONDITIONAL PASS; three Minor findings): F1 §9.4 trigger-induced INSERT failure corrected to `SQLITE_CONSTRAINT` (19) with the any-unsuccessful-result-code → `ResultStoreError` mapping stated; F2 §5.7 index validation split into two conditions (at least one non-unique `task_id` index; no UNIQUE `task_id` index, explicit or auto-index); F3 §3.1 ReferenceLookup invariant wording corrected (excluded at external construction / guaranteed at birth by factories / post-return preservation is a usage convention, not full immutability). Revision 2 (2026-12-13) — corrective pass after Owner review: C1 internal controlled-clock test seam (§4.4, §3.2, §9); C2 explicit Outcome values with static_assert pinning (§3.1, §5.3); C3 schema validation on open of an existing database (§5.7); C4 reproducible trigger-injected write-failure scenario (§9.4); C5 canonical ResultReference parsing rules (§4.2, §6.3); C6 controlled ReferenceLookup construction (§3.1). Revision 1 (2026-12-13) — UQ-1 resolved by the Project Owner (Reading A — strict kind↔text validation at `store`); §4.3, §5.4, §8, §9.1, §9.7, §11, §12 updated accordingly. Revision 0 (2026-12-13) — initial design; UQ-1 fixed as an open question, no choice made.
**Date:** 13 December 2026
**Element:** `adr_result_store` (component boundary recorded in `docs/architecture/component-boundaries.md`, 2026-12-13)
**Governing contract:** ADR-CONTRACT-005 v0.1 — **Approved** (Project Owner, 2026-12-13)

---

## 1. Purpose and normative basis

This document is the Level 4 detailed design of the `adr_result_store`
element, prepared under the Owner authorisation of 2026-12-13. It realises
the externally observable interface fixed by ADR-CONTRACT-005 (C5) and the
internal design deferred to Level 4 by C5 §3.2, §3.3 and §11 (record
encoding, storage-mechanism integration, exact C++ spelling of the three
operations).

Normative basis, read from the repository at HEAD `639345e`:

- **ADR-CONTRACT-005** (`docs/contracts/ADR-contract-005.md`) — Approved,
  Tier 2, v0.1. The binding source for operations, invariants, error
  semantics, atomicity, durability and concurrency guarantees.
- **ADR-STD-001** (`docs/standards/interface-contract-standard.md`) —
  Approved, v1.0 (§3 error categories, §5 verification, §6 lifecycle).
- **Level 3** (`docs/architecture/adr-level-3-implementation-architecture.md`)
  — §6.3 (persistence of execution results in the deferred "persistence
  beyond the repository" category), §9.4 (explicit ownership of persisted
  result state at the boundary).
- **Level 4 methodology** (`docs/architecture/adr-level-4-detailed-design.md`)
  — design categories §3.1–§3.8, constraints §4, sufficiency criterion §6.
- **ARCH-PROPOSAL-008** (`docs/architecture/first-agent-execution-boundary.md`)
  — Approved; Candidate C approved as boundary direction (§5.2); decisions
  D1–D6 (§13); Q4 resolved (multiple results per Task); Q5 — SQLite
  confirmed by the Owner as the PRIVATE storage mechanism (2026-12-13).
  Note: the §13 Q5 row of the proposal still carries the "[assumption]"
  marker from before the Owner confirmation; that row is a historical
  record and is not modified by this design (out of scope here).

This document makes **no architectural decision**: the component boundary,
its dependencies and its contract are established. It decides only internal
construction details within the semantics C5 fixes, per Level 4 §3.1–§3.7
and the sufficiency criterion §6.

**Implementation status:** the `adr_result_store` target does not exist; no
implementation is authorised yet (C5 §11.1 — approval authorises
implementation against the contract but is not self-executing; a separate
explicit Owner authorisation is required). This document is design only.

## 2. Component identity and boundary (established — not redesigned here)

| Property | Value | Source |
|---|---|---|
| CMake target | `adr_result_store` | component-boundaries.md; Proposal 008 §5.2 |
| Type | STATIC | same |
| Namespace / public type | `adr::result` / `ResultStore` | C5 header; component-boundaries.md |
| Storage mechanism | SQLite, **PRIVATE** dependency | Owner decision (Q5, 2026-12-13); C5 §11 |
| Permitted dependencies | PRIVATE on the concrete storage mechanism only (`SQLite::SQLite3`, the CMake target already used by `adr_sqlite_repo`) | C5 §11; component-boundaries.md |
| Prohibited dependencies | `adr_core`, `adr_repo_api`, either repository adapter, Task Management, `adr_provider_adapter`, Executor | C5 §11; component-boundaries.md; task boundary |

Independence consequences carried through the whole design:

- The Task identifier is handled as an opaque **string value**. No Task
  type, no repository interface, and no Task-existence validation appears
  anywhere in this component (C5 §2.3, §3.1).
- The component **does not depend on `adr_sqlite_repo`**: that component is
  an independent boundary with its own PRIVATE SQLite integration. The two
  share a mechanism and coding conventions, not code or dependencies.
- No result record carries any Task-domain reference; the association is a
  stored string owned by this component (C5 §3.1).

## 3. Public interface design (C++ spelling deferred by C5 §3.2/§3.3)

C5 fixes the observable semantics of three operations and defers the exact
C++ spelling to Level 4. The spelling below stays inside the fixed
semantics and follows the established ADR interface patterns (RT-1 "one
result structure per operation", C3 §4.2 `Found`/`NotFound`, PImpl,
copy/move deletion — patterns of `ModelProviderAdapter`,
`TaskManagementService`, `SQLiteTaskRepository`).

### 3.1 Value types (public header `src/result/result_store.hpp`)

```cpp
namespace adr::result {

// Outcome vocabulary — names verbatim from C5 §3.2 / C4 §3.1.
// Values are EXPLICIT (C2 review fix): the underlying type and every
// enumerator value are fixed here; serialization and deserialization use
// these named values, never implicit sequential numbering (§5.3).
enum class Outcome : int {
    Succeeded = 0,
    ProviderError = 1,
    ProviderUnavailable = 2,
};
// Compile-time pin: any future renumbering breaks the build.
static_assert(static_cast<int>(Outcome::Succeeded) == 0);
static_assert(static_cast<int>(Outcome::ProviderError) == 1);
static_assert(static_cast<int>(Outcome::ProviderUnavailable) == 2);

// Store-assigned identifier of a persisted record (C5 §3.3, §3.4):
// opaque to the caller; assigned and interpreted by the component.
using ResultReference = std::string;

// Input to store(). Carries exactly the caller-supplied content of C5 §3.2
// minus the store-assigned fields: no reference, no creation timestamp
// (C5 §3.3 — the caller supplies neither).
struct ResultInput {
    std::string task_id;                          // as supplied by caller; not validated against any Task
    Outcome outcome;                              // one of the three kinds
    std::optional<std::string> response_text;     // kind↔text correspondence enforced at store (§4.3)
    std::optional<std::string> provider_identity; // recorded when known (C5 §3.2)
};

// A persisted record as retrieved (C5 §3.2): the stored content plus the
// store-assigned reference and creation timestamp.
struct StoredResult {
    ResultReference reference;
    std::string task_id;
    Outcome outcome;
    std::optional<std::string> response_text;
    std::optional<std::string> provider_identity;
    using Clock = std::chrono::system_clock;      // C5 §6.5: system clock, store-assigned
    Clock::time_point created_at;
};

// Outcome of getByReference() — the established C3 §4.2 struct shape
// (RT-1): NotFound is a normal, non-error outcome (C5 §3.3).
// Construction is controlled: the constructor is private and the two
// factories below are the only creation path. Exact semantics of the
// invariant   kind == Found  ⇔  result.has_value():
// incorrect combinations are excluded at external construction, and the
// factories guarantee that every object the component returns satisfies
// the invariant at birth. The fields are public, so a consumer may
// mutate its own copy afterwards — preservation of the invariant after
// return is a usage convention, not full type immutability (F3 review
// fix; the RT-1 shape is kept).
struct ReferenceLookup {
    enum class Kind { Found, NotFound };

    // The only creation path; both enforce the invariant at birth:
    static ReferenceLookup found(StoredResult result); // kind = Found; result set
    static ReferenceLookup notFound();                 // kind = NotFound; result empty

    Kind kind;                          // invariant: Found ⇔ result.has_value()
    std::optional<StoredResult> result; // present only when Found (C5 §4.2)

private:
    // Private parameterised constructor — callable only by the two
    // factories above. Being user-declared, it also blocks aggregate and
    // default construction: external code cannot create an instance —
    // only the factories can. This excludes incorrect combinations at
    // construction; it does not make the type immutable (F3).
    ReferenceLookup(Kind k, std::optional<StoredResult> r);
};

// Component-local error type for storage-mechanism failures (C5 §5.2).
// A NEW type: the Repository's StorageError is NOT reused — this component
// has no dependency on adr_repo_api, and StorageError belongs to the
// Repository domain (C5 §5.2).
class ResultStoreError : public std::runtime_error {
public:
    explicit ResultStoreError(std::string message);
};

} // namespace adr::result
```

Design notes:

- **Two record types, not one.** `ResultInput` and `StoredResult` make the
  C5 §3.3 rule structural: the caller cannot supply a reference or a
  timestamp, and a retrieved record always carries them. A single type with
  optional reference/timestamp would make "caller does not supply the
  reference" a convention instead of a type fact.
- **`ResultReference` is `std::string`.** C5 §3.4: opaque to the caller,
  assigned and interpreted by the component. A string keeps the SQLite
  row representation private, matches the established textual-identifier
  convention (Task ids are strings), and remains stable across restarts
  (§5.2). An integer spelling would leak the storage schema into the public
  boundary for no observable gain.
- **`StoredResult::Clock` aliases `std::chrono::system_clock` directly**,
  not `adr::core::Task::Clock` — the component must not depend on `adr_core`
  (C5 §11). The nanosecond-integer storage convention of the SQLite layer
  (§5.3) is a copied code pattern, not a dependency.
- **`ResultStoreError` derives from `std::runtime_error`.** It is part of
  the observable interface (callers must be able to catch it), so it lives
  in the public header. No error-kind enumeration is added: C5 §5.2 fixes
  one storage-failure category, and subdividing it would add observable
  surface the contract does not define.
- **`ReferenceLookup` construction is controlled (C6; wording corrected
  by F3).** The struct keeps the established RT-1 shape (`enum class Kind`
  + optional payload, as in `task_management.hpp`), but its constructor is
  private and the two static factories are the only creation path. Exact
  semantics: incorrect combinations (`Found`-without-result,
  `NotFound`-with-result) are excluded at external construction; the
  factories guarantee that every object the component returns satisfies
  the invariant at birth; because the fields are public, a consumer may
  subsequently mutate its own copy — preservation of the invariant after
  return is therefore a **usage convention, not full type immutability**.
  Contract tests verify the invariant in both directions on
  component-returned objects (§9.1). No variant, immutable wrapper, or
  other additional abstraction is introduced — two named factories only.

### 3.2 The `ResultStore` class

```cpp
namespace adr::result {

class ResultStore {
public:
    // Opens (creating if necessary) the SQLite database file at databasePath
    // and brings its schema to the component's current version.
    // - Empty or whitespace-only path: std::invalid_argument (category 1,
    //   the established construction-validation convention — pattern:
    //   ModelProviderAdapter).
    // - Any open/schema failure of the storage mechanism: ResultStoreError
    //   (category 2, C5 §5.2 "open ... failures").
    explicit ResultStore(std::string databasePath);
    ~ResultStore();

    // Copying and moving are deleted: the object owns a live SQLite
    // connection (pattern: SQLiteTaskRepository, ModelProviderAdapter).
    ResultStore(const ResultStore&) = delete;
    ResultStore& operator=(const ResultStore&) = delete;
    ResultStore(ResultStore&&) = delete;
    ResultStore& operator=(ResultStore&&) = delete;

    // C5 §3.3 store(record) → Stored(reference). Persists exactly one
    // record; on success returns the store-assigned reference. Failures
    // throw (§8); no partial record is ever reported as stored (C5 §6.2).
    [[nodiscard]] ResultReference store(const ResultInput& record);

    // C5 §3.3 getByTaskId(taskId) → results. Returns the records associated
    // with the given Task id at call time; an id with no stored results
    // yields an empty vector — a normal outcome, not an error (C5 §3.3).
    // Invalid Task id: std::invalid_argument before any access (C5 §4.1, §5.1).
    [[nodiscard]] std::vector<StoredResult> getByTaskId(const std::string& taskId);

    // C5 §3.3 getByReference(reference) → Found(result) | NotFound.
    // An unknown reference — including an empty or malformed one — is the
    // normal NotFound outcome; C5 §3.3 fixes no precondition for this
    // operation (C5 §4.1).
    [[nodiscard]] ReferenceLookup getByReference(const ResultReference& reference);

private:
    struct Impl;                    // PImpl: sqlite3* handle, clock source (§4.4), schema state — private to the .cpp
    std::unique_ptr<Impl> impl_;

    // Internal test seam for the controlled clock (C5 §6.5; §4.4) — NOT
    // part of the public API: consumers construct only via the public
    // constructor above; this overload is reachable solely from the
    // internal test factory declared in result_store_test_support.hpp.
    ResultStore(std::string databasePath, std::chrono::system_clock::time_point (*now)());
    friend std::unique_ptr<ResultStore> makeResultStoreForTest(
        std::string databasePath, std::chrono::system_clock::time_point (*now)());
};

} // namespace adr::result
```

### 3.3 Operation-to-contract mapping

| C5 operation | C++ spelling | Returns / throws | Contract anchor |
|---|---|---|---|
| `store(record) → Stored(reference)` | `ResultReference store(const ResultInput&)` | success: the reference; `std::invalid_argument`: invalid record (§8); `ResultStoreError`: storage failure | C5 §3.3, §4.1–§4.2, §5.1–§5.2, §6.2 |
| `getByTaskId(taskId) → results` | `std::vector<StoredResult> getByTaskId(const std::string&)` | success: associated records (possibly empty); `std::invalid_argument`: invalid Task id; `ResultStoreError`: storage failure | C5 §3.3, §4.1–§4.2, §5.1–§5.2 |
| `getByReference(reference) → Found(result) \| NotFound` | `ReferenceLookup getByReference(const ResultReference&)` | `Found`/`NotFound` are normal outcomes; `ResultStoreError`: storage failure | C5 §3.3, §4.2, §5.2 |

**Why `store` returns only the reference.** C5 §3.3 fixes the successful
return as "a result reference". Returning a full `StoredResult` (with
`created_at`) would add observable surface the contract does not specify; a
consumer that needs the stored record retrieves it by the returned
reference. The contract's postcondition ("retrievable by the returned
reference", C5 §4.2) is exactly this flow.

**Why no outcome structures for `store`/`getByTaskId`.** Failure is
reported by exceptions only (C5 §5), success has a single shape; an
outcome enum would be dead surface. `getByReference` keeps the
`Found`/`NotFound` structure because C5 §3.3 fixes it as a two-outcome
operation and `NotFound` is a normal outcome, not an error (C3 §4.2
pattern).

## 4. Stored record design

### 4.1 Record fields and immutability

A stored record (C5 §3.2, binding content):

| Field | Public type | Stored form (§5.3) | Mutability |
|---|---|---|---|
| result reference | `ResultReference` (string) | SQLite `INTEGER PRIMARY KEY AUTOINCREMENT`, rendered as decimal string | assigned once at persistence; never changes |
| Task identifier | `std::string` | `TEXT NOT NULL` | fixed at persistence (C5 §4.3 invariant 2); no operation modifies it |
| outcome kind | `Outcome` | `INTEGER NOT NULL` (0/1/2) | never changes |
| response text | `std::optional<std::string>` | `TEXT` (NULL when absent) | never changes; opaque content, never interpreted (C5 §2.3) |
| provider identity | `std::optional<std::string>` | `TEXT` (NULL when absent) | never changes |
| creation timestamp | `Clock::time_point` | `INTEGER NOT NULL` (epoch nanoseconds) | assigned by the store at persistence (C5 §6.5); never changes |

**Immutability is structural:** the operation set contains no update and no
delete (C5 §4.3 invariant 1, §9); the SQL layer issues only `INSERT` and
`SELECT` statements (§5, §6). There is no code path that can modify a
stored record.

### 4.2 Result reference assignment

- The reference is the SQLite `AUTOINCREMENT` rowid of the inserted record,
  rendered as a decimal string. `AUTOINCREMENT` guarantees the rowid is
  never reused by any later record, so uniqueness "among stored results"
  (C5 §3.3) holds for the lifetime of the database file, including across
  restarts.
- The component assigns and interprets the reference (C5 §3.4); the caller
  treats it as opaque. The decimal-string rendering is an encoding fact,
  not a contract guarantee: consumers must not parse or order by it.
- **Canonical representation (C5 review fix).** Every reference the
  component assigns is the decimal rendering of a positive SQLite rowid
  (≥ 1 under `AUTOINCREMENT`), and is therefore **canonical**: ASCII digits
  only, no leading zeros (first digit 1–9), no sign, no whitespace, no
  other characters — the form `[1-9][0-9]*`. The component only ever
  produces canonical references; parsing rules for supplied references are
  defined in §6.3 and yield `NotFound` for every non-canonical form.
- No reference is exposed before a successful `store` returns.

### 4.3 Outcome representation and the kind↔text correspondence — **resolved (Owner decision, Reading A — strict)**

C5 §4.1 makes "a well-formed outcome representation (§3.2)" a precondition
of `store` and `getByTaskId`, and C5 §3.2 states the correspondence:

- on `Succeeded` the response text is available and stored;
- a `ProviderError` record stores provider-supplied error detail text when
  the provider returned one, and may store none;
- a `ProviderUnavailable` record stores no response text.

The contract admitted two reasonable readings of what `store` must do with
a record whose kind and text presence disagree (e.g. `Succeeded` without
text, or `ProviderUnavailable` with text): strict validation (the
correspondence is part of well-formedness; inconsistent records are
rejected) versus lenient persistence (well-formedness guaranteed by the
`enum class` kind alone; the correspondence describes records arising from
real invocation outcomes). The ambiguity was fixed as an open question
(UQ-1) and **resolved by the Project Owner on 2026-12-13: Reading A —
strict validation.**

**Design rule (binding for the implementation):** `store` validates the
kind↔text correspondence as part of the §4.1 precondition:

- `Succeeded` **requires** response text present — a `Succeeded` record
  without text is rejected;
- `ProviderUnavailable` **requires** response text absent — a
  `ProviderUnavailable` record with text is rejected;
- `ProviderError` accepts response text present or absent (the contract
  explicitly allows both).

A rejected record is reported as `std::invalid_argument` **before any
persistence attempt** (C5 §5.1): no SQL is issued, nothing is stored.
`getByTaskId` applies the same Task-id validity rule (§6.2); the
kind↔text rule is a property of the record argument and applies to `store`.

Grounds recorded for the decision: C5 §4.1's precondition references §3.2
directly, and §5.1 establishes a rejection mechanism for invalid records —
under the strict reading both provisions have operative content. The rule
checks only structural presence/absence, never content, so it does not
touch the C5 §2.3 exclusion of content interpretation.

Scope note: in the first slice the rule is not reachable through
well-formed caller input — the only record producer is the composition
context building a `ResultInput` from a C4 `SubmitResult`, whose outcome
shape satisfies the correspondence (a `Succeeded` outcome always carries
response text; a `ProviderUnavailable` outcome never does). The rule is
still implemented and tested: it fixes the observable behaviour for
inconsistent caller-supplied input, which the lenient reading would have
left unpromised.

### 4.4 Timestamp semantics

- Assigned by the store at persistence time from `std::chrono::system_clock`
  (C5 §6.5 — the contract's explicit nondeterministic dependency).
- The caller supplies no timestamp; `ResultInput` has no such field (§3.1).
- Public representation: `Clock::time_point`. Storage: signed epoch
  nanoseconds as `INTEGER` — the established SQLite-layer convention of
  `SQLiteTaskRepository` (exact conversion, sub-nanosecond precision
  documented there as out of scope).
- **Controlled-clock test seam (C5 §6.5 requirement; C1 review fix).**
  C5 §6.5 states that observable behaviour depending on timestamp values
  "must be controllable, testable, and reproducible under a controlled
  clock in contract tests". The design therefore provides an **internal**
  seam — it is not a public API extension and does not change the contract:
  - `ResultStore::Impl` holds a clock source as a function pointer
    `std::chrono::system_clock::time_point (*)()`, defaulting to the system
    clock. Production construction (the public constructor) always uses the
    system clock; there is **no public clock configuration** and **no
    abstract clock framework** (a bare function pointer — the minimal seam).
  - A component-internal test-support header
    (`src/result/result_store_test_support.hpp`, linked only into test
    targets — not part of the component's public boundary) declares the
    factory `makeResultStoreForTest(databasePath, now)`, a friend of
    `ResultStore` (§3.2). The factory is defined in `result_store.cpp`,
    where `Impl` is complete; it constructs the store through the private
    constructor overload and installs the supplied clock source.
  - Contract tests use the seam to assert **exact controlled timestamp
    values**: a fixed clock yields an exact `created_at` on every stored
    record; a stepping clock (test-local state) yields exact increasing
    values across successive stores. Bounded-window assertions remain only
    for the production-clock path where the seam does not apply (the
    restart test, §9.3).
- No ordering guarantee across results is specified by C5 (§6.5); the
  retrieval order chosen in §6.2 is an implementation fact, not a promise.

### 4.5 Provider identity and response text

- Both are `std::optional<std::string>`, stored as given, returned as owned
  copies (C5 §3.4). The component never interprets, transforms, or
  validates their content (C5 §2.3).
- Absence is stored as SQL `NULL` and returned as `std::nullopt`. Per C5
  §3.2, absence of response text carries no sent/processed claim in either
  direction; the design adds no flag, comment field, or derived state that
  could be misread as such a claim.

## 5. SQLite persistence design (PRIVATE mechanism)

### 5.1 Mechanism integration and privacy

- SQLite is reached through the `SQLite::SQLite3` CMake target (the same
  PRIVATE mechanism dependency pattern as `adr_sqlite_repo`), linked
  **PRIVATE** to `adr_result_store` only. No SQLite type appears in any
  public header; the `sqlite3*` handle lives inside `ResultStore::Impl`
  (PImpl), owned by a RAII wrapper with the established cleanup pattern.
- The database file path is supplied at construction and is the component's
  only configuration. No additional settings, no environment variables.

### 5.2 Schema (minimal — one table, one index)

```sql
CREATE TABLE results (
  id              INTEGER PRIMARY KEY AUTOINCREMENT,  -- result reference source (§4.2)
  task_id         TEXT    NOT NULL,                   -- opaque caller-supplied id (C5 §3.1)
  outcome         INTEGER NOT NULL,                   -- 0=Succeeded, 1=ProviderError, 2=ProviderUnavailable
  response_text   TEXT,                               -- NULL when absent (C5 §3.2)
  provider_identity TEXT,                             -- NULL when not known (C5 §3.2)
  created_at_ns   INTEGER NOT NULL                    -- epoch nanoseconds (§4.4)
);
CREATE INDEX idx_results_task_id ON results (task_id);
PRAGMA user_version = 1;
```

Justification against the contract:

- **Uniqueness of the reference** (C5 §3.3): the `PRIMARY KEY` on `id`
  enforces it at the mechanism level; `AUTOINCREMENT` prevents reuse across
  restarts.
- **Cardinality** (C5 §3.1, Q4 resolved): `task_id` is **not** unique — a
  Task may have any number of results; no one-to-one constraint is imposed.
- **Association integrity** (C5 §4.3 invariant 2): `task_id NOT NULL`; no
  operation ever writes to an existing row (§5.4), so the association
  cannot change after persistence.
- **No foreign key to the tasks table.** The component must not depend on
  the Task repository or its schema (C5 §11); referential integrity of
  Task ids is explicitly the caller's responsibility (C5 §2.3, §3.1).
- **Index on `task_id`** serves `getByTaskId` (§6.2). No other index: no
  operation queries by outcome, timestamp, or provider identity, and adding
  speculative indexes would be unneeded surface (Level 4 §4.4).
- **No schema extensions, no metadata tables, no versioning beyond
  `user_version = 1`.** C5 §7 makes on-disk format and schema private and
  version-agnostic; a single-version schema for the first slice avoids a
  migration framework the contract does not require.

### 5.3 Column type mapping

| Column | SQLite type | Rationale |
|---|---|---|
| `id` | `INTEGER PRIMARY KEY AUTOINCREMENT` | rowid alias; monotonic, never reused |
| `task_id` | `TEXT NOT NULL` | opaque string; matches the `tasks.id TEXT` convention |
| `outcome` | `INTEGER NOT NULL` | three fixed kinds with **explicit** values (§3.1): `Succeeded = 0`, `ProviderError = 1`, `ProviderUnavailable = 2`. Serialization writes `static_cast<int>(outcome)`; deserialization uses an explicit switch naming each enumerator for 0/1/2 — never implicit sequential numbering. Read back validated against the known set (§8, category-5 guard) |
| `response_text` | `TEXT` (nullable) | opaque content; NULL = absent |
| `provider_identity` | `TEXT` (nullable) | NULL = not known |
| `created_at_ns` | `INTEGER NOT NULL` | signed epoch nanoseconds; the established exact-conversion convention |

Text columns are bound as UTF-8 strings. This is a private encoding fact;
C5 fixes no byte limits (§4.1, §6.6) and the design adds none — SQLite's
own limits are mechanism-internal, and a limit enforced by the mechanism
surfaces as a storage failure (`ResultStoreError`), never as an invented
precondition (ADR-STD-001 §3.3).

**Outcome value pinning (C2 review fix).** The mapping between the C++
enum and the stored integer is explicit at both ends:

- The enum declares its underlying type (`: int`) and every enumerator
  value explicitly (§3.1), pinned by `static_assert` — any renumbering
  breaks the build, so the stored values cannot drift silently.
- Serialization (`store`) writes the value of the named enumerator via
  `static_cast<int>`; deserialization (retrieval) maps each stored integer
  back through a switch that names the enumerator for 0, 1, and 2
  individually. No code path relies on declaration order or on
  `static_cast` round-trip assumptions beyond the pinned values.
- An integer outside {0, 1, 2} read back from storage is the category-5
  internal-defect case (§5.6): fail-fast, never fabricated into a record.

### 5.4 Write path — atomicity and durability

`store` executes **one `INSERT` statement** (no explicit transaction):

1. Validate the record in memory (§8 category 1): Task-id validity and the
   kind↔text correspondence (§4.3). Rejection happens **before** any SQL is
   issued — C5 §5.1 "before any persistence attempt".
2. Bind and execute the single `INSERT`. SQLite statement atomicity gives
   all-or-nothing per store operation (C5 §6.2): the statement either
   commits the complete row or leaves the database unchanged; no partial
   record can exist, and a failed statement reports no success.
3. On success, read `sqlite3_last_insert_rowid()` and render the reference
   (§4.2). The row is committed by the statement's implicit transaction
   before the call returns — "persisted outside transient process memory"
   (C5 §6.2) holds at return time under the mechanism's default durability
   settings (§5.5).

**No multi-operation transaction boundary exists** (C5 §6.2): each `store`
is one statement; retrievals are reads. This matches ADR-CONTRACT-001 §6.2
and ADR-CONTRACT-003 §7.7 precedent.

**Idempotency/retry (C5 §6.4):** `store` is not idempotent — every call
inserts a new row with a distinct reference; a repeated store of equivalent
content creates a second record. After a failed `store` (exception, no row
committed), a repeated call is a fresh attempt; the failed attempt left no
partial state, so it creates at most one record. No retry logic, limit, or
back-off is added (the contract specifies none).

### 5.5 Durability settings

- The design changes **no `PRAGMA` durability settings**: SQLite defaults
  apply (rollback journal, `synchronous = FULL`). This matches the
  `adr_sqlite_repo` convention (it sets no durability pragma either).
- The contract guarantee (C5 §6.2) is **application-restart durability**:
  content persisted outside transient process memory, retrievable by
  reference after restart, association intact. The defaults satisfy it with
  margin: a committed row is in the database file before `store` returns.
- Durability against power loss or storage destruction is **not** a
  contract promise (C5 §6.2 last sentence); the mechanism defaults happen to
  provide it, but this design records that as an implementation fact, not a
  guarantee. No setting is chosen to promise more than C5 states.

### 5.6 Failure behaviour of the mechanism

| Condition | Behaviour | Contract anchor |
|---|---|---|
| File cannot be opened (bad path, permissions) | `ResultStoreError` at construction | C5 §5.2 (open failures) |
| Existing file is not a valid SQLite database, or `user_version` ≠ 1 | `ResultStoreError` at construction (schema check); **no migration, no overwrite** — an incompatible file is refused, never modified | C5 §5.2; §7 (schema is private) |
| Existing file with `user_version` = 1 whose schema does not conform (§5.7) | `ResultStoreError` at construction; the file is **not repaired, not overwritten, not migrated** | C5 §5.2; §7 |
| File does not exist | created; schema initialised in one explicit transaction (`CREATE TABLE`, `CREATE INDEX`, `PRAGMA user_version = 1`, then `COMMIT` — the established migration pattern of `SQLiteTaskRepository`, including its original-error-preservation rule) | private mechanism detail |
| `INSERT` fails (e.g. read-only file, disk error) | `ResultStoreError`; no row committed; the call reports no success | C5 §5.2, §6.2 |
| `SELECT` fails (read error) | `ResultStoreError`; no half-read record returned; no state changed | C5 §6.9 |
| Read back a row with an unknown `outcome` value or wrong column type | internal defect (category 5): fail-fast — the stored state cannot be represented by the public types; throw `ResultStoreError` and do not fabricate a record. Such a row can only arise from external corruption, since the component writes only validated values | C5 §5.4; ADR-STD-001 §3.4 |
| `std::bad_alloc` or any exception outside the taxonomy | not covered by the design; behaviour beyond the exception escaping is unspecified (C5 §6.9) | C5 §6.9 |

A corrupted database is **never silently repaired or truncated**: repair
would be a deletion/archival-adjacent operation outside the contract's
operation set (C5 §8.3).

### 5.7 Schema validation on open (existing database — C3 review fix)

When the file exists and `PRAGMA user_version` reads 1, construction
performs a **minimal conformance check** of the existing schema before the
object becomes usable. The check confirms — and only confirms:

- **Table `results` exists** (`PRAGMA table_info(results)` returns rows).
- **Required columns, names, declared types, nullability:**
  - `id` — `INTEGER`, primary key (`table_info` pk flag set; the rowid
    alias — `notnull` is not required, matching SQLite semantics for
    `INTEGER PRIMARY KEY`);
  - `task_id` — `TEXT NOT NULL`;
  - `outcome` — `INTEGER NOT NULL`;
  - `response_text` — `TEXT`, nullable;
  - `provider_identity` — `TEXT`, nullable;
  - `created_at_ns` — `INTEGER NOT NULL`.
- **Primary key:** `id` is the table's primary key (single pk column).
- **Indexes on `task_id` (F2 review fix — two conditions):**
  - **at least one non-unique index over `task_id` exists** — enumerated
    via `PRAGMA index_list(results)` / `PRAGMA index_info(...)`. The
    component's own schema creates exactly this (`idx_results_task_id`,
    §5.2), so the legitimate schema satisfies the condition;
  - **no UNIQUE index over `task_id` exists** — any index whose
    `index_list` `unique` flag is set and which covers `task_id` fails
    the check, regardless of how it was created: an explicit
    `CREATE UNIQUE INDEX`, or the auto-index SQLite creates for an inline
    `UNIQUE` column/table constraint (auto-indexes appear in
    `index_list` like any other index). A unique index would contradict
    the multiple-results-per-Task cardinality (C5 §3.1) by rejecting the
    second result for a Task at the mechanism level.

  Both conditions are evaluated with the SQLite metadata mechanisms
  (`PRAGMA index_list` / `index_info`) — no additional validation
  mechanism or framework is introduced.

Rules:

- **Any mismatch → `ResultStoreError` at construction.** A non-conforming
  existing database is refused, **never auto-corrected, overwritten, or
  migrated** (consistent with §5.6 and C5 §7: the schema is private, and
  repair would be an operation outside the contract's set).
- **The check validates presence and conformance of the expected
  structures only** — it does not require the absence of everything else.
  Additional database objects (for example, a trigger planted by a test —
  §9.4) do not fail validation.
- **No migration framework, no additional tables, no public schema API.**
  The validation is internal to the construction path; `user_version`
  remains the single versioning fact, and a version other than 1 is
  refused outright (§5.6).
- A **fresh** file (does not exist) skips validation: the schema is
  initialised by the construction transaction (§5.6).

## 6. Retrieval design

### 6.1 Retrieval independence (C5 §3.3, §8.1)

- No operation of this component touches any Task: there is no Task type,
  no repository dependency, and no code path that could load a Task or its
  results as a side effect of Task access (C5 §4.3 invariant 3). The
  independence is structural — verified at the dependency level (§9.6) and
  by the absence of any Task-facing code in the component.
- `getByReference` returns exactly one record; it never loads the other
  results of the Task (C5 §3.3 retrieval independence).

### 6.2 `getByTaskId`

- One `SELECT ... WHERE task_id = ? ORDER BY id ASC`.
- **Order is an implementation fact, not a contract guarantee.** C5 §6.5
  specifies no retrieval order; the design chooses ascending reference (i.e.
  insertion order) because it is deterministic, cheap via the primary key,
  and makes tests reproducible. Consumers must not treat it as a promise;
  the contract-test suite asserts set equality, not order (§9.2), so a later
  order change could not silently break contract expectations.
- An id with no stored results yields an empty vector — a normal outcome
  (C5 §3.3), not an error and not a precondition violation.
- Invalid Task id (empty or whitespace-only — the established textual-
  validity convention, C5 §4.1) is rejected with `std::invalid_argument`
  **before any SQL is issued** (C5 §5.1).

### 6.3 `getByReference`

- One `SELECT ... WHERE id = ?` with the reference parsed to the integer
  rowid. C5 §4.1 fixes **no precondition** for this operation, so no input
  validation exception exists here: every supplied reference value is
  answered with `Found` or `NotFound`.
- **Parsing rules (C5 review fix).** A supplied reference is parsed as a
  canonical decimal rowid rendering (§4.2). Every non-canonical or
  unrepresentable form yields `NotFound` — the normal, non-error outcome
  (C5 §3.3) — exactly like a well-formed reference naming a non-existent
  row:

  | Supplied reference | Result |
  |---|---|
  | canonical form `[1-9][0-9]*` naming an existing row | `Found(record)` |
  | canonical form naming a non-existent row | `NotFound` |
  | leading zeros (e.g. `"007"`) | `NotFound` — non-canonical; accepting them would make two distinct strings denote one rowid |
  | zero (`"0"`) or any value with a leading zero digit | `NotFound` — rowids are ≥ 1 under `AUTOINCREMENT` |
  | sign (`"-7"`, `"+7"`) | `NotFound` — no sign is ever produced |
  | empty string, whitespace-only, or any non-digit character | `NotFound` |
  | decimal digits exceeding the int64 range (overflow) | `NotFound` — not representable as a rowid; detected by range-checked parsing, never via undefined behaviour |

  No new error type, exception, or precondition is introduced for this
  operation (C5 §4.1); parsing failure is indistinguishable from an
  unknown reference, by design.
- `Found` carries an owned copy of the stored record (C5 §3.4, §6.9
  copy-cost model); mutating the copy does not affect stored state. The
  returned `ReferenceLookup` is built through the controlled factories
  (§3.1), so the `Found`/`NotFound` ↔ payload invariant holds by
  construction.

## 7. Resource lifecycle and concurrency

### 7.1 Connection ownership

- The `sqlite3*` connection is opened at construction (`sqlite3_open_v2`,
  read-write-create) and closed at destruction, via a RAII wrapper — the
  established pattern of `SQLiteTaskRepository`. The `ResultStore` object
  owns the connection exclusively; no connection escapes the component.
- Construction performs: path validation → open → schema check/initialisation
  (§5.6, §5.7). A constructed object therefore holds a working database;
  there is no lazy-open state to reason about.
- Copy and move are deleted (§3.2): two objects must never share one
  connection, and a moved-from object must not leave a dangling handle.

### 7.2 Re-creation and multiple instances

- Creating a second `ResultStore` on the same file opens an independent
  connection. SQLite's own file-level locking governs concurrent writes;
  the component adds no locking of its own.
- **Concurrency is unsupported and unspecified** (C5 §6.8): the first slice
  performs one synchronous operation at a time. The design makes no
  thread-safety claim, adds no mutex, and defines no behaviour for
  concurrent use — if concurrency is ever supported, C5 §6.8 and the
  verification strategy must change first.
- Sequential re-creation (close, then open again on the same file) is the
  normal restart path and must observe all persisted records (§9.3).

### 7.3 Transaction boundaries

- Schema initialisation: one explicit transaction (§5.6).
- Each `store`: one statement, implicit transaction (§5.4). No explicit
  `BEGIN`/`COMMIT` around user operations — there is no multi-operation
  transaction in the contract (C5 §6.2), and adding one would invent a
  boundary the contract does not define.
- Retrievals: single read statements; no transaction state spans calls.

## 8. Error mapping (C5 §5, ADR-STD-001 §3.4)

| Category | Condition | Reported as | When |
|---|---|---|---|
| 1 — invalid input | `store`: Task id empty or whitespace-only; inconsistent kind↔text correspondence (§4.3: `Succeeded` without text, or `ProviderUnavailable` with text) | `std::invalid_argument` | **before any persistence attempt** (C5 §5.1); no SQL issued |
| 1 — invalid input | `getByTaskId`: Task id empty or whitespace-only | `std::invalid_argument` | before any SQL is issued |
| 1 — invalid input | `getByReference`: none — no precondition exists (C5 §4.1); unknown, empty, malformed, or non-canonical reference is `NotFound` (§6.3) | — | — |
| 1 — invalid input | construction: path empty or whitespace-only | `std::invalid_argument` | at construction (established convention) |
| 2/4 — infrastructure | any open/read/write/schema failure of the SQLite mechanism (§5.6) | `ResultStoreError` (component-local; Repository types never reused — C5 §5.2) | a storage failure never yields a successful store confirmation; no partial record reported as stored (C5 §4.3 invariant 4) |
| 3 — domain rules | not applicable — the component enforces no domain rules; Task-existence validation is explicitly not a rule of this component (C5 §5.3, §2.3) | — | — |
| 5 — programming errors | unreadable/corrupt row representation (§5.6); internal invariant violation | fail-fast: `ResultStoreError`, never masked as a normal result or a successful store (C5 §5.4; ADR-STD-001 §3.4) | if continuing threatens stored-state integrity |

**Exception safety (C5 §6.9):**

- `store`: **strong** for failures within the taxonomy — category-1
  rejection precedes any write; a storage failure leaves the database
  unchanged and reports no success (single-statement atomicity, §5.4).
  Exceptions outside the taxonomy (`std::bad_alloc`) are not covered;
  behaviour beyond the exception escaping is unspecified.
- `getByTaskId`, `getByReference`: non-mutating — on a storage failure they
  throw `ResultStoreError` and return no half-read record; stored state is
  unchanged. No stronger guarantee than provided is claimed.

**Copy-cost model (C5 §6.9):** every retrieval returns independent owned
copies, including response text; `getByTaskId` returns a vector of such
copies. No performance, allocation-count, or move guarantee is made.

## 9. Verification design (C5 §10, ADR-STD-001 §5 — Tier 2 proportionate)

Test target: `adr_result_store_tests` (contract tests, CTest-registered),
plus the restart test's process-boundary mechanism (§9.3). Expected
behaviour is derived from C5, never from the implementation (C5 §10).
Fault injection for storage failures uses a **trigger-based SQLite failure
scenario** (§9.4) — reproducible across users and launch environments,
unlike permission-based injection — plus a corrupt-file scenario for
construction failures. The mechanism is private, so the tests observe only
through the public boundary; the injection lives test-side (the test target
links `SQLite::SQLite3` directly and plants the trigger through its own
connection) — no production-only API and no public fault-injection
interface is involved (C4 review fix).

### 9.1 Contract-test suite structure

| Test group | Verifies (C5 anchor) | Method |
|---|---|---|
| store-and-retrieve round trip | §3.3, §4.2: success returns a reference; the record is retrievable by it with content intact | store one record of each outcome kind (consistent with the §3.2 correspondence); `getByReference` → `Found`; compare all fields; `created_at` asserted exactly under the controlled clock (§4.4) or within a bounded window on the production-clock path |
| controlled-clock timestamps (C5 §6.5) | §6.5: timestamp-dependent behaviour controllable, testable, reproducible under a controlled clock | via the internal test seam (§4.4): a fixed clock yields an exact `created_at` on every stored record; a stepping clock (test-local state) yields exact increasing values across successive stores |
| reference canonical parsing (C5 §6.3 rules) | §3.3: unknown/malformed reference is normal `NotFound`, never an error | `getByReference` on leading-zero (`"007"`), zero, signed (`"-7"`, `"+7"`), empty, whitespace-only, non-digit, and int64-overflowing references → `NotFound`, no exception; canonical reference of an existing row → `Found` |
| ReferenceLookup invariant (C6; F3 wording) | §3.3/§4.2: `Found` ⇔ payload present; `NotFound` ⇔ payload absent | both directions asserted on every component-returned lookup outcome: `Found` ⇒ `result.has_value()`; `NotFound` ⇒ `!result.has_value()`; incorrect combinations are excluded at external construction and the factories guarantee the invariant at birth (§3.1) |
| reference uniqueness | §3.3: unique among stored results | store two equivalent records; references differ; both retrievable |
| association — multiple results per Task | §3.1 (Q4), §10: a Task may have multiple results | store N records under one Task id; `getByTaskId` returns exactly N, set-equal to the stored content (order not asserted — §6.2) |
| association — empty set | §3.3: id with no results yields empty set, normal outcome | `getByTaskId` on an unused id → empty vector, no exception |
| retrieval independence | §3.3, §8.1: single result by reference without loading others; no Task-access side effect | store two results under one Task id; `getByReference` returns only the addressed record; the component's dependency set contains no Task-facing target (§9.6) |
| immutability | §4.3 invariant 1: no operation modifies or deletes a stored record | store; retrieve; perform further stores and retrievals; re-retrieve the first record — content and reference unchanged; the public API contains no update/delete operation (compile-level fact) |
| association integrity | §4.3 invariant 2: Task id fixed at persistence | stored record's `task_id` equals the supplied id on every retrieval; no operation accepts a new task id for an existing reference (no such operation exists) |
| error semantics — category 1 | §5.1: invalid input observable as `std::invalid_argument` | `store`/`getByTaskId` with empty and whitespace-only Task ids throw `std::invalid_argument`; **no record persisted** (subsequent `getByTaskId` on that id is empty); construction with invalid path throws |
| error semantics — NotFound | §3.3, §5: unknown reference is normal, never an error | `getByReference` on an unused, empty, and malformed reference → `NotFound`, no exception |
| error semantics — category 2 | §5.2: storage failure reported as `ResultStoreError`, never as successful store | trigger-injected INSERT failure (§9.4) → `store` throws `ResultStoreError`; corrupt/non-database file → construction throws `ResultStoreError`; after a failed store, the database contains no new record (count unchanged via a fresh healthy instance) |
| all-or-nothing | §6.2, §4.3 invariant 4: no partial record reported as successful | the trigger-injected failure (§9.4): exception thrown, zero records added, previously stored records intact and retrievable; a subsequent successful store (after trigger removal) creates exactly one record |
| no-status | §6.3, §10: no lifecycle meaning; absent text carries no sent/processed claim | type-surface check: `StoredResult` has no status/approval/completion field; behavioural: storing a `ProviderUnavailable` record with absent text yields a record whose absence is indistinguishable from "no response received" — no derived flag exists; storing does not affect any Task (the component cannot touch Tasks, §9.6) |
| idempotency/retry safety | §6.4: store not idempotent; failed store leaves no partial state | repeated equivalent stores create distinct records; a trigger-injected failed store (§9.4) followed by a successful one yields exactly the successful record |
| kind↔text correspondence (Owner decision, Reading A — strict, §4.3) | §4.1/§3.2: inconsistent records rejected before persistence | `store` with `Succeeded` and no text → `std::invalid_argument`, zero records added; `store` with `ProviderUnavailable` and text → `std::invalid_argument`, zero records added; `ProviderError` with and without text → both succeed (contract explicitly allows both) |

### 9.2 Determinism rules for the suite

- Timestamps: contract tests assert **exact controlled values** through the
  internal clock seam (§4.4) — fixed and stepping clocks; bounded-window
  assertions are used only on the production-clock path where the seam does
  not apply (restart test, §9.3). No test depends on wall-clock values.
- Ordering: set-equality assertions for `getByTaskId` (§6.2); order is not
  a contract property.
- References: treated as opaque strings; never parsed or ordered by in
  tests (they may be compared for inequality only). The canonical-parsing
  cases (§6.3) supply deliberately non-canonical strings as inputs and
  assert `NotFound` — they test the component's parsing rule, not a
  consumer-side parsing expectation.

### 9.3 Persistence-and-restart test (process boundary, C5 §10)

C5 §10 requires retrieval "after an application restart (process boundary)".
The test realises a true process boundary:

1. The test binary re-invokes **itself** as a child process (standard
   `argv`-flag technique) with a database path and a store instruction; the
   child constructs a `ResultStore`, stores one record, prints its
   reference, and exits (full process teardown — connection closed).
2. The parent then constructs a **new** `ResultStore` on the same file and
   retrieves by the child's reference: `Found`, content intact, Task
   association intact (C5 §6.2 durability guarantee).
3. A same-process reopen variant (close all instances, construct a new one)
   is also run as a supplementary check; the child-process variant is the
   contract-relevant one.

### 9.4 SQLite integration scenarios

- Schema initialisation on a fresh file (table + index created,
  `user_version = 1`); second construction on the same file reuses the
  schema (no duplicate-creation error).
- Refusal of a non-database file and of a database with `user_version` ≠ 1
  (§5.6): construction throws `ResultStoreError`; the file is **not
  modified** (byte-comparison before/after).
- **Schema validation of an existing conforming database (§5.7):** a file
  created by the component opens cleanly (validation passes); a file with
  `user_version = 1` but a modified schema (dropped column, changed type,
  dropped index, unique index on `task_id`) → construction throws
  `ResultStoreError` and the file is not modified.
- **Trigger-injected write failure (C4 review fix — the reproducible
  storage-failure scenario):**
  1. The test stores one record through the component (baseline data).
  2. The test plants a failure trigger through its **own** direct SQLite
     connection (the test target links `SQLite::SQLite3` directly — test
     infrastructure, not component API):
     `CREATE TRIGGER inject_failure BEFORE INSERT ON results BEGIN SELECT RAISE(ABORT, 'test-injected'); END;`
  3. `store` is attempted: the `INSERT` fails — a `RAISE(ABORT, ...)`
     trigger aborts the statement with SQLite result code
     `SQLITE_CONSTRAINT` (19; experimentally confirmed by STRATA — not
     the more specific `SQLITE_CONSTRAINT_TRIGGER`, 1811). The component
     maps **any unsuccessful SQLite result code** to `ResultStoreError`
     (C5 §5.2; §5.6), so the exact code does not change the observable
     outcome: no partial record exists; the baseline record is still
     retrievable and intact (C5 §6.2 all-or-nothing, §4.3 invariant 4).
  4. The test drops the trigger; a subsequent `store` succeeds — proving
     the failure was injected, not persistent corruption, and that retry
     after failure is a fresh attempt creating at most one record (C5 §6.4).

  Reproducibility grounds: the scenario depends on no file permissions,
  launch user, or environment (it works identically for root and ordinary
  users); it needs no production-only API and adds no public
  fault-injection interface — the seam is test-side. The component's schema
  validation (§5.7) tolerates the planted trigger: it checks presence and
  conformance of expected structures only, not the absence of additional
  objects. Permission-based (read-only file) injection is **not** used: its
  outcome can depend on the launch user and environment.

### 9.5 Atomicity/failure tests

Covered by the all-or-nothing and category-2 rows of §9.1, realised through
the trigger-injected failure scenario (§9.4): every injected failure
observes (a) the exception category (`ResultStoreError`, never a successful
store), (b) zero additional records — no partial record is reported as
stored, (c) previously stored data intact and retrievable afterwards. The
corrupt-file scenario (§9.4) covers the construction-time failure path with
the same not-modified observation.

### 9.6 Independence verification (Task and other ADR components)

- **Dependency level:** `adr_result_store` links PRIVATE only
  `SQLite::SQLite3`; its CMake target must not link or include `adr_core`,
  `adr_repo_api`, `adr_repo`, `adr_sqlite_repo`, `adr_task_management`,
  `adr_provider_adapter`, or any Executor target. Verified by the target's
  declared dependency set (a build-configuration check).
- **Source level:** the public header and sources include only standard
  library headers and the component's own header; no Task type, no
  repository interface, no provider type appears (§2).
- **Behavioural level:** the component offers no operation that accepts or
  returns a Task; the no-status test (§9.1) confirms no lifecycle inference.

### 9.7 Traceability — contract requirement → design decision → verification

| C5 requirement | Design decision (§) | Verification (§9) |
|---|---|---|
| §3.1 Task association as owned string data; no validation of Task existence | `task_id` string field; no Task dependency (§2, §4.1) | independence checks (§9.6); association tests |
| §3.1 multiple results per Task (Q4) | no unique constraint on `task_id` (§5.2) | multiple-results test |
| §3.2 record content (id, outcome, text, provider identity, timestamp) | `StoredResult` fields (§3.1, §4.1); outcome values explicit and pinned (`Succeeded = 0`, `ProviderError = 1`, `ProviderUnavailable = 2`; §3.1, §5.3) | round-trip test (each outcome kind stored and retrieved with content intact) |
| §3.2 absence of text carries no sent/processed claim | no derived state; opaque optionals (§4.5) | no-status test |
| §3.3 `store → Stored(reference)`; caller supplies neither reference nor timestamp | two record types; `store` returns `ResultReference` (§3.1–§3.3) | round-trip; uniqueness tests |
| §3.3 `getByTaskId` — empty set normal | vector return; no error on empty (§6.2) | empty-set test |
| §3.3 `getByReference` — `Found`/`NotFound`, no precondition | `ReferenceLookup` with controlled construction (§3.1); canonical parsing rules — every non-canonical form is `NotFound` (§6.3) | NotFound test incl. canonical-parsing cases (§9.1); ReferenceLookup invariant test |
| §3.3 retrieval independence | single-row selects; no Task code (§6.1) | retrieval-independence test; §9.6 |
| §3.4 owned copies; opaque reference | copy semantics; string reference (§3.1, §4.2) | round-trip mutation check (copy independence) |
| §4.1 preconditions (valid Task id; well-formed outcome) | validation before SQL (§8); kind↔text correspondence enforced — Owner decision, Reading A strict (§4.3) | category-1 tests incl. inconsistent kind↔text inputs (§9.1) |
| §4.2 postconditions (durable, retrievable, exactly one record) | single-INSERT write path (§5.4) | round-trip; restart test; all-or-nothing |
| §4.3 invariants 1–5 (immutability, association integrity, no Task coupling, all-or-nothing, no lifecycle meaning) | structural: no update/delete SQL; fixed `task_id`; no Task dependency; statement atomicity; no status fields (§4–§6) | immutability; association integrity; §9.6; all-or-nothing; no-status tests |
| §5.1 category 1 — `std::invalid_argument` before persistence | validation precedes SQL (§8) | category-1 tests + zero-record check |
| §5.2 category 2/4 — `ResultStoreError`; no Repository type reuse | component-local error type (§3.1, §8); schema validation on open refuses non-conforming databases without repair (§5.7) | category-2 tests via trigger-injected failure (§9.1, §9.4); schema-validation scenarios (§9.4); type identity check (catches `ResultStoreError`, not `StorageError` — the latter is not even linkable, §9.6) |
| §5.3 category 3 — not applicable | no domain rules in design (§8) | (absence verified by §9.6 source-level check) |
| §5.4 category 5 — fail-fast, never masked | corrupt-row guard (§5.6) | (defensive; exercised only via corrupt-file scenario where reachable) |
| §6.1 store is the only persistent-state modifier | write path is the only `INSERT` (§5.4, §6) | immutability test |
| §6.2 atomicity per store; no multi-op transaction; durability incl. restart | single statement; no explicit tx; default durability (§5.4–§5.5) | all-or-nothing; restart test (§9.3) |
| §6.3 persistence confers no status | no status surface (§4.1) | no-status test |
| §6.4 not idempotent; retry safety | fresh INSERT per call; failed attempt leaves nothing (§5.4) | idempotency/retry test |
| §6.5 store-assigned timestamp; controllable in tests; no ordering guarantee | system clock for production; **internal controlled-clock test seam** (§4.4); exact-value assertions; order = implementation fact (§6.2) | controlled-clock test (§9.1); determinism rules (§9.2) |
| §6.6 owned copies; no byte limits | optionals/strings as given; no invented limits (§4.5, §5.3) | (no limit assertions — contract fixes none) |
| §6.7 no timeout/cancellation | none designed; no parameter exists (§3.2) | (absence verified at API-surface level) |
| §6.8 no thread-safety guarantee | no mutex; unsupported concurrency documented (§7.2) | (design-level; suite runs single-threaded) |
| §6.9 exception safety; copy-cost model | strong within taxonomy; owned copies (§8) | failure tests observe unchanged state |
| §8.1/§8.2 independence from Task access/removal | no Task dependency; no delete operation (§2, §5.4) | §9.6 |
| §8.3 no automatic deletion/archival/retention | no delete SQL path exists (§5.4) | immutability test; API-surface check |
| §10 full verification list | groups mapped above (§9.1–§9.6) | this section |

## 10. Explicitly not designed here (boundary restatement)

Per the task constraints and C5 §9, this design introduces **no**:

- provenance graph, derivation/aggregation/supersession relationships
  between results (C5 §9);
- Stored Object semantics — result records are not Stored Objects; C2
  remains Draft/gated and untouched (C5 §9);
- retention, cleanup, deletion, or archival policies (C5 §8.3);
- Task lifecycle logic, Task state access, or Task-existence validation
  (C5 §2.3);
- automatic loading of results into any Task context (C5 §3.3, §8.1);
- additional API surface "for the future" — no speculative operations,
  metadata fields, or schema extensions (C5 §9; Level 4 §4.4);
- asynchronous execution, queues, retries with back-off, or distributed
  storage (C5 §9, §6.4);
- a dependency on `adr_sqlite_repo` — the two components share a mechanism,
  not code (task boundary; C5 §11);
- a universal storage framework — one table, one index, three operations
  (§5.2).

## 11. Open questions

**None.** The single ambiguity identified during this design — UQ-1,
enforcement of the outcome↔response-text correspondence at `store` (§4.3) —
was fixed as an open question, not resolved silently, and **resolved by the
Project Owner on 2026-12-13 (Reading A — strict validation)**. The decision
is recorded in §4.3 and carried into the error mapping (§8) and the
verification design (§9.1, §9.7).

No other unresolved design issue is known; per Level 4 §4.5/§6.7, none is
concealed as resolved.

## 12. Design sufficiency assessment (Level 4 §6)

1. **Implementation responsibilities clear** — §2, §3: the component stores
   and retrieves result records; nothing else (§10).
2. **Required contracts ready** — C5 Approved (2026-12-13). Implementation
   itself requires a separate Owner authorisation (C5 §11.1); this document
   does not grant or assume it.
3. **Relevant behaviour defined** — §4–§7: record encoding (including the
   resolved kind↔text rule, §4.3), write path, retrieval, lifecycle.
4. **Failure conditions addressed** — §5.6, §8: every mechanism failure mode
   mapped to a contract error category.
5. **Verification supported** — §9: every C5 §10 item traced (§9.7); the
   former UQ-1-dependent test cases are fixed (§9.1).
6. **Architectural conformance preserved** — §2: boundary, dependencies, and
   exclusions unchanged; no Level 3 return needed (no architectural gap
   found; the design stays inside the recorded boundary).
7. **Unresolved issues visible** — §11: none open; the resolved question is
   recorded with its decision history.

**Conclusion:** the design is **sufficient for implementation of C5**. With
UQ-1 resolved, an implementer needs no unagreed semantic choice: every
observable behaviour is fixed by C5 plus the decisions recorded here.
Implementation still requires a separate explicit Owner authorisation
(C5 §11.1).
