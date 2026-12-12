# OpenCode Hosting Feasibility — Separate Process, Embedded Runtime and ACP

**Date:** 2026-12-07  
**Repository:** `anomalyco/opencode`  
**Pinned revision:** `736eee925684b26e042bfbd55df105dc49ea63d6`  
**Status:** Research findings; no ADR decision and no ADR changes.

## 1. Executive result

OpenCode has at least three technically distinct integration surfaces:

1. **Standalone HTTP server** (`opencode serve`) with an HTTP API and event stream.
2. **Embedded server routes** (`createEmbeddedRoutes`) that reuse the same broad Core service graph but leave listener and access control to the host.
3. **Agent Client Protocol (ACP)** (`opencode acp`) over newline-delimited JSON-RPC on stdio. OpenCode implements an ACP agent and internally translates ACP session operations into its own HTTP client / Session runtime.

The third surface is a significant discovery. ACP may provide a more natural process boundary than integrating directly against the full OpenCode HTTP API, but it is an editor/agent interaction protocol, not an ADR engineering-task protocol. Its fit and authority implications need separate review.

**Current direction for investigation:** compare standalone HTTP API and ACP as external process interfaces first. Keep same-process embedded hosting as a secondary option because it exposes a large internal service graph and delegates security/lifecycle to the embedder.

## 2. Separate-process HTTP server

### Verified implementation facts

- `opencode serve` invokes `ServerProcess.run` in default, service or stdio mode.
- The server process starts the application runtime, configures its database and other services, launches the HTTP server and waits for readiness before reporting the server as ready.
- Default binding is `127.0.0.1`; a port may be supplied, otherwise the server selects a port from a range beginning at 4096.
- The server requires a password. If no password is configured, the CLI generates a random one. The HTTP server uses Basic authentication with username `opencode`.
- `GET /api/info` exposes server version, PID/hostname where available, connection URLs, temporary path and capabilities. During startup it can report readiness state.
- The CLI itself already supports connecting to an explicitly specified remote server URL and checks server health/version.
- `serve --stdio` is **not** the ACP protocol and is not a JSON-RPC API over stdio. It starts the HTTP server, prints a JSON object containing its URL to stdout, then keeps the process alive until stdin closes. This is a process-supervision/bootstrap mode.
- Service mode has its own registration and lifecycle handling; default foreground mode runs until interrupted/shut down.

### Implications

A separate OpenCode process is a real and supported hosting shape. ADR can own process startup/supervision and connect over HTTP without embedding OpenCode's Core service graph in ADR's process.

This gives a clearer failure and dependency boundary than same-process embedding, but it does not make the API an ADR-specific contract. ADR would still need an adapter, credentials management, version compatibility policy, process health monitoring and recovery coordination.

## 3. HTTP API execution surface

### Verified implementation facts

- Session creation: `POST /api/session`. A caller-supplied Session ID is idempotent: if it already exists, the existing Session is returned unchanged.
- Prompt submission: `POST /api/session/:sessionID/prompt`. A caller-supplied message ID is idempotent for retries in the same Session; reusing it in another Session or for another kind of item conflicts.
- Prompt submission returns when the message is queued, **not** when execution has completed.
- Completion can be observed through `POST /api/experimental/session/:sessionID/wait` or `session.execution.*` events; the response/message is then retrieved through message endpoints.
- The wait endpoint is explicitly experimental and waits for the agent to stop running in the current server process.
- Session list/get, message list/get, Inbox listing/cancellation, session deletion, session fork and other management endpoints are available.
- `GET /api/event` is an SSE event stream. Its protocol description explicitly says it is volatile: slow consumers can overflow/fail, and events during disconnection are missed.
- Session APIs accept an explicit location/directory. Location middleware supports multiple loaded directories/projects within the server runtime.

### Implications

The HTTP surface has useful primitives for stable correlation and asynchronous execution, but it does not itself give ADR a durable completion receipt. The event stream is an observation channel, not a durable source of truth. A robust adapter must recover from disconnects by querying Session/messages and checking active state, not assume it saw every event.

The idempotent Session ID and prompt message ID are useful for duplicate submission control. They do not solve exactly-once execution of arbitrary external side effects; OpenCode's own recovery semantics remain at-least-once.

The HTTP API is broad and versioned with OpenCode's application, so ADR should depend on a narrow subset rather than treat the entire API as its own stable contract.

## 4. ACP process interface — important candidate

### Verified implementation facts

- `opencode acp` starts a private standalone OpenCode server, creates an HTTP client to it, then connects an ACP agent implementation over newline-delimited JSON-RPC on stdin/stdout.
- The ACP agent registers handlers for initialize/authenticate; session new/load/list/delete/resume/close/fork; set config/mode; prompt; cancel; and an OpenCode-specific steering extension.
- ACP `session/new` creates an OpenCode Session at the requested working directory. ACP Session IDs are OpenCode Session IDs.
- ACP `session/prompt` is translated into OpenCode Session prompt/command/compaction operations. The bridge subscribes to OpenCode events and translates them into ACP session updates, permission asks and form elicitation.
- ACP `session/cancel` cancels the active turn; the implementation interrupts OpenCode execution and drains/settles outstanding event handling. Closing a Session has stronger behavior and can interrupt work that outlives the current turn.
- ACP initialization advertises support for loading Sessions, HTTP MCP servers, embedded context, images, additional directories, close/delete/fork/list/resume, and child-session updates through an extension.
- ACP session load checks that the requested working directory matches the Session's directory or project identity; it is not a free-form cross-project attachment.
- ACP permission asks are relayed to the ACP client. The client must answer them. The bridge maps the response back to OpenCode's permission response mechanism.

### Implications

ACP is a ready-made, process-isolated interaction surface with session lifecycle, streaming updates, cancellation and permission interaction. It may reduce the amount of bespoke HTTP orchestration ADR needs to write.

However:
- ACP Sessions still map directly to OpenCode Sessions; ADR Task remains separate.
- ACP assumes a client capable of handling permission prompts and user interaction. ADR would need to implement that client side and map permission requests to ADR's own authority policy.
- The protocol is oriented around an agent client/editor workflow, not arbitrary engineering orchestration, multi-agent team management or ADR evidence/QC semantics.
- OpenCode-specific extensions are present; avoid depending on them unless explicitly accepted.
- ACP is not proof that OpenCode can be treated as a generic headless worker with no interaction requirements. Permission/form elicitation behavior needs a deliberate policy.

**Assessment:** ACP deserves a focused follow-up investigation alongside HTTP. It may be the best initial transport boundary, but it cannot be adopted as ADR's authority or task protocol.

## 5. Embedded hosting

### Verified implementation facts

- `createEmbeddedRoutes()` calls the same `makeRoutes()` builder used by the server, but without a listener and without Basic authentication.
- The embedder owns access control and supplies/controls the host lifecycle.
- The same broad service graph is assembled, with optional service replacements.
- Embedded route options configure application/runtime services, database, event persistence, models, fetch, config, filesystem and other capabilities.

### Implications

Embedding is technically supported, but it is not a lightweight library integration. It brings the broad OpenCode service graph into the host process. The embedder must own authentication and lifecycle, and must accommodate the runtime's dependency/composition model.

For ADR, this increases process-level coupling and makes fault isolation, dependency conflicts, lifecycle coordination and upgrades harder. It should not be the default integration choice until a concrete advantage over a separate process is demonstrated.

## 6. Preliminary comparison

| Dimension | Separate HTTP process | ACP process | Embedded routes |
|---|---|---|---|
| Process isolation | Yes | Yes; ACP command owns a private server | No, same host process |
| Main contract | OpenCode HTTP API | ACP + OpenCode bridge behavior | Internal route/runtime composition |
| Session lifecycle | Explicit HTTP endpoints | Explicit ACP session methods | Host invokes route API |
| Progress | SSE, but volatile; query recovery needed | ACP notifications translated from runtime events | Host-defined observation |
| Cancellation | API/runtime operation; exact endpoint semantics require further check | Native ACP cancel plus bridge interrupt/drain | Host/runtime-specific |
| Permission interaction | OpenCode API permission workflow | Permission asks forwarded to ACP client | Embedder owns external access, internal policy remains |
| Coupling | Moderate at protocol level; API breadth/versioning | Moderate; ACP mapping and OpenCode-specific extensions | High internal coupling |
| ADR authority fit | Must be imposed by adapter | Must be imposed by ACP client/adapter | Must be imposed by host integration |
| Initial attractiveness | Strong | Strong; newly identified candidate | Lower unless needed for deployment constraints |

## 7. What is not established yet

1. Exact behavior and guarantees of HTTP interruption/cancellation endpoints under active tools and background descendants.
2. Whether multiple independent Sessions can execute concurrently without unwanted shared workspace/config/tool interference, and what isolation OpenCode guarantees.
3. How OpenCode handles workspace mutation conflicts when multiple Sessions target the same directory.
4. Whether ACP exposes enough execution output/evidence for ADR without depending on UI-specific assumptions or private extensions.
5. How permission asks, forms, and child-session events can be handled in unattended operation under an ADR authority policy.
6. Compatibility guarantees and versioning policy for the ACP implementation and OpenCode HTTP API.
7. Runtime/transitive dependency and packaged asset license audit.
8. Operational behavior across process crash/restart, including what can be queried to reconcile a submission whose response was lost.

## 8. Next research action

Investigate **concurrency, workspace isolation and cancellation/recovery** for both HTTP and ACP:
- Session execution coordinator and per-location runtime ownership;
- active-session claims and conflict handling;
- worktree support and filesystem isolation boundaries;
- HTTP interruption/cancel endpoints and ACP cancel semantics;
- what survives server restart and what must be reconciled by the caller.

Then make a capability/contract comparison: what an ADR-owned adapter can safely promise, what it cannot promise, and which protocol surface (HTTP or ACP) better supports the minimum ADR execution boundary.

No ADR design or implementation changes are authorized by this research.

## 9. Inspected paths

- `packages/server/src/options.ts`
- `packages/server/src/process.ts`
- `packages/server/src/routes.ts`
- `packages/server/src/handlers/session.ts`
- `packages/server/src/handlers/message.ts`
- `packages/protocol/src/api.ts`
- `packages/protocol/src/groups/session.ts`
- `packages/protocol/src/groups/event.ts`
- `packages/protocol/src/groups/location.ts`
- `packages/protocol/src/groups/server.ts`
- `packages/protocol/src/middleware/authorization.ts`
- `packages/cli/src/commands/handlers/serve.ts`
- `packages/cli/src/server-process.ts`
- `packages/cli/src/services/server-connection.ts`
- `packages/cli/src/commands/commands.ts`
- `packages/cli/src/commands/handlers/acp.ts`
- `packages/cli/src/acp/agent.ts`
- `packages/cli/src/acp/service.ts`
- `packages/cli/src/acp/sessions.ts`
- `packages/cli/src/acp/turn.ts`
- `packages/cli/src/acp/client.ts`
- `packages/cli/src/acp/capabilities.ts`
- `packages/cli/package.json`
