# OpenCode Concurrency, Workspace Isolation and Recovery

**Date:** 2026-12-07  
**Repository:** `anomalyco/opencode`  
**Pinned revision:** `736eee925684b26e042bfbd55df105dc49ea63d6`  
**Status:** Research findings, not an ADR decision.

## 1. Executive result

OpenCode supports concurrent execution of different Sessions within one server process, while serializing/coalescing execution for the same Session. This is a process-local coordination guarantee, not a distributed execution-ownership guarantee.

Workspace isolation is a separate concern. Sessions can target locations/directories, and OpenCode has explicit Git worktree management, but a Session does not automatically receive an isolated worktree. Multiple Sessions pointed at the same directory can therefore operate against the same working tree; the per-Session coordinator does not serialize them against one another.

Cancellation is an interrupt request, not a synchronous guarantee that all cleanup and external work has settled. Durable execution claims and restart recovery provide at-least-once continuation, not exactly-once side effects.

## 2. Concurrency model

### Verified implementation facts

`packages/core/src/session/run-coordinator.ts` implements `SessionRunCoordinator`:
- Execution is keyed by Session ID.
- Concurrent explicit resumes for the same key join the active execution.
- Repeated wakeups during an active execution are coalesced into a follow-up drain.
- Different keys can execute concurrently.
- Interruption stops the active execution and clears pending wakeups associated with the interrupted intent; cleanup settles asynchronously.
- `awaitIdle` waits until no execution remains for that key.

`packages/core/src/session/execution.ts` routes Session IDs to the selected Location's runner:
- The execution coordinator is process-local and global to that process.
- Session/runner/model/tool/permission/filesystem services are resolved through the Session's Location.
- A write-ahead execution claim is committed with the durable execution-start event before the drain begins.
- Terminal success/failure/user interruption releases the claim; shutdown interruption deliberately preserves it for restart recovery.

Tests in `packages/core/test/session-run-coordinator.test.ts` explicitly verify:
- same-key resumes join one run;
- distinct keys can be active simultaneously;
- repeated wakes coalesce;
- interruption and settlement windows are handled without losing later admissions.

### Implications

OpenCode provides concurrency across Sessions, but not mutual exclusion across Sessions sharing the same filesystem directory. The concurrency key is Session ID, not project, directory, branch, or worktree.

For parallel engineering tasks that edit source code, ADR should not infer filesystem isolation from Session separation. A dedicated working directory/worktree per concurrent editing assignment is the safer operating assumption.

## 3. Workspace and worktree isolation

### Verified implementation facts

- Location is directory-based. Session creation can specify a directory; runtime services such as tools, filesystem and model configuration are Location-scoped.
- OpenCode has explicit Worktree operations: list, create, remove and refresh.
- Worktree creation uses a project's configured strategy, source directory and optional branch/name/destination parent. The Git strategy invokes `git worktree create`.
- Worktree setup may run a project start/setup command after creation.
- Worktree operations require a local environment; they are not universally available in remote/worker runtimes.
- Worktree creation is a separate operation. The Session creation API accepts a location/directory; no inspected contract automatically creates a worktree for each Session.
- ACP `additionalDirectories` are parsed/granted directories associated with the Session. They are not equivalent to creating a separate Git worktree or isolating writes.

### Implications

A viable parallel-execution pattern exists: create a worktree, then create/use a Session whose location is that worktree directory. But ADR must orchestrate this explicitly, including worktree ownership, cleanup, branch/result integration and conflict handling.

Do not equate:
- different Session IDs with isolated filesystems;
- ACP additional directory grants with worktree isolation;
- a worktree with an independent integration/merge decision.

OpenCode's worktree feature is a useful execution mechanism, but ADR still owns task-level assignment, integration and QC.

## 4. Cancellation semantics

### HTTP API

`POST /api/session/:sessionID/interrupt`:
- Returns `{ interrupted: boolean }`.
- `false` means no active execution owned by this server process was interrupted.
- The implementation accepts the interrupt and returns without waiting for all cleanup/finalizers to settle.
- Optional `resume=true` resumes pending steering/control work while leaving queued next-turn messages parked.

`POST /api/experimental/session/:sessionID/wait`:
- Waits until the agent stops running in the current server process.
- Explicitly experimental and not covered by compatibility guarantees.

### ACP

- ACP `session/cancel` maps to the bridge's turn cancellation.
- The bridge interrupts OpenCode Session execution and attempts to drain event/permission handling for a bounded interval; if it does not settle, it abandons the remaining local event-consumption state.
- ACP Session close has stronger semantics than cancelling a prompt turn: it also handles work that may outlive the turn.

### Implications

ADR must distinguish at least three facts: cancellation requested, runtime acknowledged interruption, and execution/cleanup settled. Treating a successful interrupt response as proof that no process/tool/external side effect remains would be unsafe.

## 5. Recovery and duplicate execution

### Verified implementation facts

- A durable execution claim is written at start. It survives process death and graceful shutdown interruption.
- Startup recovery scans for Sessions whose claims were not released.
- Recovery attempts are durably counted before resumed execution; the default maximum is 10 for one turn. Exhaustion terminalizes the Session instead of allowing an infinite crash loop.
- Recovery assumes the prior owner process is dead. The managed-server protocol ensures a successor is spawned only after the incumbent is confirmed dead and a registration lock admits one managed server at a time.
- Unregistered servers sharing the database do not run the same recovery sweep.
- Recovery is explicitly at-least-once. Local coordination prevents concurrent drains within one process, but it cannot prove that an external side effect did not occur just before a crash.

### Implications

The supported operational assumption is one managed OpenCode server owner per database/runtime state, not multiple independent OpenCode processes concurrently sharing one database.

An ADR adapter must reconcile uncertain outcomes after transport/process failure. It must not blindly resubmit an assignment simply because the HTTP/ACP response was lost. Stable Session/message IDs help deduplicate admission; operation-specific side-effect reconciliation remains necessary.

## 6. Event observation and durable logs — clarification

There are two distinct mechanisms:

- General `GET /api/event` SSE is documented as volatile. A disconnect can lose events.
- `GET /api/experimental/session/:sessionID/log` is documented as an experimental durable Session event log. It supports reading after an exclusive sequence and optionally following live events.

This is better than relying only on the volatile global event stream, but the Session log endpoint is explicitly experimental. Its retention/availability guarantees and exact relationship to the configurable Bus event-payload persistence setting need further verification before ADR depends on it as a durable audit source.

## 7. Implications for the integration paths

| Concern | What OpenCode provides | What ADR must still own or verify |
|---|---|---|
| Parallel Sessions | Different Session IDs can run concurrently | Resource limits and workspace conflict avoidance |
| Same Session | Join/coalesce and per-Session execution ownership | Task-level concurrency policy |
| Filesystem isolation | Explicit Git worktrees | One-worktree-per-parallel-edit assignment policy; lifecycle and merge |
| Cancellation | Interrupt request and eventual cleanup | Distinguish requested/accepted/settled; escalate and reconcile |
| Restart | Durable claims and at-least-once resume | Idempotency/reconciliation of side effects |
| Event observation | Volatile global SSE; experimental durable Session log | Stable evidence contract and compatibility/retention assessment |
| Multi-process | Managed-server ownership protocol | Avoid unsupported shared-DB multi-owner deployment |

## 8. Current judgment

The separate-process route remains viable. OpenCode offers real concurrency and recovery machinery, but ADR must explicitly manage worktree isolation and must not mistake Session-level concurrency for safe parallel source editing.

ACP remains a promising client protocol, but its permission prompts and cancellation behavior require a deliberate ADR-side client/policy implementation. HTTP offers more direct control and access to experimental Session log APIs, but also requires more adapter logic.

No integration path is selected yet.

## 9. Next research action

Inspect ACP and HTTP result/evidence surfaces in detail:
- exact assistant message/tool-call representation and artifact/file references;
- child Session/subagent result delivery and whether ACP exposes enough of it;
- permission request lifecycle, including unattended behavior and denial;
- durable Session log event payloads and retention semantics;
- worktree assignment and cleanup behavior around interrupted/failed Sessions.

Then build a small **capability coverage matrix** for an ADR execution assignment: submit, observe, cancel, recover, retrieve evidence, isolate workspace, and report final status.

## 10. Inspected paths

- `packages/core/src/session/run-coordinator.ts`
- `packages/core/src/session/execution.ts`
- `packages/core/src/session/execution/restart.ts`
- `packages/core/test/session-run-coordinator.test.ts`
- `packages/core/src/worktree.ts`
- `packages/core/src/worktree/git.ts`
- `packages/schema/src/worktree.ts`
- `packages/protocol/src/groups/worktree.ts`
- `packages/protocol/src/groups/session.ts`
- `packages/server/src/handlers/session.ts`
- `packages/cli/src/acp/turn.ts`
- `packages/cli/src/acp/service.ts`
- `packages/cli/src/acp/sessions.ts`
