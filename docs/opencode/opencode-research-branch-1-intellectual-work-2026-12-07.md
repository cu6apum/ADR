# OpenCode Research --- Branch 1: Intellectual Work

**Date:** 2026-12-07\
**Repository:** `anomalyco/opencode`\
**Inspected revision:** `736eee925684b26e042bfbd55df105dc49ea63d6`\
**Scope:** Context assembly, model execution, agent profiles, subagent
delegation, result integration.

> This is a research note, not an ADR architecture decision. Findings
> describe the inspected OpenCode revision. Adoption proposals remain
> candidates until evaluated against ADR requirements.

## 1. Executive summary

OpenCode's Intellectual Work is organized around a Session execution
loop. A Session selects an Agent profile, resolves a model, assembles
instructions and history, captures a request-scoped tool snapshot, runs
the model as a stream, executes tool calls, persists outcomes, and
continues from durable history.

Agent profiles are configuration and behavioral modes, not necessarily
separate long-lived processes. Delegation creates child Sessions with
fresh contexts. The child runs independently, and its completion is
returned to the parent as a durable synthetic Inbox message.

The most valuable pattern is not simply spawning subagents. It is the
complete lifecycle around delegation: - explicit child context rather
than copying the entire parent transcript; - durable child execution and
background-job ownership; - a separate report/outbox record; -
transactional report recording; - delivery through the parent's durable
Inbox; - parent wake-up only after successful admission; -
acknowledgement and cleanup after delivery; - preservation of
outstanding descendant work in the report.

This is reliable result transport, **not independent engineering
verification**. OpenCode's parent model receives the child's answer; the
mechanism itself does not establish that the answer is correct.

## 2. Context assembly

Primary implementation: `packages/core/src/session/context.ts`.

Context preparation has two distinct phases.

### Select

-   Load the Session and verify its Location/workspace.
-   Resolve the selected Agent.
-   Select the model, with fallback behavior.
-   Combine Agent and Session permission rules.
-   Capture a request-appropriate snapshot of available tools.
-   Load instruction sources concurrently.

### Load

-   Resolve the final model for the primary request.
-   Load active Session history.
-   Return the Session, Agent, model, initial instructions, messages,
    and captured tools to the Runner.

Instruction sources include built-ins, working-directory instructions,
discovery, skills, references, MCP guidance, machine instructions,
additional entries, and Agent instructions.

The order is intentional: relatively stable/shared instructions precede
project- and environment-specific instructions; Agent instructions are
placed late because Agent selection changes more often. The source
comments explicitly connect this order to reusable prompt-cache
prefixes.

**Candidate lesson for ADR:** separate capability/context selection from
request materialization. Keep source provenance and precedence explicit.
Optimize stable prompt prefixes without letting caching dictate semantic
authority.

## 3. Model execution loop

Relevant implementation: -
`packages/core/src/session/model-request.ts` -
`packages/core/src/session/runner/step.ts` -
`packages/core/src/session/runner/index.ts` -
`packages/core/src/session/runner/llm.ts`

The Runner executes a sequence of Steps from durable Session history. A
Step prepares a model request, consumes the provider stream, publishes
stream events, starts local tool calls as they arrive, waits for their
outcomes, and then either completes, retries, compacts, or continues.

Notable properties: - Tool calls may run concurrently. - Each tool call
has durable identity tied to Session, Agent, assistant message, and call
ID. - Tool execution is tied to the exact request-scoped tool snapshot
advertised to the model. - Tool outcomes are normalized, bounded, and
durably published. - Interruption is distinct from an ordinary tool
failure. - After tool outcomes, the next Step reloads projected history
rather than relying on an ad hoc in-memory transcript. - Retry and
context-overflow behavior are explicit and bounded.

**Candidate lesson for ADR:** keep model interaction, tool execution,
durable state changes, and continuation as distinct responsibilities.
Never treat a streamed model response as a completed engineering result
before its tool effects and terminal state have been settled.

## 4. Agent profiles

Primary implementation: `packages/core/src/agent.ts`; profile selection
is consumed by `SessionContext`.

An Agent profile supplies a working mode: instructions, model
preferences, permissions, visibility/selectability, and other execution
configuration. The Agent service resolves and lists profiles. A
Session/Runner performs the actual execution.

Subagent selection is exposed to the parent model through tool
descriptions listing eligible profiles and their descriptions. The model
chooses a profile as part of its reasoning, subject to permission checks
and depth constraints.

This is a useful distinction: - **Agent profile**: what kind of
intellectual worker to instantiate. - **Session**: a
conversation/execution context with history and lifecycle. - **Job**:
background execution ownership and reporting lifecycle. - **Runner**:
executes the Session.

These are not interchangeable concepts.

**Candidate lesson for ADR:** keep worker capability/profile separate
from the concrete model provider and from the execution instance. The
Orchestrator should choose work and delegate; the profile should
constrain how the assigned work is performed.

## 5. Delegation and context isolation

Primary implementation: `packages/core/src/tool/plugin/subagent.ts`.

The `subagent` tool: 1. Resolves the requested Agent profile. 2.
Enforces that it is an eligible non-primary profile. 3. Checks
permissions for invoking that subagent. 4. Creates a child Session with
`parentID`, title, Agent, and selected/inherited model. 5. Admits the
task prompt to the child. 6. Starts/resumes the child as a background
Job. 7. Returns the child Session ID immediately.

A new child Session starts with fresh context. The tool description
explicitly tells the parent to include all relevant context and
instructions in the prompt; it does not silently copy the full parent
history.

A parent may send a follow-up to the existing child Session. The
implementation verifies that the target Session is actually a child of
the caller. Agent/model may be switched under defined rules.

Nested delegation is supported but bounded by a configurable depth
limit.

**Candidate lesson for ADR:** delegation should carry a deliberate task
package, not ambient access to the entire parent context. Context
transfer should be explicit and sufficient for the assigned work.
Preserve parent/child lineage and constrain nested delegation.

## 6. Result integration: the most important finding

Relevant implementation: -
`packages/core/src/session/execution/subagent-report.ts` -
`packages/core/src/session/subagent-completion.ts` -
`packages/core/src/session/background-result.ts` -
`packages/core/src/job.ts` - `packages/core/src/session/inbox.ts` -
tests: `packages/core/test/subagent-report.test.ts`,
`packages/core/test/subagent-completion.test.ts`,
`packages/core/test/session-execution.test.ts`,
`packages/core/test/job.test.ts`.

### 6.1 Child settlement

When a child execution period ends, OpenCode determines whether it owes
a report to its parent. It distinguishes success, failure, user
cancellation, and shutdown interruption. Shutdown is not treated as a
final child result; the execution remains recoverable.

For a reportable period, it finds the last assistant response after the
period's starting sequence. If the child has no textual response, a
specific fallback is used. A corrupt message row is converted into a
report error rather than preventing cleanup/report persistence.

Some special child sessions (automation and Code Mode worker sessions)
remain quiet unless a parent later follows up through the subagent Job
mechanism.

### 6.2 Outstanding work

Before reporting, OpenCode enumerates still-running background work
belonging to the child and its descendants. The report can therefore say
that the child has completed its current response while some shell,
image, or nested subagent work is still running.

The visible report may carry a `state="running"` marker when such work
remains, even though the child response itself is complete. Metadata
separately records the report's terminal status. Later busy periods can
produce later reports with their own boundaries; stale earlier output is
not blindly repeated.

This is an important semantic distinction: completion of the current
response does not necessarily mean all work initiated by that child has
finished.

### 6.3 Durable Outbox and transaction boundary

The child report is recorded in a durable Job table as an outbox item.
The implementation deliberately separates: - a transaction-time commit
callback that performs only database operations and clock reads; -
post-commit delivery to the parent Inbox.

The outbox row is recorded in the same transaction boundary as the child
settlement event. Delivery happens only after commit.

The report carries a stable notification ID, parent and child Session
IDs, Agent/description, terminal status, body/error, and
outstanding-work snapshot.

### 6.4 Parent Inbox delivery

The report is admitted as a synthetic Inbox item with
`delivery: "steer"`. This makes the report eligible to enter the
parent's active work at a safe boundary, rather than mutating the
model-visible history arbitrarily.

After successful Inbox admission, OpenCode acknowledges/removes the
outbox record and wakes the parent. If the parent is missing or
inactive, the report is acknowledged without delivery. If the
notification ID conflicts with an existing item, OpenCode logs the
conflict and retains the outbox row rather than silently losing the
report.

The report is delivered as a structured `<background-result>` message
with child ID, state, description, body, and metadata. This is a
machine-readable wrapper around a model-visible synthetic message, not
an independent QC verdict.

### 6.5 Recovery

On restart, completed but undelivered outbox rows are replayed into the
parent Inbox. The child does not need to be rerun just to deliver an
already-recorded result. Acknowledgement occurs after successful
admission.

This closes the crash window between child completion and parent
notification.

## 7. What OpenCode does not establish

Do not overinterpret the delegation machinery.

-   It does not independently verify the technical correctness of a
    subagent's work.
-   It does not reconcile conflicting conclusions from multiple
    subagents as an independent QC process.
-   It does not provide ADR's owner-defined engineering authority model.
-   It does not make Session equivalent to an engineering Task.
-   A synthetic result message is delivered into the parent context; the
    parent model must still interpret it and decide what to do.
-   The report lifecycle preserves result delivery and outstanding-work
    visibility, not proof of correctness.

This distinction is critical for ADR: reliable transport of a result is
not acceptance of that result.

## 8. Candidate mechanisms for ADR

  -----------------------------------------------------------------------
  Mechanism               Assessment              ADR consideration
  ----------------------- ----------------------- -----------------------
  Two-phase context       Strong candidate        Separate capability
  preparation                                     selection from request
                                                  construction

  Explicit                Strong candidate        Preserve provenance,
  instruction-source                              precedence, and stable
  ordering                                        prompt prefixes

  Agent profile separate  Strong candidate        Keep role, model, and
  from Session/Runner                             execution instance
                                                  distinct

  Fresh child context     Strong candidate        Prevent accidental
  with explicit task                              context/authority
  package                                         inheritance

  Parent-child lineage    Strong candidate        Preserve delegation
                                                  provenance

  Bounded nested          Candidate               Set limits according to
  delegation                                      policy and risk

  Durable background Job  Strong candidate        Integrate with ADR Task
  ownership                                       Management without
                                                  equating Job and Task

  Durable report Outbox   Very strong candidate   Prevent loss between
                                                  result completion and
                                                  delivery

  Parent Inbox admission  Strong candidate        Deliver at controlled
  as steer                                        execution boundaries

  Report includes         Strong candidate        Distinguish local
  outstanding descendants                         response completion
                                                  from total
                                                  delegated-work
                                                  completion

  Parent wake only after  Strong candidate        Avoid wakeups for
  admission                                       undelivered results

  Independent result      Not provided by this    ADR must supply its own
  verification            mechanism               QC and evidence
                                                  assessment
  -----------------------------------------------------------------------

## 9. Implications for ADR --- proposals, not decisions

1.  Treat delegated work, its execution instance, and its returned
    report as distinct records/concepts.
2.  Give each delegation a durable identity and parent/child provenance.
3.  Persist a completed report before attempting delivery.
4.  Deliver reports through a controlled parent-input mechanism, not by
    directly mutating an active model context.
5.  Preserve evidence, artifacts, tool outputs, and references in the
    report package; do not reduce engineering results to a prose string.
6.  Track unfinished descendant work separately from the current
    worker's response.
7.  Make the Orchestrator responsible for interpreting and integrating
    reports.
8.  Keep QC independent: the Orchestrator's integration decision is not
    a substitute for the required independent verification.
9.  Do not import OpenCode's Session/Job semantics wholesale. Map
    mechanisms to ADR's established Task and authority boundaries only
    after reviewing the relevant ADR contracts and architecture.

## 10. Sources

All source links are pinned to the inspected revision:

-   [Session
    context](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/session/context.ts)
-   [Model
    request](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/session/model-request.ts)
-   [Runner
    Step](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/session/runner/step.ts)
-   [Agent
    profiles](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/agent.ts)
-   [Subagent
    tool](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/tool/plugin/subagent.ts)
-   [Subagent report
    settlement](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/session/execution/subagent-report.ts)
-   [Subagent completion and
    delivery](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/session/subagent-completion.ts)
-   [Job
    lifecycle](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/job.ts)
-   [Session
    Inbox](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/src/session/inbox.ts)
-   [Subagent report
    tests](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/test/subagent-report.test.ts)
-   [Subagent completion
    tests](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/test/subagent-completion.test.ts)
-   [Session
    specification](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/specs/v2/session.md)

------------------------------------------------------------------------

**Status:** Research complete for this branch. No ADR files changed. No
adoption decision made.
