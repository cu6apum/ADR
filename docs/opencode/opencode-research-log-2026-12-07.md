# OpenCode Research Log — ADR

**Date:** 2026-12-07  
**Research baseline:** `anomalyco/opencode` commit `736eee925684b26e042bfbd55df105dc49ea63d6`  
**Purpose:** Evaluate OpenCode as a source of mature implementation mechanisms and/or a replaceable execution runtime for ADR. This is research, not an ADR architecture decision.

## 1. Governing objective

ADR is an independent autonomous engineering system. It organizes existing models, tools and compute resources into a governed engineering team. It retains its own Orchestrator role, Task lifecycle, authority model, independent quality control and Owner acceptance. OpenCode is an existing engineering system to study and potentially use as an execution capability; it is not the architecture ADR is building.

The central question is how to benefit from OpenCode's mature implementation without allowing OpenCode's internal concepts or lifecycle to become ADR's governing model.

## 2. Non-negotiable distinctions

- ADR Task is not an OpenCode Session.
- ADR Orchestrator is not an OpenCode parent agent or server.
- OpenCode permission checks are not ADR authority.
- OpenCode result integration is not ADR independent quality control.
- OpenCode's BlobStore is not automatically ADR Artifact / Stored Object Storage.
- OpenCode server is a runtime host, not ADR's Orchestrator.

## 3. Research already completed

All findings below are pinned to the baseline commit above, unless a later entry explicitly changes it.

### 3.1 Intellectual Work

Inspected context assembly, model request, runner, agent profiles, subagents, background results and tests.

Findings:
- Context is assembled from Session/workspace, Agent/model, permissions, tools, instructions, skills, references, MCP and session history.
- Runner streams model output, executes tool calls, handles cancellation, handoff, retries and compaction.
- Agent is a profile/mode/configuration, not necessarily a long-running process.
- Subagents use fresh child Sessions and explicit parent-supplied context.
- Background work has durable identity and parent/child lineage; results are delivered to the parent for interpretation.
- Parent interpretation is not independent QC.
- Useful patterns: explicit task package, fresh context, durable delegation identity, Outbox/Inbox delivery, descendant tracking and evidence preservation.

### 3.2 Tools, integrations and trust boundaries

Inspected tool contracts/runtime, hooks, permission policy, managed policy and MCP integration.

Findings:
- Tool contract separates typed input/output, model-facing content, machine output and UI metadata.
- Request-scoped snapshots stabilize the tool definition/executor view presented to the model.
- Permission outcomes include allow/ask/deny; unattended unresolved asks fail closed.
- Discovery is not authorization. Plugin governance is not a sandbox for arbitrary plugin code.
- MCP is a capability/context integration protocol, not an authority model.
- Lost replies must not trigger blind retries where external side effects may already have occurred.

### 3.3 State, persistence and recovery

Inspected SQLite database/migrations, Bus, Session store, Inbox, execution claims, Jobs, restart recovery and BlobStore.

Findings:
- OpenCode uses several coordinated mechanisms, not one generic persistence abstraction: SQLite operational state, ordered event log/replay, projections, Inbox/Outbox, recovery descriptors and content-addressed blobs.
- Event payload retention is configurable and defaults off in the inspected configuration; do not describe the system as fully event-sourced.
- Inbox admission and promotion to visible messages are distinct and transactionally managed.
- Execution claims are durable before work starts; startup recovery identifies orphaned claims.
- Jobs combine durable rows with process-local execution scopes and typed recovery descriptors.
- Recovery is at-least-once. External side effects require operation-specific reconciliation/idempotency.
- BlobStore stores content-addressed bytes and references tied to Session/message context; it is not a general artifact/provenance store.

### 3.4 System architecture and lifecycle

Inspected workspace packages, server composition root, server process, CLI, protocol, clients and app runtime.

Findings:
- OpenCode is a server-centred multi-interface application.
- Server composition root constructs a broad Core service graph.
- CLI interactive mode connects to an explicit, standalone or managed server; TUI is a client.
- Embedded hosting uses the same service graph without owning a listener; embedder owns access control and lifecycle.
- Browser UI, desktop, TUI, SDK and other clients interact with the server/runtime.
- The server is a host/composition root, not an intelligent Orchestrator equivalent.

### 3.5 Coupling analysis

Inspected composition root, Session store/execution, Jobs, Inbox, Bus, database and restart recovery.

Findings:
- Session, Jobs, persistence, Bus, BlobStore and recovery are deeply interconnected through shared DB/event/session lifecycle.
- Selectively extracting Session/Jobs/Persistence/Recovery as independent modules is likely to require substantial adaptation.
- Whole-runtime hosting is structurally easier than extracting these subsystems independently.
- Provider adapters, tool contracts/hooks, MCP, context assembly patterns, recovery patterns and transaction/migration practices remain selective reuse candidates, subject to dependency and license audits.
- Core and Server packages were found declaring MIT in the inspected manifests; this is not a complete transitive/optional dependency or runtime-asset license audit.

## 4. Integration alternatives

### Path A — hosted OpenCode runtime

Run OpenCode as a separate process/service or host it embedded. Its internal Session, Job, persistence and recovery remain OpenCode-owned. ADR communicates through an adapter and retains Task, authority, QC and acceptance.

Advantages: quickest access to integrated mature execution capabilities; avoids prematurely rebuilding Session/Job/recovery stack.

Costs/risks: strong runtime coupling; two state models; adapter and lifecycle integration; upgrades may affect a broad service graph; OpenCode concepts may leak into ADR unless boundary is strict.

### Path B — selective reuse

Port/adapt selected mechanisms or depend on selected packages while keeping ADR's own runtime and state model.

Advantages: stronger control over ADR boundaries and state ownership; smaller operational dependency if selection is genuinely narrow.

Costs/risks: extraction difficulty; internal package coupling; maintenance of adaptations/forks; upstream divergence; slower delivery; possible duplication of runtime concerns.

### Path C — Hybrid (working hypothesis only)

Start with OpenCode as a replaceable execution backend behind a narrow ADR-owned boundary. Reuse mature mechanisms selectively where they are separable and where the long-term ownership case is clear. Do not commit to migrating internals in advance.

This is not yet an architectural decision. It is the leading hypothesis to test against operational feasibility and ownership cost.

## 5. Preliminary boundary responsibilities

ADR owns:
- Task identity and lifecycle;
- engineering intent, decomposition and coordination;
- authority and approval decisions;
- independent QC and evidence sufficiency;
- Owner-facing acceptance and accountability;
- durable mapping between ADR work identity and external execution identity.

OpenCode may own, within a bounded execution assignment:
- its Session and internal conversation state;
- model/provider interaction;
- its tool execution runtime and MCP connections;
- internal background jobs and recovery;
- its runtime persistence.

The adapter must translate requests/results and preserve correlation, cancellation and failure semantics. It must not silently promote OpenCode state changes into ADR Task transitions.

## 6. Current research question

Before choosing Path A/B/C, establish whether OpenCode can operate as a controllable, preferably headless execution backend in the ways ADR needs.

The next investigation is a feasibility study of **separate-process hosting versus embedded hosting**, focusing on:
1. startup/readiness/shutdown ownership;
2. authentication and access-control boundary;
3. session creation and prompt submission API;
4. stable identity/correlation for requests, Sessions and background work;
5. observation of progress and retrieval of results;
6. cancellation and restart/recovery behavior;
7. workspace/project isolation and concurrent independent work;
8. whether these capabilities can be used without adopting OpenCode's UI or its user-centric workflow.

Do not design ADR APIs or change ADR documents during this study. First document what OpenCode actually provides, what must be adapted, and what remains unverified.

## 7. Research discipline

At each substantial checkpoint record:
- exact OpenCode commit/ref and inspected paths;
- verified implementation facts, separate from inference;
- architectural implications for ADR;
- open questions and confidence;
- the next narrow research action.

At the beginning of a new session, read this log and the latest detailed research artifacts before proceeding. At the end, update this log and create a dated snapshot if the findings materially change.

## 8. Related research artifact

Detailed coupling analysis: `opencode-coupling-core-server-session-jobs-persistence-2026-12-07.md`.

## 9. Hosting feasibility checkpoint — 2026-12-07

Detailed report: `opencode-hosting-feasibility-2026-12-07.md`.

New verified finding: there are three distinct hosting/integration surfaces, not just embedded versus HTTP:
- Standalone HTTP server (`opencode serve`).
- Embedded route/runtime hosting (`createEmbeddedRoutes`).
- ACP agent over stdio (`opencode acp`), which internally bridges ACP to OpenCode's own Session runtime.

Important details:
- `opencode serve` is a real separate-process HTTP runtime, normally bound to loopback, password-protected with Basic auth, with readiness reported through `/api/info`.
- `opencode serve --stdio` is only a bootstrap/supervision mode: it prints a JSON URL and stays alive until stdin closes. It is not JSON-RPC over stdio.
- HTTP Session creation and prompt submission support caller-supplied idempotency identities. Prompt submission acknowledges queueing, not completion.
- HTTP SSE event feed is explicitly volatile; disconnects can lose events. The experimental wait endpoint only waits for the Session to stop running in the current server process. Adapter recovery must query state/messages rather than trust the stream as durable truth.
- `opencode acp` exposes session lifecycle, prompt, cancel, progress notifications, and permission interaction over NDJSON JSON-RPC. It maps ACP Session IDs directly to OpenCode Session IDs.
- ACP permission asks are forwarded to the ACP client, which must respond. This is a potential authority integration point, but ADR must supply its own policy and must not treat ACP permission as ADR authority.
- Embedded routes reuse the same broad service graph, have no listener or Basic auth, and leave access control/lifecycle to the embedder. This reinforces the preference to investigate process isolation first.

Updated working hypothesis: compare HTTP and ACP as separate-process boundaries before considering embedded hosting. ACP is a serious candidate, not yet selected; it is an agent-client/editor protocol, not an ADR task/engineering protocol.

Next: investigate concurrency, workspace isolation, cancellation, and crash/restart reconciliation for HTTP and ACP; then define the minimum guarantees an ADR adapter can safely provide.

## 10. Concurrency/workspace/recovery checkpoint — 2026-12-07

Detailed report: `opencode-concurrency-recovery-2026-12-07.md`.

New findings:
- SessionRunCoordinator serializes/joins same-Session execution and allows different Session IDs to run concurrently. This is process-local, not distributed ownership.
- Session execution is routed through the Session's Location, but the concurrency key is Session ID, not directory. Different Sessions sharing a directory are not mutually excluded by this coordinator.
- OpenCode has explicit Git worktree support, but worktree creation is a separate operation; Session creation does not automatically isolate a workspace. ACP additionalDirectories are grants, not filesystem isolation.
- HTTP interrupt acknowledges interruption before cleanup settles; `/wait` is experimental. ACP cancel also has bounded drain/abandon behavior. Cancellation request, accepted interrupt and settled execution must remain distinct.
- Durable execution claims plus startup recovery provide at-least-once continuation with bounded retries (default 10). Managed server ownership prevents concurrent recovery owners for one DB; unregistered servers sharing the DB do not run the sweep.
- Important clarification: global `/api/event` SSE is volatile, but there is also an experimental durable per-Session event-log endpoint (`/api/experimental/session/:id/log`). Its retention guarantees and relationship to configurable Bus payload persistence remain to be checked.

Next: inspect result/evidence representation, child result delivery through ACP/HTTP, permission lifecycle/unattended operation, and durable Session log retention. Then build a capability coverage matrix for the minimum ADR execution assignment.

## 11. Result/evidence/permission checkpoint — 2026-12-07

Detailed report: `opencode-result-evidence-permissions-2026-12-07.md`.

New findings:
- HTTP Session messages expose a richer stored transcript: user input/attachments, assistant text/reasoning, model/agent, tool calls and states, structured tool content/metadata, shell results, usage/errors and some snapshot/file metadata.
- ACP streams text/reasoning/tool/diff/child-status updates, but the final prompt response is primarily stop reason and usage. Durable transcript/evidence retrieval still points back to OpenCode Session messages over HTTP/SDK.
- ACP child-session progress is partly exposed through an OpenCode-specific extension; it is not an ADR task/result contract.
- HTTP supports Session permission rulesets and explicit pending permission create/list/get/reply endpoints. ACP forwards permission asks to its client; the inspected ACP `session/new` path does not pass the same per-Session ruleset. A headless ACP client must implement permission decisions; unattended behavior cannot be left implicit.
- Critical event-log nuance confirmed in code: Bus `persist` defaults false and controls durable event-payload retention. With it off, sequence/projections advance but historical event payloads are not available for replay. The experimental Session log endpoint therefore is not automatically a retained audit history. Session message storage remains separately queryable.

Current leaning: HTTP is richer for authority integration and transcript/evidence inspection; ACP is cleaner for streaming agent-client interaction. A combined ACP+HTTP approach is possible but adds complexity. Do not choose until the minimum ADR execution-assignment contract is mapped against both.

Next: formulate that minimum contract at responsibility/guarantee level (not API/class design), then score coverage/gaps for HTTP, ACP and combined transport. Identify the smallest feasibility spike.

## 12. Minimum execution-boundary synthesis — 2026-12-07

Detailed matrix and proposed feasibility criteria: `opencode-adr-execution-boundary-matrix-2026-12-07.md`.

The minimum assignment lifecycle is now framed at responsibility level: admit, prepare isolated workspace, execute, observe, control/cancel, reconcile, retrieve evidence, close out. ADR retains Task/authority/assignment decisions/evidence/QC/acceptance; OpenCode owns its Session/runtime internals; an adapter translates and reconciles without changing ADR Task state.

Protocol comparison:
- HTTP currently covers more of ADR's required control surface: caller-supplied idempotency identities for Session and prompt, per-Session permission rules, direct message/tool evidence retrieval, explicit interrupt and Session lifecycle.
- ACP offers useful live interaction and child updates, but its prompt identity is less caller-controlled, its `session/new` does not pass the same per-Session permission ruleset, and its final prompt response is not the full durable transcript.
- Combined HTTP+ACP may work but adds dual-protocol complexity without yet demonstrating enough benefit.

Working experiment selection: test a separate OpenCode process via HTTP first. This is not a final architecture decision. The smallest spike uses one dedicated Git worktree, caller-generated Session/message IDs, restrictive Session permissions, bounded task, progress observation, message/tool evidence retrieval, interrupt/settlement, controlled restart/reconciliation and evidence preservation.

Next: specify the harmless controlled test scenario, verify runtime configuration and current API/CLI details at the pinned revision, and perform transitive dependency/license review before running the spike. No ADR modifications.

## 13. License scope checkpoint — 2026-12-07

Preliminary scope report: `opencode-license-scope-2026-12-07.md`.

Confirmed: root and inspected first-party packages (`core`, `server`, `protocol`, `client`, `cli`) declare MIT at the pinned revision. This is not a transitive or artifact-level license clearance.

The runtime closure includes provider/MCP integrations, SQLite/platform packages, PTY/native filesystem components, image/WASM support and other dependencies. CLI closure is broader because it includes TUI/terminal dependencies and platform-specific binaries. Root workspace contains numerous patched third-party packages. Optional/peer dependencies and actual bundled assets must be accounted for if included in the target artifact.

Next license step is artifact-specific: first choose the deployment form for the feasibility spike (official binary vs package/custom host), then scan the exact production dependency closure and inspect native/WASM/bundled assets and patches. No legal approval inferred from package-level MIT declarations.
