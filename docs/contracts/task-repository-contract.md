# ADR-CONTRACT-001 — TaskRepository Interface Contract

**Document ID:** ADR-CONTRACT-001
**Interface:** `adr::repo::TaskRepository`
**Classification:** Tier 2 — internal component interface (per ADR-STD-001 §9)
**Version:** 0.1
**Status:** **Review.** Awaiting Project Owner approval and conformance verification (ADR-STD-001 §6, §10.1).
**Standard:** Applies ADR-STD-001 v1.0.
**Scope:** The common contract shared by all interchangeable implementations (`adr::repo::InMemoryTaskRepository`, `adr::repo::SQLiteTaskRepository`). Adapter-specific behavior is explicitly separated in §8.

> This document specifies *what* the interface guarantees and *what* is adapter-specific. It does not change the interface, the implementations, the tests, or CMake.

---

## 0. Classification rationale (why Tier 2)

Per ADR-STD-001 §9, a **Tier 3** interface is one exposed *beyond its owning component for use by authorized external components or integrations*; a **Tier 2** interface is an internal component interface between a producer and its consumers within the architecture.

`TaskRepository` is an internal interface: it is not exposed to external integrations, processes, or protocols, and it is intended to be consumed only by internal ADR components (application code that saves/gets/removes tasks). The only consumer that exists today is the shared contract test harness; application consumers are a future intent (see §2). Therefore it is a **Tier 2** interface. The contract below is proportionate accordingly: it fixes every point of ambiguity between the producer and its consumers, while leaving genuinely adapter-specific behavior explicitly out of the common contract.

---

## 1. Identity and purpose

- **Interface name:** `adr::repo::TaskRepository` (abstract base in `src/repo/task_repository.hpp`).
- **Purpose:** Provide a minimal, storage-agnostic surface for persisting and retrieving whole `adr::core::Task` objects by ID, such that different storage backends are interchangeable behind one contract.
- **Physical location:** `src/repo/task_repository.hpp`.
- **Architectural ownership:** the `adr_repo_api` CMake target (ARCH-PROPOSAL-006; resolved in §10.1) — ownership is expressed through the build graph, not through the physical header location.
- **Concrete implementations:** `adr_repo` (InMemory) and `adr_sqlite_repo` (SQLite); neither owns the abstraction.
- *(See §10.1 for the resolved mismatch between this nominal, co-located header ownership and the actual CMake dependency graph.)*
- **Explicit responsibilities:**
  - Store and return whole `Task` objects keyed by `Task::id()`.
  - Implement upsert semantics for `save`.
  - Report missing records without treating them as errors.
  - Report infrastructure/storage failures through the `RepositoryError` hierarchy.
  - Preserve all `Task` fields exactly; never invent, reorder, or normalize them.
- **Explicit exclusions (what it does NOT provide):**
  - No query, filtering, sorting, or pagination.
  - No field-level access or mutation (no `updateStatus`, `setDescription`, etc.). Status changes happen on a `Task` copy via `adr::core::Task::transitionTo`, then are written back through `save`.
  - No timestamp generation or correction — the repository never calls `now()` and never rewrites `createdAt`/`modifiedAt`.
  - No transaction API, no unit-of-work, no concurrency control, no persistence guarantees beyond what a specific adapter provides.
  - No knowledge of or control over the domain lifecycle — it stores whatever `Task` state it is given.

---

## 2. Component boundary, ownership, consumers

- **Component:** the task-repository layer (the `TaskRepository` interface plus its implementations).
- **Boundary:** the interface header `adr::repo::TaskRepository`. The encapsulation boundary is this interface header, **not** the `adr::repo` namespace — a namespace is not an encapsulation boundary. Everything the consumer cannot observe across this header (SQLite handles, in-memory containers, PImpl details, free helpers) is private and not part of the contract.
- **Targets (CMake components):** the layer is three targets. **`adr_repo_api`** is the API target: it owns the `TaskRepository` abstraction and its error types (`RepositoryError`, `StorageError`), is header-only (no translation unit), and is the architectural boundary — an interface the adapters implement, **not** a runtime dispatcher. **`adr_repo`** is the concrete InMemory adapter: it implements the abstraction and depends on `adr_repo_api` **PUBLIC**. **`adr_sqlite_repo`** is the concrete SQLite adapter: it implements the abstraction and depends on `adr_repo_api` **PUBLIC**, and links `SQLite::SQLite3` **PRIVATE**. Neither adapter depends on the other, and neither depends directly on `adr_core`; `adr_repo_api` depends on `adr_core` through an **INTERFACE** dependency. See §10.1 for the resolved ownership observation.
- **Producer:** code that constructs `adr::core::Task` objects and the repository instances.
- **Consumers:** The only currently demonstrable consumer is the shared contract test harness (`tests/repository_contract.hpp`), which both adapters must satisfy. Application consumers (a future Application Layer or `src/main.cpp`) are **intended/future**: as of now `src/main.cpp` uses only `adr::core::Task` and does **not** consume `TaskRepository`. The contract fixes the producer/consumer agreement for whichever of these calls `save`/`get`/`remove`.
- **Dependency direction:** consumers depend on the interface; implementations satisfy it. See §10.1 for the resolved CMake ownership observation.

---

## 3. Operations and data

The signatures below match the interface declarations in `task_repository.hpp`; `Task` is shorthand for `adr::core::Task` (defined above), and all three operations are pure virtual (`= 0`). Qualifiers (`[[nodiscard]]` on `get` and `remove`, `const` on `get`) are shown.

### 3.1 `void save(const adr::core::Task& task)`

- **Signature:** `virtual void save(const adr::core::Task& task) = 0;`
- **Observable behavior:**
  - After `save(T)` succeeds, a subsequent `get(T.id())` returns a `Task` equal to `T` in **all** fields (`id`, `description`, `status`, `createdAt`, `modifiedAt`), **conditional on both** the timestamps (`createdAt`, `modifiedAt`) lying in the common representable range **R** (see the note below) **and** `id` and `description` lying in the common textual range (§3.4). An adapter **may** reject the task with `StorageError` when either range is exceeded, rather than silently rounding, truncating, or partially storing it.
  - **Representable range R (timestamps):** exact preservation of `createdAt` and `modifiedAt` holds for every TimePoint in the common range **R**: a TimePoint whose offset from the Unix epoch is exactly an integer number of nanoseconds, and that nanosecond count lies within the signed 64-bit range -2^63 .. 2^63-1 ns (about ±292 years from the Unix epoch, roughly years 1678 to 2262). For a timestamp outside R an adapter **may** reject it with `StorageError` rather than silently round or truncate it; within R every adapter preserves both timestamps exactly. On this platform (`system_clock` runs at microsecond resolution) every offset is already a whole number of nanoseconds (1 microsecond = 1000 nanoseconds), so the binding constraint is the int64 magnitude; `TimePoint::min()`/`max()` lie far outside R and are rejected by the SQLite adapter. R is a common contract range, not a SQLite implementation detail.
  - **Upsert by ID:** if a task with the same ID already exists, it is **fully replaced** by the passed state — every field is overwritten, not just the ones that differ. If no such ID exists, a new entry is created.
  - `save` takes a copy of the argument. It neither borrows nor retains a reference to the caller's `Task` after the call returns, and it does not modify the caller's `Task`.
  - `save` does **not** generate or modify timestamps or status; it stores exactly what the `Task` carries.
- **Return value:** `void`.
- **Precondition:** the argument is a valid `adr::core::Task`. (Domain validity — non-empty/non-blank id and description, `modifiedAt >= createdAt`, known status — is enforced by the `Task` constructor / `reconstitute`, **not** re-checked by the repository. See §4.2.)
- **Postcondition:** for a task whose timestamps lie in R **and** whose `id` and `description` lie in the common textual range (§3.4), the repository's entry for `task.id()` equals `task`; other entries are unchanged. (An adapter may reject a task outside either range with `StorageError`, per the notes above.)

### 3.2 `[[nodiscard]] std::optional<adr::core::Task> get(const std::string& id) const`

- **Signature:** `[[nodiscard]] virtual std::optional<Task> get(const std::string& id) const = 0;`
- **Observable behavior:**
  - Returns a **copy** of the stored task, or `std::nullopt` when no task has that ID.
  - **Never throws because a record is absent.** Absence is a normal outcome represented by `nullopt` / `remove` returning `false`, never an exception.
  - **Copy isolation:** the returned `Task` is an independent copy. Mutating it (e.g. calling `transitionTo`) does not change the repository's stored state.
  - Method is `const`.
- **Return value semantics:** `std::optional<Task>` by value. The caller owns the returned copy; the repository retains ownership of its own copy.
- **Precondition:** none beyond receiving an `id` string.
- **Postcondition:** if a task with `id` exists, the returned copy equals the stored task in all fields; otherwise `std::nullopt`.

### 3.3 `bool remove(const std::string& id)`

- **Signature:** `[[nodiscard]] virtual bool remove(const std::string& id) = 0;`
- **Observable behavior:**
  - Returns `true` if a task with that ID existed and was removed; `false` if no such ID existed.
  - **Idempotent:** removing an already-absent ID returns `false`; repeated removal is safe and never errors.
  - After a successful removal, `get(id)` returns `std::nullopt`.
  - Does not affect any other record.
  - Method is non-const (it mutates repository state).
- **Return value:** `true`/`false` as above; not an error indicator.

### 3.4 ID constraints

- The repository accepts any ID that a `Task` can carry, subject to the representable-range note below. Because `Task` enforces a non-empty, non-blank ID as a domain invariant, a task with an empty or whitespace-only ID **cannot exist**, so the repository never receives one.
- **Representable range for textual fields (id and description):** both fields are stored as `TEXT`, and the common contract defines fixed, byte-based limits that are independent of any adapter's build or runtime configuration:
  - `id`: at most **4096 bytes**;
  - `description`: at most **1 MiB (1,048,576 bytes)**.
  These limits are chosen to be comfortably within the effective backend limits of the adapters under their standard assumptions (see §8.2), are binary-rounded, and are reasonable for the task domain. Because the limit is expressed in bytes, a multibyte ID consumes more bytes than characters and must not be conflated with a character limit. There is **no separate combined-record limit**: given the individual limits the combined byte length is at most about 1.005 MiB (4096 + 1,048,576), so a combined bound would never be the binding constraint and is omitted rather than left unexplained.
- **Within the common range:** every conforming implementation accepts valid tasks whose textual fields satisfy these limits and provides the documented common behavior (§3.1–§3.3). The common range does not depend on the current SQLite runtime configuration.
- **Outside the common range:** behavior is **adapter-specific** and is **not** part of the common contract. An implementation may accept or reject such a field, and the common contract specifies nothing about it, so consumers must not assume cross-adapter equivalence outside the common range. For `get`/`remove`: an ID within the common range behaves as specified in §3.2/§3.3; an ID outside the common range is adapter-specific — for the SQLite adapter a field beyond its effective per-value limit fails to bind and `save`/`get`/`remove` report `StorageError` (§8.2), while for InMemory, which has no length bound, any non-empty, non-blank string is an ordinary key and `save`/`get`/`remove` behave as for in-range IDs. The "missing record → `nullopt`/`false`" guarantee (§3.2/§3.3) concerns well-formed IDs within the common range with no matching row.
- *(Adapter-specific ID limits are documented in §8.)*

---

## 4. Preconditions and postconditions

### 4.1 Common
- `save`: precondition — argument is a valid `Task`; postcondition — full-replace upsert as in §3.1.
- `get`: postcondition — exact copy or `nullopt`; invariant — stored state is unchanged by a `get`.
- `remove`: postcondition — entry removed iff it existed; invariant — other entries unchanged.

### 4.2 Who validates what (important boundary)
- **Domain (`adr::core::Task`)** enforces: non-empty/non-blank `id` and `description`; `modifiedAt >= createdAt`; known `TaskStatus`. Violations throw `std::invalid_argument` at **`Task` construction / `Task::reconstitute`**, *before* any repository call.
- **Repository** performs no such validation. It must not invent validation behavior that the interface or domain model does not provide. If a caller constructs an invalid `Task` themselves (bypassing the repository), that is a domain-level defect, not a repository contract point.

### 4.3 No field-level mutation
- The interface exposes no method to change a single field. The only sanctioned path to change status is: `get` a copy → `Task::transitionTo` on that copy → `save` the copy. The repository never transitions or otherwise rewrites domain state itself.

---

## 5. Error taxonomy and guarantees

Maps to ADR-STD-001 §3.4. Implementations must **not** silently convert one category into another.

1. **Expected business outcomes** — *not errors.*
   - `get` of a missing ID → `std::nullopt`.
   - `remove` of a missing ID → `false`.
2. **Invalid input / violated preconditions** — handled by the **domain**, not the repository. An invalid `Task` throws `std::invalid_argument` at construction/`reconstitute`. The repository has no equivalent failure mode because it only ever receives valid `Task` objects.
3. **Domain rule violations** — not the repository's concern. Status-transition rules live in `adr::core::Task`; the repository stores whatever status it is given.
4. **Infrastructure / operational failures** — reported as `adr::repo::StorageError` (a subclass of `adr::repo::RepositoryError`) **for the adapter's own backend**. Covers DB open/read/write and schema failures of the SQLite adapter; domain-invariant violations surfaced by `Task::reconstitute` on read are folded into `StorageError` too. InMemory has no such failure mode in practice. **Resource-exhaustion errors are excluded:** `std::bad_alloc` and other exceptions thrown by the standard library or runtime while allocating are **not** wrapped in `StorageError`; they propagate as their own type. **Close failures are excluded:** the interface exposes no `close`, and the destructor closes the SQLite connection with a best-effort `sqlite3_close_v2` that ignores its return code, so close failures are not observable across the interface and are not part of this taxonomy.
5. **Unexpected programming errors** — internal defects (violated invariants, misuse that should never reach the repository). They are **not** normal repository outcomes and are **not** converted into business or storage errors; doing so would mask an invariant violation. The interface makes **no** recovery guarantee for such defects, and **undefined behavior is never permitted.**

**Guarantees derived from the taxonomy:**
- A missing record is **never** surfaced as an exception (category 1 ≠ category 4).
- Corrupt stored data is **never** silently normalized to a default (e.g. `Pending`). For the SQLite adapter it surfaces as `StorageError`; this is the mechanism by which the common "no silent conversion" rule is satisfied. InMemory has no corruption path.
- Callers may catch `adr::repo::RepositoryError` to handle infrastructure failures uniformly across implementations (ADR-STD-001 §3.4).

---

## 6. Side effects and guarantees

### 6.1 Ownership, lifetime, copying, return values
- `save` stores a **copy**; the caller keeps its own `Task`.
- `get` returns a **copy**; the caller owns it; the repository keeps its own.
- The repository never exposes internal storage or borrows the caller's object across a call.
- **Repository object lifecycle:** construct → use (`save`/`get`/`remove`) → destroy.
  - *(Adapter-specific copy/move and construction semantics are in §8.)*

### 6.2 Atomicity
- **Success path:** `save` leaves no observable partial state — after a successful call the task's state is exactly the passed state (full-replace upsert).
- **Exception path (strong guarantee):** if `save` throws, the repository is left in the exact state it was before the call — the prior state for that ID is fully preserved (all-or-nothing). The common contract requires the strong exception guarantee from every implementation.
- **SQLite** leaves the prior state fully unchanged on a throw: `save` is a single atomic `INSERT ... ON CONFLICT(id) DO UPDATE` upsert, which either executes fully or not at all.
- **InMemory** also provides the strong guarantee. `save` calls `unordered_map::insert_or_assign(task.id(), task)`. `Task` declares its members in the order `id_`, `description_` (both `std::string`), then `status_`, `createdAt_`, `modifiedAt_`; the implicitly-generated copy-assignment assigns members in declaration order, and only `std::string` assignment can throw — and it is strong per subobject (commit-or-abort for that member), while `TaskStatus` and `TimePoint` assignment are `no-throw`. For an **existing key**, the incoming id equals the stored id (the map is keyed by id), so the `id_` assignment sets an equal value; if the `description_` assignment then throws, `std::string` leaves `description_` unchanged and the status/timestamp members are untouched, so the stored task reverts to the **full previous state** (new-id + old-everything is identical to old-id + old-everything because the id is the same). For a **new key**, `insert_or_assign` emplaces a copy and the container's strong exception guarantee leaves the map unchanged if construction throws. In both cases a throw leaves the prior state fully intact. This relies on the standard-library strong exception guarantees of `std::string` and `std::unordered_map` (valid for standard allocators) and on the no-throw assignment of `TaskStatus` and `TimePoint`.

**Why the strong guarantee holds (member declaration order):** `Task` declares its members in the order `id_`, `description_` (both `std::string`), then `status_`, `createdAt_`, `modifiedAt_`. The implicitly-generated copy-assignment assigns members in declaration order, and only `std::string` assignment can throw — and it is strong per subobject (commit-or-abort for that member), while `TaskStatus` and `TimePoint` assignment are `no-throw`. Therefore a throw during `insert_or_assign` can occur only while assigning `id_` or `description_`. Because those two strings are assigned first and precede the status and timestamps, a throw leaves the status and both timestamps at their **old (already valid)** values, and any string assigned before the throw is fully set (never partially written). For an existing key the incoming id equals the stored id, so "new-id + old-everything-else" is identical to the full previous state; `modifiedAt >= createdAt` and every other `Task` invariant therefore still hold. The stored task is always domain-valid, and on a throw it reverts to the full previous state, so the (all-or-nothing) strong guarantee holds — not merely the basic one.
- The contract provides **no multi-operation transaction boundary**. Grouping several `save`/`remove` calls into one transaction is not part of this interface.

### 6.3 Exception safety
- `save`: the common contract requires the **strong** exception guarantee — on a throw the prior state is fully preserved (all-or-nothing). Both adapters provide it: the SQLite adapter via one atomic SQL upsert (§8.2), the InMemory adapter via `insert_or_assign` combined with the strong guarantees of `std::string` and `std::unordered_map` (§8.1).
- `get`: a **non-mutating** operation — it never modifies the **logical repository contents**. On success it returns a complete, consistent copy; on failure (resource allocation such as `std::bad_alloc` while constructing the returned copy, or `StorageError` on a real infrastructure failure or corrupt/unusable data) it throws and the **persistent repository contents remain unchanged**. Because `get` does not mutate logical contents, this is the strong exception guarantee with respect to logical repository contents: there is no prior logical state to restore and no partial copy is observable. Neither adapter returns a half-read task. The internal operational state of a SQLite connection (transaction state, locks, caches) is explicitly **not** part of this guarantee.
- `remove`: either the entry is removed or it remains unchanged (strong; a single delete is all-or-nothing for both adapters).

### 6.4 Idempotency and retry
- `remove` is idempotent.
- `save` with an identical argument yields an identical resulting state (outcome-idempotent) and is safe to retry with the same input. The contract does not define transactional grouping for retries.

### 6.5 Concurrency and thread-safety
- **No thread-safety guarantee.** Both adapters target single-process, single-threaded use. Concurrent access from multiple threads is **unsupported and unspecified**.
  - InMemory: backed by `std::unordered_map`, which is not thread-safe.
  - SQLite: uses a single connection; although `busy_timeout` is set to 5000 ms, this does **not** make the adapter thread-safe, and concurrent use is unsupported.

---

## 7. Compatibility and versioning

- The interface is stable. Changes to **observable behavior** are contract changes even if signatures are unchanged (ADR-STD-001 §3.6) — e.g. changing what `get` returns, when it throws, or the semantics of `save`/`remove`.
- The common contract is **version-agnostic**: it makes no promise about on-disk format, schema, or persistence versioning. Such concerns are adapter-specific (see §8) and out of the common contract's scope.
- Breaking changes require the change process in ADR-STD-001 §7 and Project Owner approval (§10.1).

---

## 8. Adapter-specific behavior (NOT part of the common contract)

These are explicitly adapter-specific. They are listed so that neither implementation is held to the other's capabilities, and so consumers know what to expect per backend.

### 8.1 `InMemoryTaskRepository`
- **Persistence:** **does not survive process restart.** State exists only for the lifetime of the object. (This is expected and is *not* a contract violation — persistence is a SQLite capability, not a common one.)
- **Construction:** default-constructible; no external resource; construction cannot fail.
- **Copy/move:** the repository object is copyable and movable (adapter-specific; the common contract is silent on this).
- **Failure modes:** `get`/`save`/`remove` do not throw for any reason other than resource allocation. **Exception safety:** `save` provides the **strong** exception guarantee (all-or-nothing) — on a throw the prior state is fully preserved. This is a **common** guarantee (§6.2/§6.3), not adapter-specific: it holds for InMemory because `insert_or_assign` over a `Task` relies on the strong exception guarantees of `std::string` (per-member) and `std::unordered_map`, plus the no-throw assignment of the remaining `Task` members, and for an existing key the incoming id equals the stored id so a failed assignment reverts to the full previous state. InMemory imposes no timestamp-range or ID-length bound, so it accepts and round-trips `TimePoint::min()`/`max()` that the SQLite adapter rejects as outside R (see §3.1).

### 8.2 `SQLiteTaskRepository`
- **Persistence:** **survives process restart.** Data is written to the database file and re-read on reopen. This is the capability that distinguishes it from InMemory; the common contract does not require it of InMemory.
- **Construction:** takes a database path (`std::filesystem::path`). **Construction may throw `StorageError`** if the database cannot be opened or the schema is incompatible. This is a precondition for use, not part of `save`/`get`/`remove`.
- **Copy/move:** **non-copyable, non-movable** — one object owns one connection.
- **Timestamps:** stored as Unix-epoch **nanoseconds** (`int64`). Exact preservation holds for every timestamp in the common range **R** (§3.1); for timestamps outside R, `save`/`get` throw `StorageError` rather than silently round or truncate. On this platform (`system_clock` runs at microsecond resolution) every microsecond offset is already an exact integer number of nanoseconds (1 microsecond = 1000 nanoseconds), so the binding constraint is the int64 magnitude: R extends to about ±292 years from the epoch (roughly years 1678 to 2262). Realistic dates lie in R; the shared contract's microsecond timestamps are exactly representable. `TimePoint::min()`/`max()` lie far outside R and are rejected by this adapter. R is a common contract range, not a SQLite implementation detail. The SQLite adapter's nanosecond conversions are overflow-safe at both int64 boundaries: any timestamp outside R is rejected with `StorageError` before any arithmetic overflow, and no undefined behavior occurs at or near INT64_MIN/INT64_MAX.
- **Status:** stored as an explicit INTEGER mapping (`Pending=0 … Cancelled=5`), not the enum ordinal. A corrupt stored value on read throws `StorageError` and is **never** silently mapped to `Pending`.
- **IDs:** stored as `TEXT`; embedded NUL bytes are preserved via length-bound binding. The common representable range for textual fields (§3.4) is 4096 bytes for `id` and 1 MiB (1,048,576 bytes) for `description`; the common contract requires every conforming implementation to accept fields within these limits. The SQLite adapter supports this range under a standard platform/build assumption about SQLite's per-value limit, which must be distinguished from four related but separate quantities:
  - the **fixed application-level common limits** (4096 / 1 MiB) defined by this contract;
  - SQLite's **compile-time maximum** (`SQLITE_MAX_LENGTH`), a build-time constant capping the largest object size;
  - SQLite's **per-connection runtime limit** (`SQLITE_LIMIT_LENGTH`, adjustable at runtime via `sqlite3_limit()`);
  - the implementation's own **`INT_MAX` check** in `bindText()`, which rejects any value longer than 2147483647 bytes before the `int` length cast.
  On the current macOS system build the effective `SQLITE_LIMIT_LENGTH` is 2147483645 bytes. This is a **single** effective limit that governs both the byte length of an individual TEXT/BLOB value (enforced at bind time) and the maximum encoded size of a complete SQLite row in its internal representation (enforced at execute time) — the two are effects of the same limit, not a per-value limit and a separate, higher combined-row limit. **Implementation limitation / platform assumption:** the adapter does not verify at construction or on each call that its SQLite configuration (compile-time `SQLITE_MAX_LENGTH`, per-connection runtime limit, or the `INT_MAX` bind check) actually supports the common range; it relies on the stock-build assumption that the effective `SQLITE_LIMIT_LENGTH` is far above the common limits. This assumption must be stated in terms of the whole encoded row, not individual values: `SQLITE_LIMIT_LENGTH` also bounds the total encoded size of a SQLite row in its internal representation, so the effective limit must accommodate the maximum encoded row produced by any valid `Task` within the common textual range (about 1.005 MiB of field data plus the row's serial-number and column overhead), not merely that `id` and `description` each fit. The current macOS system build satisfies this **empirically** (the measured limit is ~2 GiB, far above the maximum encoded row). Portability to a SQLite build or configuration with a smaller `SQLITE_LIMIT_LENGTH` is **not** guaranteed without additional verification that its effective limit still accommodates that maximum encoded row; if it does not, the common range could not be guaranteed. This is an explicit platform/build assumption, not a universal guarantee for every SQLite build. For a field outside the common range, behavior is adapter-specific (§3.4): for the SQLite adapter a field beyond its effective per-value limit fails to bind and `save`/`get`/`remove` report `StorageError`, while a field between the common range and that backend limit is accepted by SQLite but is not covered by the common contract.
- **Schema versioning:** version `0` → schema initialized to version `1`; version `1` → accepted; version `> 1` → `StorageError` at construction. (Adapter-specific.)
- **Error mapping:** all SQLite open/schema/read/write failures, and domain-invariant violations surfaced by `reconstitute`, are reported as `StorageError`. `get` therefore **may** throw `StorageError` on real infrastructure failure or corrupt data — which is consistent with the common contract, since the common contract only forbids throwing on *missing* records.

---

## 9. Verification strategy

Per ADR-STD-001 §5, every guaranteed property has an associated verification method and evidence (runtime tests, source inspection, or structural analysis); interchangeable implementations must pass the same applicable contract suite.

- **Shared contract** (`tests/repository_contract.hpp::run_repository_contract`): describes **only** the common interface behavior shared by both adapters. It is run against both `InMemoryTaskRepository` and `SQLiteTaskRepository`. Observed: **43 checks per run**, 0 failures on both adapters (verified in a clean build). The upsert case (§3) asserts full-replacement of all four mutable fields — description, status, and both timestamps — not just description and modifiedAt. A new case (§9) asserts that timestamps near (but inside) the representable range R round-trip exactly on both adapters.
- **Implementation-specific suites:**
  - `tests/in_memory_repository_test.cpp` — runs the shared contract twice in one process (also demonstrates the per-run delta accounting), plus an InMemory-specific check that it accepts and round-trips `TimePoint::min()`/`max()` (no timestamp-range bound).
  - `tests/sqlite_repository_test.cpp` — shared contract plus SQLite-only properties: persistence across destroy+reopen, all six statuses survive reopen, embedded-NUL round-trip, removal survives reopen, corrupt status → `StorageError`, future schema version → `StorageError`, unusable DB path → `StorageError`, write failure → `StorageError`, and rejection of `TimePoint::min()`/`max()` as outside R.
- The shared suite deliberately **excludes** implementation details (persistence, error types, restart survival); those are adapter-specific and live in the SQLite suite.

---

## 10. Findings and open questions

### 10.1 [ARCHITECTURE] Interface ownership vs. CMake dependency graph — RESOLVED

> **Historical context (the pre-resolution finding).** The text below was verified against the *original* `CMakeLists.txt` and sources, before `adr_repo_api` existed. It is retained verbatim in spirit so the rationale for the fix stays on record; only its tense was adjusted to mark it as the state that has since been changed. It is explicitly **distinguished** from the current architecture, which is described in **Resolution** below.

**Observation (then):**

- The interface `adr::repo::TaskRepository` was declared in `src/repo/task_repository.hpp`, which depends only on `core/task.hpp`. The header was not itself compiled as a translation unit nor listed as a target source; it was located alongside the InMemory implementation's source files.
- `adr_sqlite_repo` implemented that same interface (its header does `#include "repo/task_repository.hpp"`), but its declared dependency was **`adr_core` (PUBLIC) + `SQLite::SQLite3` (PRIVATE)**. It did **not** depend on `adr_repo`.
- `adr_sqlite_repo` found `task_repository.hpp` only **transitively**, through `adr_core`'s `PUBLIC` include directory (`src`).

**Consequence (then):** the compiler **did** verify virtual-signature conformance — `SQLiteTaskRepository` derives from `TaskRepository` and marks the operations `override`, so a signature mismatch was a compile error. What was **not** enforced was architectural **ownership**: `adr_sqlite_repo` did not declare a dependency on `adr_repo`, the target that owned the interface; it found `task_repository.hpp` only transitively through `adr_core`'s `PUBLIC` include path. So "one contract, interchangeable implementations" was enforced at the **test** level, not at the **build/dependency** level, and the interface was not encapsulated in a target that implementers were required to link against. If the interface's owner changed or the header moved, `adr_sqlite_repo` could keep compiling against a stale interface rather than failing via a declared dependency.

**Severity (then):** medium. It did not affect current correctness (the build compiled and all suites passed), but it meant "one contract, interchangeable implementations" was a documentation/test guarantee rather than a structurally enforced one.

**Recommended direction (then):** record the mismatch now and, if a structural fix was later adopted, choose one declared-dependency-based option — e.g. make `adr_sqlite_repo` depend on `adr_repo`, or introduce a dedicated interface target — rather than moving the header into `adr_core` (the domain model and the storage abstraction are different responsibilities). Do not change CMake without approval.

---

**Resolution:**

The mismatch was resolved by **ARCH-PROPOSAL-006**, approved by the Project Owner on **2026-12-02** (authorization authority: Project Owner, per ADR-STD-001 §10.1). **Option C** was adopted:

- A dedicated **`adr_repo_api`** INTERFACE target now represents the architectural ownership of the `TaskRepository` abstraction and its error types — i.e. architectural ownership expressed through a CMake target, not a relocation of the physical header (which stays in `src/repo/`). It is header-only (no translation unit) and is implemented by **neither** concrete adapter.
- Both concrete adapters depend on it: **`adr_repo`** and **`adr_sqlite_repo`** each link **`adr_repo_api` PUBLIC**.
- **`adr_repo_api`** re-exports the domain via **`adr_core` INTERFACE**.
- **`SQLite::SQLite3`** remains **PRIVATE** to `adr_sqlite_repo`.
- **Include directives and the physical header layout are unchanged.** The abstraction header is still reachable through the shared `${src}` include root; the new declared-dependency edge now expresses ownership at the build/dependency level, not only at the test level.
- **Mechanical include encapsulation** (the possible include-style refactor in the original proposal §8.3) remains **deferred** and is explicitly out of scope of this finding's resolution.

The compiler continues to verify virtual-signature conformance (unchanged); the architectural **ownership** gap that was previously unenforced is now declared in the build graph.

**Verification:**

The resolution was implemented and verified with a clean, out-of-tree build located outside the repository:

- **CMake configure completed successfully.** A pre-existing CMake *author/deprecation* warning about `SQLite::SQLite3` (the package suggests `SQLite3::SQLite3`) may appear; it is unrelated to this change and to compiler diagnostics, and is not a build error.
- **Build completed** with the specified compiler flags `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`: **zero compiler warnings, zero errors**; all targets built.
- **CTest: 3/3 passed.**
- **`adr_tests`: 251/251 checks passed.**
- The shared repository contract passed for **both** adapters (`adr_repo_tests` and `adr_sqlite_repo_tests`).
- The CMake dependency graph was inspected (`cmake --graphviz`) and confirms: `adr_repo_api` is an **Interface Library**; `adr_repo_api → adr_core` is **Interface**; `adr_repo → adr_repo_api` and `adr_sqlite_repo → adr_repo_api` are **Public**; `adr_sqlite_repo → SQLite::SQLite3` is **Private**; there is **no** edge between the two concrete adapters; and the `adr` application does **not** depend on `adr_repo_api`.
- The declared ownership now matches the actual build graph.

**Status of this finding: RESOLVED.** This resolution does **not** advance ADR-CONTRACT-001's overall lifecycle status: it remains **Review**, pending independent Project Owner approval and conformance verification of the whole contract (see the document header and §12).

### 10.2 [CLOSED] Repository copy/move is adapter-specific
`InMemoryTaskRepository` is copyable/movable; `SQLiteTaskRepository` is neither (one object owns one connection). The common contract deliberately leaves repository copy/move semantics adapter-specific and does **not** require a repository object to be copyable. A consumer should work through a reference or pointer to `TaskRepository`, not rely on copying a concrete implementation. No divergence is a contract risk because copyability is never promised by the common contract.

### 10.3 [CLOSED] Timestamp range is now a common range
Resolved by defining the common representable range **R** in §3.1: exact timestamp preservation is a common guarantee for all TimePoints in R, and timestamps outside R may be rejected with `StorageError` by any adapter. On this platform the domain's `system_clock` runs at microsecond resolution, so R (about ±292 years from the epoch) is strictly *smaller* than the domain's full TimePoint range — `TimePoint::min()`/`max()` (~±292,000 years from the epoch) lie outside R and are rejected by the SQLite adapter while InMemory accepts them. The SQLite int64-nanosecond representation is the adapter's mechanism for realizing R, not a separate adapter-specific limit; the resulting adapter divergence is documented in §8 and covered per-adapter in the test suites.

### 10.4 [NOTE] Concurrency is unsupported, so no concurrency tests exist
Because neither adapter guarantees thread-safety, there are intentionally no concurrency tests. If thread-safety were ever added, §6.5 and the verification strategy would need to change.

### 10.5 [OPEN] Strong exception safety for `save` is source-verified, not runtime-tested
§6.2 now makes the strong exception guarantee (prior state fully preserved on a throw) a **common** guarantee for both adapters, and C14 records that it is verified by source inspection only. Neither the shared contract nor the per-adapter suites runs a test that **forces a throw during `save`** to observe the prior state is preserved. Exercising that path requires injecting a failure (e.g. a throwing allocator, or a `Task` whose copy-assignment throws mid-assignment), which is fragile and implementation-specific. This is a test-infra gap, not a contract defect — the guarantee is established by the §6.2 argument and by the SQLite adapter's atomic upsert — but it should be confirmed with a dedicated fault-injection test if such infrastructure is later added.

---

## 11. Contract-to-test coverage matrix

Legend: **Shared** = `tests/repository_contract.hpp`; **IM** = `tests/in_memory_repository_test.cpp`; **SQ** = `tests/sqlite_repository_test.cpp`; **Inspect** = verified by source inspection, not a runtime test. "—" = not covered.

| # | Common guarantee (this contract) | Source | Status |
|---|----------------------------------|--------|--------|
| C1 | `save` stores all fields; `get` returns them exactly | Shared | ✓ both |
| C2 | `get` → `nullopt` for missing; never throws on absence | Shared | ✓ both |
| C3 | `save` is full-replace upsert by ID | Shared | ✓ both |
| C4 | `remove` true if existed, false otherwise; idempotent | Shared | ✓ both |
| C5 | `get` after `remove` → `nullopt` | Shared | ✓ both |
| C6 | Timestamps not replaced by save-time; microsecond precision kept | Shared | ✓ both |
| C7 | All six statuses + `statusText` preserved | Shared | ✓ both |
| C8 | Copy isolation (mutate returned copy doesn't affect repo) | Shared | ✓ both |
| C9 | `save` takes a copy; doesn't modify caller's `Task` | Inspect | ✓ structural — `const Task&` parameter, no stored reference; not a runtime-asserted guarantee |
| C10 | Repository does not generate/modify timestamps | Shared | ✓ both |
| C11 | No field-level mutation API | Inspect | ✓ structural (no such methods) |
| C12 | Corrupt stored data → `StorageError`, not silently normalized to `Pending` | SQ | ✓ SQ only — InMemory has no corruption path |
| C13 | Timestamps near R boundary (inside R) preserved exactly | Shared | ✓ both |
| C14 | `save` provides strong exception guarantee (prior state preserved on throw) | Inspect | ~ source-only — §6.2 argument; no runtime test forces a throw during assignment |
| A1 | InMemory does **not** survive restart | — | — (correctly not a common guarantee; optional IM-specific negative test) |
| A2 | SQLite persists across destroy+reopen | SQ | ✓ |
| A3 | All six statuses survive reopen | SQ | ✓ |
| A4 | Embedded NUL in id/description round-trips | SQ | ✓ |
| A5 | Removal survives restart; sibling survives | SQ | ✓ |
| A6 | Corrupt stored status → `StorageError`, not `Pending` | SQ | ✓ |
| A7 | Future schema version → `StorageError` at construction | SQ | ✓ |
| A8 | Unusable DB path → `StorageError` at construction | SQ | ✓ |
| A9 | Write failure → `StorageError` | SQ | ✓ (best-effort; skipped if dir not actually restricted) |
| A10 | SQLite rejects `TimePoint::min()`/`max()` (outside R) → `StorageError` | SQ | ✓ |
| A11 | InMemory accepts/round-trips `TimePoint::min()`/`max()` (no range bound) | IM | ✓ |

---

## 12. Proposed changes to existing tests

> **Status (narrow re-evaluation pass):** **P1 (InMemory exception safety)** has been **corrected**: the common contract now requires the **strong** exception guarantee for `save` (was "basic"); §6.2/§6.3/§8.1 document that InMemory's `insert_or_assign` provides the strong guarantee because `std::string`/`std::unordered_map` are strong and, for an existing key, the incoming id equals the stored id so a failed assignment reverts to the full previous state. **P0 (textual range)** has been **refined**: the combined-record limit is removed (redundant given the individual limits), out-of-range behavior is stated to be adapter-specific and outside the common contract, and the SQLite support of the common range is documented as an explicit platform/build assumption rather than a universal guarantee. No test files were changed.

### P1. Upsert replaces status too (valuable, reliable) — **APPLIED**
The shared upsert case (T-2) now re-saves the same ID with a different **status** (`Blocked`), **description**, and **both timestamps** via `Task::reconstitute`, and asserts all four fields are replaced. `reconstitute` (not `transitionTo`) is used so `modifiedAt` is not bumped to `now()`. This applies to both adapters and runs in the shared contract.

### P2. Remove-with-embedded-NUL id (valuable, reliable)
The NUL test (§4 in the SQLite suite) covers `save`+`get` with a NUL id but not `remove`.
- Proposed: after saving a task with a NUL id, assert `remove(nulId) == true` and `get(nulId)` is `nullopt`.

### P3. `get`/`remove` failure path → `StorageError` (valuable, moderate feasibility)
The suite covers save-failure (A9) but not read/delete failure.
- Proposed: induce a read/delete error (e.g. point the adapter at a database file that is truncated/corrupt so a `SELECT`/`DELETE` returns an error) and assert `StorageError`.
- **Feasibility caveat:** reliably inducing a mid-query SQLite error without disturbing the schema-version path is fiddly; a truncated-page file may instead be rejected at open time (already covered by A7-style checks). Evaluate on-platform before committing to this.

### P4. Timestamp range boundaries — **partially applied**
The SQLite `toNanos`/`fromNanos` range and sub-nanosecond checks are not fully exercised. Now that the common range **R** is defined (§3.1), the boundary is testable through the public `Task` API: `TimePoint::min()`/`max()` are constructible (they are the extremes of `system_clock`'s own range) but lie far outside R on this microsecond-resolution platform (~±292,000 years from the epoch). **Applied:** the SQLite suite now asserts `save(TimePoint::min()/max())` throws `StorageError` (outside R); the InMemory suite asserts they round-trip (no range bound) — documenting the R boundary from both sides. **Deferred:** sub-nanosecond precision checks remain deferred, because this microsecond-resolution platform cannot construct sub-nanosecond `TimePoint` values; exercising them would require unit-testing the conversion in isolation (exposing internals).

### P5. (Optional) InMemory negative persistence test
Assert that a fresh InMemory repository does not see a task saved by a destroyed one. Low value (this is expected, not a shared guarantee); included only for completeness.

---

## Appendix — Terms

- **Common contract / shared contract:** properties guaranteed by *every* implementation of `TaskRepository`.
- **Adapter-specific:** properties of one implementation only; explicitly excluded from the common contract (§8).
- **Full-replace upsert:** `save` with an existing ID overwrites *all* stored fields with the passed `Task`'s state.
- **Copy isolation:** the object returned by `get` is a copy; mutating it does not affect the repository.
- **Supported interface (ADR-STD-001):** an interface with a documented contract (Tier 2 or Tier 3). `TaskRepository` is Tier 2 here.

---

*Review — submitted for Project Owner approval and conformance verification.*
