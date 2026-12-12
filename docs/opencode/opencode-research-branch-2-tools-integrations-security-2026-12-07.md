# OpenCode Research --- Branch 2: Tools, Integrations & Trust Boundaries

**Date:** 2026-12-07\
**Repository:** `anomalyco/opencode`\
**Inspected revision:** `736eee925684b26e042bfbd55df105dc49ea63d6`\
**Scope:** Tool execution boundary, permission evaluation, approval
workflow, policy precedence, MCP/plugin governance, and security
limitations.

> Research note only. This is not an ADR decision or an instruction to
> copy OpenCode's implementation. Findings refer to the pinned revision
> above.

## 1. Executive summary

OpenCode has two related but distinct control systems:

1.  **Tool execution lifecycle** --- registration, request-scoped tool
    snapshots, schema validation, execution hooks, normalized results,
    cancellation and durable execution support.
2.  **Permission and integration policy** --- decides whether a specific
    operation may proceed, needs user approval, or is denied; separately
    controls which providers, MCP servers, skills, plugins and
    integrations may be used.

The most important security principle is that
**discoverability/configuration is not authorization**: - a configured
provider is not necessarily permitted; - a registered tool is not
necessarily permitted; - an MCP server's presence in configuration does
not guarantee that it may connect; - a saved approval does not override
a configured deny; - plugin-provided functionality remains subject to
policy through managed execution paths.

However, this is not a complete hostile-code sandbox. The policy
documentation explicitly says provider/tool policy is not a full sandbox
for arbitrary executable plugin code. Plugin governance is a separate
trust boundary.

## 2. Tool execution boundary

Primary implementation: - `packages/core/src/tool.ts` -
`packages/core/src/tool/runtime.ts` -
`packages/core/src/plugin/hooks.ts` - `specs/v2/tools.md`

### 2.1 One tool contract, several result channels

A tool definition includes a name, description, input schema, optional
output schema, and executor. The result can carry: - typed
machine-readable `output`; - model-facing `content`; - optional
UI-facing `metadata`.

Input is decoded/validated against the registered schema before
execution. If an output schema exists, the returned machine value is
validated during settlement. Content is normalized, including image
handling and explicit omission notices when image decoding/resizing
fails.

This avoids forcing downstream code to parse model-facing prose to
recover structured results.

### 2.2 Request-scoped snapshot

`Tool.snapshot` constructs a request-specific view of the registry: -
hidden tools are removed; - tools denied by the effective permission
policy are removed from the advertised set; - eligible tools are
partitioned between direct invocation and Code Mode; - the snapshot
carries the definitions and the matching executors/reachable tool set.

The registry can change, but a request uses the snapshot selected for
that request. This reduces the risk that the model sees one definition
while execution resolves a different registry state.

The source comments also show that schema conversion is done at
registration time; changing a schema requires re-registration.

### 2.3 Execution hooks and settlement

The tool runtime has `tool.execute.before` and `tool.execute.after`
hooks.

-   `execute.before` may inspect/repair input or redirect a call to
    another available tool. It can fail the call before execution.
-   `execute.after` sees the normalized success or failure and can
    transform the result/error.
-   Hook callbacks run sequentially in registration order.
-   A suspended/replayed Code Mode call can preserve the first
    before-hook outcome to avoid running that hook twice.
-   Nested calls receive their own call identity and before-hook, while
    permission prompts can be associated with the outer call shown in
    the transcript.

This is a powerful extension mechanism, but it increases the importance
of controlling which plugins can register hooks.

### 2.4 Durable tool execution

Some tools expose `start`, `wait`, and `cancel` phases. OpenCode
persists the run identity before waiting for completion, so a server
restart can resume waiting on an already-started operation.

If persistence of the run descriptor fails after work has started, the
implementation still waits and cancels on failure rather than knowingly
orphaning the started work. The `execute` Code Mode path has special
resume support; it is not a blanket guarantee that every external side
effect is exactly-once.

**Lesson:** a tool call may be a long-lived operation, not a synchronous
function. Its start, durable identity, completion, cancellation, and
recovery semantics must be explicit.

## 3. Permission evaluation

Primary implementation: - `packages/core/src/permission.ts` -
`packages/core/src/permission/policy.ts` -
`packages/core/src/managed-policy.ts` - tests:
`packages/core/test/permission.test.ts`

### 3.1 Three outcomes

Permission evaluation produces: - `allow` --- operation may proceed; -
`ask` --- a pending approval request is created and execution waits; -
`deny` --- operation is blocked.

`Permission.assert` is the blocking execution path. A deny becomes a
typed `BlockedError`. An ask creates a pending request, publishes the
request event, and waits for a reply. A rejection without feedback
becomes a decline; a rejection with feedback becomes a correction that
can be returned to the model as actionable feedback.

The distinction matters: a denied operation is not merely a failed tool
response, and a user decline is not silently converted into an ordinary
model-visible tool error.

### 3.2 Policy composition

The normal permission policy combines: - Agent rules; - Session rules; -
saved approvals.

Agent and Session rules form the primary policy, with Session rules
layered after Agent rules. The policy engine uses last matching rule
wins within override layers.

Saved approvals are a **fallback**: they settle an otherwise unresolved
`ask`, but do not override an explicit `deny` or `allow`.

For multiple resources, evaluation uses the restrictive effect lattice:

`deny > ask > allow`

Thus an operation involving several resources is not allowed merely
because most resources are allowed.

The implementation includes path-case handling for local, Windows,
workspace and paired-machine paths; wildcard matching is intended to
respect the relevant filesystem semantics.

### 3.3 User approval is scoped and stateful

Approval requests carry Session, action, resource list, source tool call
and optional metadata. The UI can distinguish the operation and its
origin.

Replies include: - once; - always (when the request has a saveable
scope); - reject, optionally with correction feedback.

"Always" stores a scoped approval in the project permission store. Later
evaluation rechecks current rules; a configured deny still wins. Pending
requests from the same assistant message can be settled as a batch, but
required approvals are not auto-approved by an unrelated "always"
decision.

The tests cover configured-deny precedence, saved approvals, Session
rules, shell command resource parsing, and parallel/pending request
behavior.

### 3.4 Unattended execution fails closed for unresolved asks

For work where nobody is available to answer an approval request,
OpenCode has an `Unattended` ruleset.

A configured deny still wins. An unresolved ask is not silently
accepted: unattended execution must explicitly allow the operation;
otherwise it is denied. The tests also cover the case where a plugin
hook downgrades an allow to ask: an empty unattended policy does not
inherit the earlier allow.

This is a strong pattern for scheduled or background engineering:
absence of an owner is not implicit permission.

## 4. Organization and configuration policy

Primary specification: `specs/v2/provider-policy.md` (Status:
Implemented).

Supported policy actions include: - `provider.use` - `tool.use` -
`integration.connect` - `integration.use` - `mcp.use` - `skill.use` -
`plugin.use` - `websearch.use`

The policy document also describes an experimental shell-related action
and managed organization statements.

### 4.1 Configuration and authorization are separate

Provider configuration defines endpoints, credentials and model
overrides. Policy independently decides whether a provider may be used.

Likewise, an MCP server may be configured or contributed by a plugin but
removed from the active catalog if policy denies it.

### 4.2 Precedence

Within a policy list, the last matching statement wins. Authored
configuration documents are ordered so user-global policy can override
repository policy. Organization-managed statements are appended at the
highest precedence and cannot be weakened by repository or user
configuration.

For tool use, policy denial is applied after ordinary permission
evaluation hooks. A managed deny can override an allow or saved
approval. A policy allow does not itself grant tool permission; the
Agent/Session permission rules and saved approvals still determine allow
versus ask.

### 4.3 Policy enforcement is placed at domain boundaries

The policy plugin applies statements through transforms: - provider
catalog transform; - MCP server catalog transform; - skill catalog
transform; - plugin/integration governance; - tool permission evaluation
hook.

The provider and MCP domains own their actual resource lifecycle. The
policy plugin decides what remains eligible; it does not itself
implement MCP connection teardown or tool execution.

For MCP removal, the MCP domain closes the connection and removes its
tools, instructions, prompts, resources and templates. Explicit calls
against removed servers fail through the normal not-found path.
Re-allowing the server restores the catalog entry and reconnects it.

### 4.4 Managed policy freshness and failure behavior

Organization policy arrives as part of a Console configuration snapshot.
The snapshot is tied to the active connection/credential. Credential
switching, disconnect or a 404 replaces or clears it.

A transient fetch/refresh failure retains the last known snapshot for
that connection. The specification explains why dropping it would be
dangerous: personal credentials could continue working while
organizational restrictions silently disappear.

This is a notable fail-safe choice, though freshness is bounded by
polling and connection state rather than a durable offline policy cache.

## 5. MCP trust and lifecycle

Relevant implementation: - `packages/core/src/mcp/index.ts` -
`packages/core/src/mcp/connection.ts` -
`packages/core/src/mcp/client.ts`

MCP servers are managed as named integrations with explicit states and
resource scopes. Connection setup includes handshake and initial tool
discovery; failure to list tools during setup is treated as connection
failure rather than a connected server with an empty catalog.

The connection tracks changes to tools/prompts/resources and refreshes
the corresponding catalogs. Callers use a recovery wrapper for specific
session-expiry/interruption cases. It reconnects and retries once on the
replacement connection for those classified cases.

Crucially, a lost reply is not generally treated as safe to retry. If an
external operation may have executed but its response was lost,
automatic replay could duplicate side effects. The client distinguishes
that ambiguity from a known expired MCP session.

This is the correct conservative default for non-idempotent external
operations.

## 6. Plugin trust boundary and limitations

Plugin hooks are scoped registrations. Disposing the scope removes the
callback. Hooks run sequentially in registration order.

The provider-policy specification explicitly states: - plugin policy
prevents blocked external plugins from being imported or unloads their
active generation; - required built-in policy and Console authentication
plugins are protected; - arbitrary executable plugin code is not
sandboxed by provider/tool policy; - catalog filtering does not remove
plugin filesystem access or erase content already stored in Session
history.

Therefore, the security model assumes a meaningful trust distinction
between: - built-in/required code; - approved third-party plugins; -
untrusted or disallowed plugins; - tools invoked through the managed
execution path.

**Do not mistake policy checks on managed tool calls for containment of
arbitrary code already running in-process.**

## 7. Security properties and gaps

### Properties demonstrated by source/spec/tests

1.  A configured deny outranks saved approvals.
2.  Multiple resources are evaluated conservatively.
3.  A tool's presence in a catalog does not imply permission to execute
    it.
4.  An organization-managed deny has higher precedence than
    user/repository policy.
5.  Unattended unresolved asks fail closed.
6.  Tool inputs and declared outputs are schema-validated.
7.  External MCP calls are not blindly replayed after an ambiguous lost
    reply.
8.  MCP removal tears down the integration-owned connection and catalog
    entries.
9.  Plugin hooks have explicit scoped registration lifetimes.
10. Durable tool execution records enough identity to resume/cancel
    selected long-running operations.

### Limitations / caution

1.  Policy is not a general sandbox for arbitrary plugin code.
2.  Policy statements are primarily action/resource matching; the
    specification says conditions, principals, approval prompts and
    enforced configuration values are not generally part of this policy
    model.
3.  A synthetic tool result or policy decision does not prove that the
    external system behaved honestly.
4.  Exactly-once external side effects are not guaranteed by
    retry/recovery machinery.
5.  Permission checks only protect paths that actually go through the
    managed enforcement boundary; every new executor or plugin API must
    be reviewed for bypasses.
6.  Policy catalog filtering cannot retract information already present
    in Session history.

## 8. Candidate lessons for ADR

  -----------------------------------------------------------------------
  Mechanism               Assessment              ADR relevance
  ----------------------- ----------------------- -----------------------
  Separate capability     Essential               Model-visible tools are
  discovery from                                  not automatically
  authorization                                   executable

  Central permission      Essential               Avoid scattered,
  evaluation at execution                         bypassable checks
  boundary                                        

  `allow / ask / deny`    Strong candidate        Explicit owner
  distinction                                     escalation and refusal
                                                  semantics

  Saved approvals as      Strong candidate        Convenience must never
  fallback only                                   override explicit
                                                  restrictions

  Unattended fail-closed  Essential               Background autonomy
  behavior                                        must not infer consent

  Organization policy     Candidate               Useful if ADR later has
  with highest precedence                         organizational
                                                  governance

  Typed tool input/output Strong candidate        Machine-verifiable
  and separate                                    results and clear UI
  content/metadata                                projection

  Request-scoped tool     Strong candidate        Stable
  snapshot                                        advertised/executed
                                                  capability set

  Tool lifecycle hooks    Candidate, with caution Powerful extension
                                                  point; increases trust
                                                  surface

  Durable                 Strong candidate        Long-running execution
  start/wait/cancel                               and recovery

  No blind retry after    Essential               Prevent duplicate
  ambiguous external                              engineering side
  result                                          effects

  Plugin governance       Essential distinction   Do not claim stronger
  separate from                                   isolation than actually
  sandboxing                                      exists
  -----------------------------------------------------------------------

## 9. Implications for ADR --- proposals, not decisions

1.  Keep capability registration, capability discovery, authorization,
    and execution as distinct steps.
2.  Make every consequential operation pass through an authoritative
    permission boundary, including nested tool calls and delegated
    execution.
3.  Distinguish denial, owner approval required, owner decline, and
    correction feedback.
4.  Saved convenience approvals must never override explicit
    Owner/organization restrictions.
5.  Define unattended policy explicitly; absence of an available Owner
    must not broaden authority.
6.  Give external operations explicit idempotency and ambiguous-outcome
    semantics. Do not retry automatically unless safe replay is
    established.
7.  Treat plugins and MCP servers as separate trust classes. A
    permission system is not a process/container sandbox.
8.  Preserve the origin of every operation: Task, assigned executor,
    Agent/profile, model call, tool call, and external integration.
9.  Keep tool result data structured and provenance-bearing; do not
    treat a tool's self-reported success as independent verification.
10. Review all new execution paths for policy bypasses, especially
    nested Code Mode calls, plugin hooks and direct integration APIs.

## 10. Sources

All source links are pinned to the inspected revision:

-   [Tool service and request
    snapshots](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/tool.ts)
-   [Tool runtime validation and
    settlement](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/tool/runtime.ts)
-   [Plugin
    hooks](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/plugin/hooks.ts)
-   [Permission
    service](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/permission.ts)
-   [Permission policy
    composition](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/permission/policy.ts)
-   [Managed policy
    evaluation](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/managed-policy.ts)
-   [Implemented provider and tool policy
    specification](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/specs/v2/provider-policy.md)
-   [MCP
    service](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/mcp/index.ts)
-   [MCP connection
    lifecycle](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/mcp/connection.ts)
-   [MCP
    client](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/mcp/client.ts)
-   [Permission
    tests](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/test/permission.test.ts)
-   [Tool
    specification](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/specs/v2/tools.md)

------------------------------------------------------------------------

**Status:** Research complete for Tools, Integrations & Trust
Boundaries. No ADR files changed. Adoption proposals remain unapproved.
