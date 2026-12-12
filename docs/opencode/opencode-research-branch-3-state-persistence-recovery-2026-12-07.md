# OpenCode Research --- Branch 3: State, Persistence & Recovery

**Date:** 2026-12-07\
**Repository:** `anomalyco/opencode`\
**Inspected revision:** `736eee925684b26e042bfbd55df105dc49ea63d6`\
**Scope:** durable state, SQLite storage, event publication/projection,
session inbox, background jobs, crash recovery, blobs and migrations.

> Research findings for the pinned revision. This is a comparative
> study, not an ADR design decision.

## 1. Executive summary

OpenCode does not rely on a single persistence mechanism. It combines:

1.  **SQLite as durable operational storage** --- sessions, messages,
    message parts, pending input, jobs, blobs, references and execution
    claims.
2.  **Durable Event Bus** --- per-aggregate sequence numbers,
    transactional projection updates, optional retention of event
    payloads, replay and log tailing.
3.  **Materialized operational projections** --- query-friendly current
    state, rather than rebuilding every screen from a complete event
    history on every read.
4.  **Inbox/Outbox patterns** --- durable pending input and durable
    delivery of background results.
5.  **Explicit recovery protocol** --- a durable write-ahead claim marks
    an in-flight session turn; startup scans orphaned claims and
    recoverable jobs.
6.  **Content-addressed blob storage** --- media bytes stored separately
    from message payloads and referenced by hash.

The central architectural observation: **durability is designed around
recoverable boundaries and explicit ownership, not around keeping every
process alive.**

## 2. Storage substrate

Primary implementation: - `packages/core/src/database/database.ts` -
`packages/core/src/database/migration.ts` -
`packages/core/src/database/storage-failure.ts` -
`packages/core/src/session/sql.ts` - `packages/core/src/job/sql.ts`

### 2.1 SQLite and runtime portability

The core Database service wraps SQLite through an Effect/Drizzle
abstraction. It supports: - filesystem-backed database paths; -
in-memory databases for tests/embedders; - injected SQL clients for
runtimes that supply their own storage, including Durable Object-style
storage.

For ordinary file-backed SQLite, bootstrap configures WAL, synchronous
mode, busy timeout, cache size and foreign keys. Database files and
WAL/SHM sidecars are restricted to owner-only POSIX permissions
(`0600`); Windows relies on inherited profile ACLs.

Bootstrap is serialized per database path so two instances opening the
same file do not race migrations. In-memory databases receive
independent locks.

### 2.2 Schema is operationally normalized

The schema separates: - Session metadata/state (`session_v2`); - message
headers (`session_message`); - message parts (`session_part`); - pending
input (`session_inbox`); - binary content (`blob`); - blob references
(`blob_ref`); - instruction state and content; - background job/outbox
rows (`job`).

Session messages have a per-session sequence with a unique index. Inbox
items have an enqueue sequence, also unique per session. Blob references
are tied to session/message identity and sequence.

This is more than a transcript table: the database records the state
needed to resume, coordinate, query and clean up execution.

### 2.3 Migrations

Migrations have stable IDs and a dedicated completion journal. Each
migration runs in a transaction, and its completion marker is written in
that same transaction. A failed migration therefore does not leave a
success marker.

The migration runner: - bootstraps a new database transactionally; -
imports legacy migration journal state; - rejects unknown legacy
timestamps rather than guessing; - serializes concurrent bootstrap for a
shared file; - handles SQLite and Durable Object transaction/foreign-key
differences explicitly.

The test suite covers legacy journal conversion, unknown migration
rejection and concurrent initialization.

### 2.4 Storage failures

SQLite failures are translated into storage-level messages for
conditions such as busy/locked, read-only, I/O failure, corruption, full
disk and inability to open. The abstraction avoids leaking
engine-specific error vocabulary to callers.

This does not make storage failures recoverable by itself; it makes them
recognizable and classifiable.

## 3. Durable Event Bus and projections

Primary implementation: - `packages/core/src/bus.ts` -
`packages/core/src/session/projector.ts` -
`packages/core/src/session/event.ts`

### 3.1 Per-aggregate sequencing

Durable events are assigned a sequence within an aggregate. The Bus
serializes durable publication for that aggregate and checks sequence
continuity, aggregate identity and ownership.

It can reject: - aggregate mismatch; - sequence gaps; - conflicting
replay; - event ID reuse at a different location/sequence; - replay
under a different owner when strict ownership is required.

This provides ordered event coordination at the aggregate boundary.

### 3.2 Transactional projection

A durable event publication runs inside a database transaction. Within
that transaction the Bus: 1. reads the current aggregate sequence/owner;
2. validates the event and sequence; 3. runs registered projectors; 4.
runs the optional local commit callback; 5. advances the aggregate
sequence; 6. optionally stores the serialized event payload.

Only after commit does it update routing state and notify durable
subscribers.

A projector failure or commit callback failure aborts the transaction
and publishes nothing. This is the key consistency guarantee: **the
event's operational projection and its local commit hook either commit
together or do not commit.**

The Session projector updates session/message/part/inbox projections.
Other subsystems can register their own projectors.

### 3.3 Important qualification: event retention is configurable

The Bus supports durable event log replay and tailing. However,
`persist` defaults to `false` in the inspected configuration unless
enabled by the host. Sequence tracking and transactional projectors
still operate.

Therefore do not describe this implementation as universally
event-sourced with a complete retained event history. The safer
description is:

**transactionally sequenced durable events with operational projections,
plus optional retained event payloads and replay.**

That distinction matters. The current state is not necessarily
reconstructed from a full event log on every boot.

### 3.4 Live events versus reliable log

The Bus distinguishes: - a volatile live subscription, which receives
events from now onward and loses continuity across disconnects; - a
durable aggregate log, which can replay historical events and then
follow new ones when persistence is enabled.

Consumers needing reliability combine historical log reading with live
wakeups. The implementation subscribes before reading history, then uses
a sync marker and sequence checks to avoid a gap between replay and live
delivery.

## 4. Session input Inbox

Primary implementation: - `packages/core/src/session/inbox.ts` -
`packages/core/src/session/sql.ts` -
`packages/core/src/session/projector.ts`

The Inbox stores pending user input and control items separately from
the visible message history.

### 4.1 Admission and promotion are separate

Admission writes a pending item through a durable event. The projector
stores the inbox row and records any blob references.

Promotion happens later at an execution boundary. The Inbox row is
deleted and the corresponding visible message is inserted as part of the
delivery event's projection transaction. This makes the transition from
pending input to visible conversation history atomic.

A pending row is therefore not simply another message with a status
flag.

### 4.2 Idempotency and conflict detection

Admission first reconciles by stable item ID: - if the same item is
already in the Inbox, it returns the existing record; - if it has
already been promoted into a message, that can also be recognized; - if
the ID belongs to a different session/type or conflicts with an
incompatible lifecycle state, it raises a lifecycle conflict.

A per-session keyed mutex serializes mutations. Database uniqueness
constraints provide a second line of defense.

This is a concrete example of making retries safe at the application
boundary without assuming the transport itself is exactly-once.

### 4.3 Queue versus steer

Input delivery has distinct modes: - `steer`: admitted input can be
consumed at a safe boundary during ongoing work; - `queue`: input waits
for the idle/input boundary.

Promotion rules are explicit. Steered work may take priority over
earlier queued prompts; a mid-turn boundary does not consume ordinary
queued input. Control items such as compaction or move have their own
ordering rules.

The Inbox also records `wake_on_restart` for selected items, so pending
delivery can wake a session after server restart.

## 5. Session execution claims and crash recovery

Primary implementation: - `packages/core/src/session/store.ts` -
`packages/core/src/session/execution.ts` -
`packages/core/src/session/execution/restart.ts`

### 5.1 Write-ahead execution claim

At turn start, the execution lifecycle publishes its Started event with
a commit callback that records a durable claim (`time_suspended`) in the
same transaction.

The claim means: **a turn is, or was, in flight**.

Terminal execution events release the claim and reset the resume
counter. Shutdown interruption deliberately preserves it. A process
crash, SIGKILL, isolate eviction or graceful restart therefore leaves
the same durable evidence: an in-flight turn without a terminal event.

This is a strong mechanism because recovery does not depend on a
shutdown hook successfully running.

### 5.2 Startup recovery

The restart service is explicitly invoked by the managed server at boot;
it is inert until called. It scans: - Sessions with surviving execution
claims; - durable background job records; - child/subagent
relationships; - pending inbox items marked to wake on restart; -
outstanding shell, image, video and Code Mode work.

It distinguishes active work owned by the current process from orphaned
work. It also identifies dead worker trees and avoids reviving sessions
whose owner/parent has disappeared.

The recovery sequence is deliberately ordered. Shell/tool outcomes and
killed-server leftovers are reconciled before recovered child agents are
started. Parents' resume budgets are charged before children can settle
and wake them.

### 5.3 Bounded retry, not infinite crash loops

The resume attempt count is durable and incremented before resumed
execution starts. The default maximum is 10 attempts for one turn.
Exceeding the budget terminalizes the execution instead of repeatedly
crashing on every restart.

The counter is per-turn: terminal completion resets it. A crash during
recovery cannot evade the budget because the increment is committed
before the resume.

### 5.4 At-least-once is explicit

The source comments state that recovery is **at-least-once**. Local
coordination prevents concurrent drains, but cannot prevent an external
side effect from having happened immediately before a crash and then
happening again after recovery.

The managed server also assumes the previous process is confirmed dead
before a successor sweeps the shared database. A registration lock
admits one managed server; unregistered servers sharing the database do
not perform the sweep.

This is an important limit, not a defect hidden behind an exactly-once
claim.

## 6. Background jobs and durable completion

Primary implementation: - `packages/core/src/job.ts` -
`packages/core/src/job/sql.ts` - `packages/core/src/job/recovery.ts` -
`packages/core/src/session/background-result.ts` -
`packages/core/src/session/subagent-completion.ts`

### 6.1 Process-local execution, durable background record

The Job service maintains an in-process registry for active fibers,
waiters, scopes and generations. Backgrounded recoverable jobs are also
written to the SQLite `job` table.

The row stores: - stable notification ID; - job ID and owner Session; -
optional child Session; - kind/title/status; - output/error; - typed
recovery descriptor; - timestamps.

The recovery descriptor is not merely a label. It carries enough
information to locate the session and resource-specific work to
reconcile or resume (for example shell identity/command, image/video
path, Code Mode run identity, or parent/child subagent identity).

A background record is written before its work is forked, so recovery
does not observe an unmarked background period.

### 6.2 Shutdown is not completion

When the Job service scope closes during server teardown, interruption
of the in-process fiber is not recorded as a terminal cancellation. The
durable job row remains `running` for the next server's recovery sweep.

Explicit caller cancellation is different: it settles the job as
cancelled and runs its cancellation cleanup before interrupting work.

This distinction prevents a routine server restart from falsely
reporting all background work as user-cancelled.

### 6.3 Completion delivery and acknowledgement

Background result delivery uses a durable outbox row keyed by
notification ID. The result is admitted into the parent Session Inbox;
after successful admission the outbox row is acknowledged/removed.

For parent wake-up, the implementation can mark the admitted synthetic
inbox item `wake_on_restart` and remove the outbox row in one database
transaction. If the server crashes before delivery/acknowledgement, the
pending outbox row remains available for replay on the next boot.

The delivery protocol therefore separates: - child execution
settlement; - durable recording of its result; - admission into the
parent Inbox; - acknowledgement/removal of the outbox record; - parent
wake-up.

This is reliable result transport, not independent verification of the
child's correctness.

## 7. Blob and media persistence

Primary implementation: - `packages/core/src/session/blob.ts` -
`packages/core/src/session/sql.ts`

Media bytes are stored in a blob table keyed by content hash. Messages
and inbox payloads hold references rather than repeatedly embedding
large binary payloads. A separate reference table tracks which
session/message uses each blob.

On read, references can be hydrated back into inline content. Clients
that fetch media separately can retain `media:` references and obtain
metadata through the media route.

If a referenced blob is missing, the system returns an explicit
`[media unavailable: ...]` placeholder rather than exposing a dangling
reference as if the content were available.

Blob reference updates are tied to message/inbox projection operations.
This is useful for integrity and lifecycle management, though it is not
a general-purpose artifact/provenance store.

## 8. What this architecture guarantees --- and what it does not

### Demonstrated guarantees

1.  Session turn start has a durable write-ahead claim.
2.  Terminal session events release that claim transactionally.
3.  Durable event sequencing and operational projection updates share a
    transaction.
4.  Inbox admission/promotion is idempotency-aware and
    lifecycle-checked.
5.  Backgrounded recoverable work is persisted before its fiber starts.
6.  Shutdown teardown is distinguished from explicit cancellation.
7.  Background result delivery survives a crash between settlement and
    parent admission.
8.  Restart attempts are durably bounded.
9.  Missing media is represented explicitly rather than silently treated
    as present.
10. Migration completion markers are transactionally coupled to
    migration execution.

### Explicit limits

1.  Recovery is at-least-once, not exactly-once.
2.  A lost process cannot always know whether an external side effect
    completed before the crash.
3.  Not every event payload is necessarily retained; durable event
    payload persistence is configurable and defaults off in the
    inspected Bus configuration.
4.  Process-local active-job registries and fibers are not themselves
    durable; recovery descriptors and database rows reconstruct only
    supported kinds of work.
5.  A durable job/result record does not establish correctness of the
    work.
6.  Blob storage does not provide a general derivation/provenance graph.

## 9. Candidate lessons for ADR

  -----------------------------------------------------------------------
  Mechanism               Assessment              ADR relevance
  ----------------------- ----------------------- -----------------------
  Durable execution claim Essential               Detect interrupted work
  before work                                     without relying on
                                                  shutdown hooks

  Explicit terminal       Essential               Make lifecycle
  release                                         completion observable
                                                  and recoverable

  Transactional event +   Strong candidate        Avoid half-committed
  projection + commit                             Task/execution state
  callback                                        

  Operational projections Candidate               Choose deliberately
  with optional event                             between audit log,
  retention                                       event sourcing and
                                                  current-state storage

  Durable Inbox with      Strong candidate        Separate Owner
  admission/promotion                             submission from
  distinction                                     accepted executable
                                                  work

  Stable IDs and          Essential               Safe retries and
  lifecycle                                       duplicate submission
  reconciliation                                  handling

  Outbox → Inbox result   Strong candidate        Recoverable
  delivery                                        delegated-work
                                                  integration

  Typed recovery          Strong candidate        Resume only work whose
  descriptors                                     recovery contract is
                                                  known

  Bounded restart         Essential               Prevent autonomous
  attempts                                        crash loops

  At-least-once semantics Essential               Never imply
  stated honestly                                 exactly-once side
                                                  effects

  Idempotency keys /      Essential               External operations
  reconciliation before                           need operation-specific
  retry                                           recovery

  Content-addressed blob  Candidate               Efficient immutable
  storage                                         content storage;
                                                  distinct from artifact
                                                  provenance

  Explicit                Strong candidate        Never silently degrade
  missing-content                                 evidence availability
  placeholder                                     
  -----------------------------------------------------------------------

## 10. Implications for ADR --- proposals, not decisions

1.  Distinguish **durable Task state**, **execution attempt state**,
    **messages/events**, **pending submissions**, **background jobs**,
    and **stored content**. They have different lifecycles and owners.
2.  A Task entering execution should leave durable evidence before the
    executor starts. A process crash must not erase the fact that work
    was in flight.
3.  Terminal state changes and execution-claim release should be one
    atomic lifecycle operation.
4.  Define recovery per execution kind. Do not resume arbitrary tools
    merely because a generic job row says `running`.
5.  Record stable operation IDs and typed recovery descriptors for
    recoverable external work.
6.  For non-idempotent operations, require reconciliation against the
    external system before retry. Where reconciliation is impossible,
    surface an ambiguous outcome to the Orchestrator/Owner.
7.  Keep delegated-result outbox delivery separate from QC. Delivery
    proves arrival, not correctness.
8.  Define whether ADR needs a retained event log, operational
    projections, or both. Do not call a system event-sourced if event
    payloads are not retained and replayed.
9.  Keep durable state ownership explicit, consistent with ADR Level 3
    §9.4. No executor, GUI or repository adapter should mutate Task
    lifecycle outside Task Management.
10. Preserve the separation between stored content and its
    references/provenance. A blob hash proves byte identity, not origin,
    authorship, derivation or approval.

## 11. Comparison with current ADR baseline

At the last verified ADR implementation baseline: - Task Domain and
repository adapters exist; - Task transitions are enforced in the Domain
entity; - SQLite repository persists Task records; - the
Application/Task Management control loop is not yet implemented; - no
durable execution claim, job recovery protocol, Inbox/Outbox, or general
Artifact Storage implementation was present in the reviewed code
baseline.

Architectural documents already establish important boundaries: - Task
Management controls lifecycle operations; - Repository owns Task
persistence/retrieval, not engineering authority; - persistence beyond
the repository is an execution-infrastructure concern; - state
crossing/outliving an element needs an explicit owner.

OpenCode therefore offers practical implementation mechanisms for later
ADR work, but it does not supply ADR's authority model, independent QC,
general Task coordination or learning architecture.

## 12. Sources

All links are pinned to the inspected revision:

-   [Database service and SQLite
    bootstrap](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/database/database.ts)
-   [Database migration
    runner](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/database/migration.ts)
-   [Storage failure
    classification](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/database/storage-failure.ts)
-   [Durable Event
    Bus](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/bus.ts)
-   [Session event
    projector](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/session/projector.ts)
-   [Session operational
    store](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/session/store.ts)
-   [Session schema and
    projections](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/session/sql.ts)
-   [Session
    Inbox](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/session/inbox.ts)
-   [Session execution
    lifecycle](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/session/execution.ts)
-   [Session restart
    recovery](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/session/execution/restart.ts)
-   [Session blob
    storage](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/session/blob.ts)
-   [Background Job
    service](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/job.ts)
-   [Job recovery
    descriptors](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/job/recovery.ts)
-   [Job
    table](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/job/sql.ts)
-   [Database migration
    tests](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/test/database-migration.test.ts)
-   [Job
    tests](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/test/job.test.ts)

------------------------------------------------------------------------

**Status:** Research complete for State, Persistence & Recovery. No ADR
files changed. All ADR implications remain proposals pending Owner
review.
