# OpenCode Research --- Branch 4: System Architecture & Lifecycle

**Date:** 2026-12-07\
**Repository:** `anomalyco/opencode`\
**Inspected revision:** `736eee925684b26e042bfbd55df105dc49ea63d6`\
**Scope:** package topology, dependency direction, process startup,
service composition, HTTP/API boundary, client surfaces, embedded
runtime, and request lifecycle.

> This is an implementation-oriented architecture map of the pinned
> revision. It distinguishes observed structure from interpretation. It
> is not an ADR design decision.

## 1. Executive summary

OpenCode is a **server-centred, multi-interface application**.

Its central runtime is not the CLI or the TUI. The server process
composes the application service graph, owns sessions and execution,
exposes a typed HTTP API and event stream, and coordinates persistence
and background services. CLI/TUI, browser GUI, desktop, SDK embedders
and remote clients are different ways to reach that runtime.

The system supports more than one deployment shape: - local managed
background service; - standalone server owned by a CLI invocation; -
explicit remote server; - stdio mode; - embedded HTTP/fetch handler
hosted by another runtime (including workerd/Durable Objects); -
SDK-created embedded host.

This is a significant architectural feature: **the same application
service graph can be hosted behind different process and transport
arrangements.**

## 2. Rough package structure

The following map is grounded in workspace manifests and inspected
imports at the pinned revision. It is a responsibility map, not a
complete dependency graph.

``` text
User / External Integrator
        |
        +--------------------+---------------------+
        |                    |                     |
       CLI                Browser GUI            Desktop
        |                    |                     |
       TUI                App (Solid)          Electron shell
        |                    |                     |
        +--------------------+---------------------+
                             |
                       Client / SDK
                             |
                    HTTP API + Event stream
                             |
                          Server
                             |
                  Application service graph
                             |
                           Core
                    /        |         \
                  AI      Integrations  Persistence
                 layer      / Tools       / Jobs
```

### Package responsibilities

  -----------------------------------------------------------------------
  Package                             Observed responsibility
  ----------------------------------- -----------------------------------
  `packages/cli`                      Command-line entry point, command
                                      dispatch, managed-service
                                      discovery/start/restart, TUI
                                      launch, standalone/stdio/server
                                      modes

  `packages/tui`                      Terminal user interface; launched
                                      by CLI and supplied with a server
                                      endpoint

  `packages/app`                      Browser GUI application and shared
                                      desktop renderer; manages server
                                      connections, data subscriptions and
                                      UI state

  `packages/desktop`                  Electron main process, native
                                      lifecycle, IPC, background service
                                      management, desktop integration

  `packages/server`                   HTTP server, API route composition,
                                      middleware, authentication, request
                                      handlers, server lifecycle

  `packages/core`                     Main application capabilities:
                                      sessions, execution, tools, agents,
                                      permissions, jobs, MCP, database,
                                      event bus, filesystem, workspace,
                                      providers and more

  `packages/ai`                       Model/provider abstractions and
                                      protocol/provider implementations

  `packages/protocol`                 Typed API groups, event
                                      definitions, shared protocol
                                      contracts and OpenAPI generation

  `packages/schema`                   Shared runtime schemas and
                                      domain-shaped data contracts

  `packages/client`                   Generated/typed clients and
                                      client-side integration layers
                                      (Promise, Effect, Solid)

  `packages/sdk`                      Programmatic creation/embedding of
                                      OpenCode and SDK-facing API

  `packages/plugin`                   Public plugin contracts and
                                      host/runtime integration

  `packages/util`                     Shared runtime/platform utilities,
                                      Effect layers, filesystem/process
                                      abstractions

  Other packages                      UI components, themes, session UI,
                                      Code Mode, browser plugin,
                                      simulation, HTTP API code
                                      generation, etc.
  -----------------------------------------------------------------------

### Important dependency observations

-   `server` depends on `core`, `protocol`, `schema`, `util`, and
    simulation.
-   `core` depends on `ai`, `schema`, `plugin`, `util`, and external
    runtime/integration libraries.
-   `protocol` depends on `schema`; it does not own business execution.
-   `client` depends on `protocol` and `schema`, and offers
    Promise/Effect/Solid surfaces.
-   `app` depends on `client`, `schema`, plugin/UI packages, and does
    not directly own the server's domain lifecycle.
-   `cli` depends on `server`, `client`, `tui`, and utilities.
-   `sdk` depends on `server`, `core`, `client`, `plugin`, and `schema`
    to provide an embedded host.

The exact graph is larger and has platform-specific/optional
dependencies. Do not infer strict layering from package names alone.

## 3. Server is the application composition root

Primary sources: - `packages/server/src/routes.ts` -
`packages/server/src/process.ts` - `packages/server/src/fetch.ts` -
`packages/server/src/options.ts`

`routes.ts` defines the application service graph as an ordered
collection of `LayerNode`s. It includes, among others:

-   App and global runtime;
-   Database, KV, Bus and EventLogger;
-   persistent PTY and daemon shell;
-   Job, Project, Worktree, Session and SessionTransfer;
-   plugins, credentials, saved permissions and MCP;
-   restart recovery, automation and video generation;
-   BlobStore and session search;
-   workspace/environment/machine services;
-   file watching and push services.

The order is intentional in places. For example, persistent PTY and
daemon shell are arranged so that shutdown of sessions/jobs does not
prematurely destroy the daemon resources they need for cleanup.

The service graph is built once for the application scope. HTTP handlers
receive the composed service context; request-specific middleware
supplies location/session context and authorization.

### 3.1 Layer composition and replacement

`createRoutes()` assembles standard service nodes and then applies
replacements. This supports: - ordinary local server configuration; -
simulation backend; - runtime-specific substitutions (for example
workerd); - embedded hosts that supply per-Session Instance services.

The same service graph can therefore be adapted at composition time
without rewriting every core capability for each runtime.

### 3.2 API construction

The server builds the typed API from: - `protocol` API groups; -
concrete handler layers in `server/src/handlers.ts`; - authentication
and authorization middleware; - location, session-location and
form-location middleware; - schema-error and defect-response
middleware; - request-scoped service context.

The API is not an independent business engine. It maps transport
operations to Core services and translates domain errors into protocol
responses.

## 4. Process startup and hosting modes

Primary sources: - `packages/cli/src/index.ts` -
`packages/cli/src/server-process.ts` -
`packages/cli/src/services/server-connection.ts` -
`packages/server/src/process.ts` - `packages/server/src/fetch.ts`

### 4.1 CLI command entry

The CLI entry: - initializes plugin runtime support; - normalizes local
proxy environment for loopback traffic; - registers command handlers,
many loaded lazily; - installs signal/error handling and shutdown
support; - dispatches the requested command.

The default interactive command resolves a server connection, then
launches the TUI with the endpoint, auth headers, session/prompt
arguments and update/config callbacks.

### 4.2 Server resolution

The CLI connection resolver chooses among: 1. explicit `--server`
endpoint; 2. private standalone server; 3. existing or newly started
managed background service.

It checks server health/version and handles version mismatch according
to policy. The normal interactive CLI is therefore a client of the
server even when both are on the same machine.

### 4.3 Server process boot

`ServerProcess.run`: 1. prepares process/runtime globals; 2. loads
service configuration and database path; 3. resolves host/port/password
and service registration; 4. dynamically imports
`@opencode/server/process`; 5. supplies database, model/config,
filesystem, MCP and other runtime options; 6. starts the HTTP server; 7.
registers managed-service ownership when applicable.

The service password is generated when needed. In stdio mode, server
password environment variables are removed before child processes
inherit the environment.

### 4.4 HTTP server startup

`ServerProcess.start`: 1. binds the listener; 2. starts the HTTP serving
layer and middleware; 3. creates an application scope; 4. builds the
Core service graph and API routes in that scope; 5. installs restart
continuity for managed lifecycle mode; 6. starts long-running automation
and search-build services; 7. publishes the ready application router and
marks the server ready.

The listener is bound before the full application graph is ready;
readiness is signalled only after graph construction and
background-service initialization. Requests are dispatched through a
readiness-aware handler.

### 4.5 Embedded hosting

`server/fetch.ts` exposes a web-standard `fetch(request) -> response`
handler: - no port binding; - no listener ownership; - no signal
handlers; - embedder controls scope/lifecycle and access control; - the
same routes/service graph are built eagerly; - session restart recovery
is started when the graph is served.

The comments explicitly warn against lazy first-request initialization
in workerd: an aborted first request during layer construction could
wedge subsequent requests.

This is a deliberate portability boundary, not merely a testing
convenience.

## 5. Client and interface topology

### CLI + TUI

CLI resolves or starts a server, then passes the endpoint and
authentication to the TUI. TUI is an interface client, not the
authoritative owner of Task/session execution state.

### Browser GUI

`packages/app` manages one or more server connections. Its runtime: -
maintains server connection/controller state; - creates typed SDK
contexts; - subscribes to server events; - loads server/session data; -
coordinates UI notifications and session state; - handles
health/auth/sign-in state.

It can connect to local and remote servers.

### Desktop

`packages/desktop` wraps the shared app in Electron and owns native
lifecycle, IPC, notifications, file pickers, service lifecycle and
desktop integration. The desktop process manages the local service/CLI
rather than reimplementing Core execution.

### SDK

`packages/sdk` offers programmatic creation of an OpenCode instance. Its
embedded host builds the same server routes/service graph and exposes a
typed client. It can register plugins and instance-specific
configuration before serving/recovery starts.

### Client package

`packages/client` provides Promise, Effect and Solid integrations over
the shared typed protocol. This keeps UI/application code from
hand-assembling raw HTTP contracts.

## 6. End-to-end request lifecycle (architectural trace)

A representative interactive path:

``` text
Owner enters prompt in TUI or GUI
        |
        v
UI client sends typed API request
        |
        v
Server middleware
  - authentication
  - authorization
  - location/session context
  - schema validation
        |
        v
Server handler
        |
        v
Core Session / Message / Execution services
        |
        +--> SessionContext selects model, instructions, tools, permissions
        |
        +--> model/provider request
        |
        +--> tool execution / MCP / plugins / subagents
        |
        +--> durable state, events, jobs and inbox/outbox
        |
        v
Server event stream + API response
        |
        v
Client updates UI / timeline / notifications
```

The detailed internal model/context/tool loop was examined in Branch 1;
tool authorization and integration behavior in Branch 2; persistence and
recovery in Branch 3.

The important architectural boundary is that the interface sends
requests and observes events. The server/Core owns the authoritative
execution and durable session state.

## 7. What is architecturally strong

1.  **One Core, multiple hosts.** The same service graph can run behind
    Node HTTP, embedded fetch, workerd, SDK and different client
    surfaces.
2.  **Explicit composition root.** The server builds a known service
    graph and can replace selected nodes for different runtimes.
3.  **Transport/domain separation.** Protocol groups and HTTP handlers
    translate requests; Core owns application capabilities.
4.  **Clients are genuinely clients.** TUI, GUI and desktop do not
    become alternate authorities for session execution.
5.  **Lifecycle-aware scopes.** Services and long-running jobs are tied
    to explicit scopes and shutdown order.
6.  **Recovery is part of hosting lifecycle.** Restart recovery is
    installed by the host, after the required plugins/services are
    available.
7.  **Generated/typed client boundary.** Shared protocol and schema
    contracts reduce drift between server and clients.
8.  **Deployment flexibility.** Local service, remote server and
    embedded runtime share the same conceptual application boundary.

## 8. Architectural costs and cautions

1.  **Large service graph.** `routes.ts` is a substantial composition
    root. Ordering and replacement behavior are important and can be
    difficult to reason about.
2.  **Broad Core.** Core owns a very large number of capabilities. This
    centralizes execution but creates a wide dependency surface.
3.  **Effect/LayerNode learning curve.** Lifecycle, scoping and service
    dependencies are powerful but less immediately transparent than
    ordinary constructor injection.
4.  **Package topology is not a clean textbook onion.** CLI depends on
    server to host it locally; SDK also depends on server/core; shared
    protocol/client packages form separate boundaries. The graph is
    pragmatic, not a simple five-layer diagram.
5.  **Runtime-specific replacements increase testing burden.** A service
    that works under Node may require a different implementation under
    workerd.
6.  **Server is a central operational dependency.** Even local CLI
    workflows depend on service startup, health, credentials, version
    compatibility and connection handling.
7.  **Not an organizational orchestrator.** The server coordinates
    application execution, but it does not provide ADR's owner authority
    model, independent QC or general engineering-team governance.

## 9. Comparison with current ADR

  -----------------------------------------------------------------------------
  Dimension               OpenCode                    ADR (current documented
                                                      direction)
  ----------------------- --------------------------- -------------------------
  Primary product         User-centric coding         Autonomous general
                          agent/system                engineering organization

  Central runtime         Server-hosted Core service  ADR framework/core
                          graph                       enabling an intelligent
                                                      Orchestrator

  Main work unit          Session and its execution   Task with controlled
                          turns                       lifecycle

  Main interaction        User prompt into a coding   Owner submission,
                          session                     interpreted and
                                                      decomposed by
                                                      Orchestrator

  Execution               Model loop, tools,          Replaceable
                          subagents, jobs             agents/models/executors
                                                      under Orchestrator
                                                      coordination

  Authority               Tool/provider/integration   Owner-defined authority
                          permission policy           model based on
                                                      consequence/risk

  Quality                 Tool outcomes and           Independent verification
                          session-level behavior; no  as a required capability
                          general independent QC      
                          equivalent                  

  Durability              Session/event/job/inbox     Task lifecycle + broader
                          persistence and restart     execution/persistence
                          recovery                    contracts to be designed
                                                      incrementally

  Interfaces              CLI/TUI, GUI, desktop, SDK, Owner Interaction
                          HTTP                        interface(s), not yet
                                                      equivalent to a finished
                                                      product shell

  Extensibility           Plugins, MCP, providers,    Replaceable capabilities
                          tools, runtime replacements within ADR's own
                                                      authority and
                                                      architecture
  -----------------------------------------------------------------------------

**Do not map OpenCode Session to ADR Task.** Session is primarily an
interaction/execution context. ADR Task is a managed unit of engineering
work with explicit lifecycle authority.

**Do not map OpenCode server to ADR Orchestrator.** Server is a software
runtime/composition host. ADR Orchestrator is an intelligent role that
makes engineering decisions within Owner authority.

## 10. Candidate lessons for ADR --- proposals, not decisions

1.  Keep the application/Core runtime independent of a particular UI.
    GUI and CLI should be clients, not alternate authorities.
2.  Make the composition root explicit and keep runtime-specific
    substitutions at the boundary.
3.  Build one typed protocol/API boundary for external interfaces; do
    not let each GUI/agent invent direct access paths to internal state.
4.  Preserve a clean distinction between Owner submission, Task
    management, execution context and UI conversation.
5.  Make service lifecycle and shutdown ordering explicit, especially
    when background work depends on long-lived infrastructure.
6.  Make recovery initialization an explicit host responsibility with a
    well-defined point after required capabilities are ready.
7.  Avoid copying OpenCode's very broad Core wholesale. ADR's functional
    boundaries and authority requirements should govern decomposition.
8.  Do not adopt a server-centric product shape merely because OpenCode
    uses one. First decide which ADR capabilities need a process
    boundary and which need only an internal interface.
9.  Treat SDK/embedded hosting as a valuable portability pattern only if
    ADR has a real embedding/deployment requirement.
10. Keep external protocols (MCP, A2A, HTTP) as interaction mechanisms,
    not sources of authority.

## 11. Sources

All source links are pinned to the inspected revision:

-   [Root workspace
    manifest](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/package.json)
-   [Core package
    manifest](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/package.json)
-   [Server package
    manifest](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/server/package.json)
-   [CLI entry
    point](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/cli/src/index.ts)
-   [CLI default interactive
    handler](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/cli/src/commands/handlers/default.ts)
-   [CLI serve
    handler](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/cli/src/commands/handlers/serve.ts)
-   [CLI server
    process](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/cli/src/server-process.ts)
-   [CLI server connection
    resolver](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/cli/src/services/server-connection.ts)
-   [Server service graph and API
    composition](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/server/src/routes.ts)
-   [Server process
    lifecycle](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/server/src/process.ts)
-   [Embedded fetch host and recovery
    startup](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/server/src/fetch.ts)
-   [Server options and hosting
    contract](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/server/src/options.ts)
-   [Typed API
    composition](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/protocol/src/api.ts)
-   [Client package
    manifest](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/client/package.json)
-   [SDK entry and embedded
    creation](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/sdk/src/opencode.ts)
-   [Browser GUI server
    runtime](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/app/src/runtime/server/runtime.tsx)
-   [Desktop package
    manifest](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/desktop/package.json)

------------------------------------------------------------------------

**Status:** Research complete for System Architecture & Lifecycle. No
ADR files changed. Adoption proposals remain unapproved.
