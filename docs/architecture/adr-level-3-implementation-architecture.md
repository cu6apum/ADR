# ADR Level 3 --- Implementation Architecture

**Status:** Draft for Owner Review\
**Version:** 0.1\
**Date:** 6 December 2026\
**Builds on:** Level 1 (ADR-functional-decomposition-level-1), Level 2
(adr-level-2-functional-decomposition-manifest), ADR-STD-001
(interface-contract-standard), ADR-CONTRACT-001
(task-repository-contract).
**Does not modify:** Levels 1 and 2, ADR-STD-001, ADR-CONTRACT-001, or any
approved standard.

This draft establishes the implementation architecture required to realize
Levels 1 and 2. It defines architectural elements, their responsibilities and
boundaries, the contracts and interaction mechanisms between them, and the
dependency model. It does not implement, and it does not redefine Levels 1
and 2.

------------------------------------------------------------------------

## 1. Purpose

Level 3 defines the architectural elements required to realize the
capabilities (Level 1) and their responsibilities, boundaries, and
interactions (Level 2). Its purpose is to make the next implementation work
safe to begin by fixing, at the architectural level:

-   which architectural elements exist and what each is responsible for;
-   the boundaries each element owns and may not cross;
-   the contracts through which elements interact;
-   the permitted dependencies between elements;
-   the interaction mechanisms by which data and control cross boundaries;
-   the extension points that must be preserved;
-   the cross-cutting architectural concerns that constrain every element.

Level 3 is implementation architecture, not implementation. It specifies
boundaries, responsibilities, contracts, and interaction mechanisms; it does
not specify internal algorithms, data-structure internals, model selection,
or other private implementation details that remain outside a component
boundary.

## 2. Relationship to Levels 1 and 2, and to ADR-STD-001

-   **Level 1** defines *what the system must be capable of doing*
    (functional areas).
-   **Level 2** defines *where responsibilities lie* and how the functional
    areas interact.
-   **Level 3** defines *the architectural elements* that fulfill those
    responsibilities, their boundaries, contracts, dependencies, and
    interaction mechanisms.

These three levels are distinct and must not be conflated. A functional area
(Level 1) is not a software component. A functional responsibility (Level 2)
is not an architectural element. An architectural element (Level 3) is not
necessarily a CMake target or a single code module. One element may span
several functional areas; one functional area may be realized by several
elements; one element may be realized by several build components.

ADR-STD-001 governs the design and verification of the contracts between
declared components. Level 3 names the elements and their responsibilities;
ADR-STD-001 governs how the interfaces between them are specified. Level 3
must be applied consistently with ADR-STD-001.

## 3. Architecture Sufficiency Criterion

This criterion determines whether the implementation architecture is
sufficiently defined to begin implementing a particular functional
capability within the established architecture. It is the gate between
"the architecture is defined enough" and "implementation may proceed."

### 3.1. Scope of the criterion

The criterion judges whether the implementation architecture is
sufficiently defined to implement a capability. It does **not** define the
operational procedure for deciding whether a particular piece of work should
proceed, continue provisionally, or stop. That distinction belongs to the
architecture of execution management and to the Orchestrator's authority
model, which are deferred to subsequent Level 3 design.

The criterion does **not** assign responsibility for approving implementation
work, establish an approval procedure, or define the authority of the
participants. Architectural sufficiency and the authority to act are distinct
concerns and must not be conflated (see §9.2).

### 3.2. Conditions for sufficiency

An implementation architecture is sufficiently defined to begin implementing
a capability when all of the following hold:

1.  **Functional basis is established.** The capability and the functional
    responsibilities it realizes are defined in Levels 1 and 2, and the
    implementation is bounded by them.
2.  **Architectural realization is understood.** The architectural elements
    involved, their responsibilities and boundaries are identified. An
    architectural element is a distinguishable part of the implementation
    architecture with its own responsibilities and boundaries; it is neither
    a functional area, a functional responsibility, nor a software component
    (see §4).
3.  **Contracts and interactions are defined.** How the elements interact,
    which dependencies are permitted, and how data and control are exchanged
    are clear. Any change re-examines every contract it touches.
4.  **Cross-cutting requirements are addressed.** The implementation
    identifies which established cross-cutting requirements and constraints
    apply to it and either applies each or states why it does not apply (see
    §9). Respecting these requirements does not depend on the prior existence
    of any mechanism whose design is deferred; an implementation must not
    bypass or undermine an applicable constraint.
5.  **Further development is not obstructed.** The decision preserves
    extension points where their necessity is justified by established and
    reasonably identified requirements, and does not bake in a direction that
    would block those requirements (see §10).

The architecture does **not** need to specify every detail of future
implementation or every capability of ADR in advance. Sufficiency is assessed
relative to the particular implementation scope, while respecting the
integrity of the overall architecture.

### 3.3. Meaning of "established"

In this criterion, "established" mechanisms and decisions mean those defined
by Levels 1 and 2 or by previously adopted Level 3 decisions. It does **not**
mean that the corresponding mechanisms must already have been implemented.

### 3.4. Independent verification

The architecture must **allow** independent verification of its implementation
against the applicable functional responsibilities and architectural
requirements. The criterion does **not** prescribe a universal definition, an
exhaustive catalogue, or a fixed volume of sufficient evidence. The
requirements for evidence, its provenance, and its adequacy belong to the
subsequent design of the quality-control and verification mechanisms, which
are deferred (see §9.3).

Allowing verification (an architecture-level property) and producing
sufficient evidence at a given implementation (an implementation-level
property) are distinct claims. This criterion makes only the former.

### 3.5. Design discipline

The Architecture Sufficiency Criterion must remain focused on its purpose. It
must not absorb requirements belonging to execution management, authority
governance, or detailed verification procedures. The architecture should
establish the necessary foundations without prematurely specifying mechanisms
whose design belongs to subsequent work.

### 3.6. Architectural integrity

An unresolved architectural gap must not be masked as resolved. If
implementation reveals that a condition in §3.2 is not met, the relevant
architectural decision must be revisited and Level 3 supplemented as
necessary. This is an integrity discipline, not an operational go/no-go
procedure; it coexists with the deferred operational decisions of §3.1.

## 4. Architectural Element

Level 3 must define "architectural element" sufficiently to distinguish it
from:

-   a **functional area** (Level 1) — a fundamental capability;
-   a **functional responsibility** (Level 2) — a responsibility within a
    functional area;
-   a **software component** (ADR-STD-001 §2) — an independently
    identifiable build unit, normally a CMake target or another explicitly
    declared unit, whose declared boundary defines which symbols,
    interfaces, and data formats other components may depend on.

An architectural element is a distinguishable part of the implementation
architecture that carries responsibilities and owns a boundary. The definition
must support architectural reasoning without prematurely prescribing
implementation structure. An element is realized by one or several software
components; a component realizes one or several elements; an element may span
several functional areas.

## 5. Design Principles for Level 3

-   **Justification.** Architectural elements, boundaries, contracts, and
    dependencies are introduced only where a Level 1/2 responsibility and an
    actual requirement justify them.
-   **Anticipation.** Necessary integration points, contracts, and extension
    points are anticipated, without enumerating every possible future one.
-   **Extensibility.** The architecture remains logically extensible as
    requirements emerge; decisions preserve extension points where their
    necessity is justified by established and reasonably identified
    requirements, and avoid speculative abstractions or universal mechanisms
    for hypothetical future needs.
-   **Early results.** Useful implementation results are reachable without a
    complete specification of the entire system.
-   **No premature abstraction.** Speculative abstractions, roles, layers,
    registries, and generalizations are avoided.
-   **Not a per-feature gate.** Architectural design is not a mandatory
    approval gate for every new feature. A feature may be implemented within
    existing architectural boundaries and contracts.
-   **Return to Level 3.** Level 3 is revisited when implementation requires a
    new architectural element or boundary, changes an existing contract or
    interaction mechanism, or exposes a genuine architectural gap.
-   **Reflect discovered changes.** Architectural changes discovered during
    implementation must be reflected in the architecture.
-   **Boundaries, not internals.** Specify boundaries, responsibilities,
    contracts, dependencies, and cross-cutting effects; defer internal
    implementation detail.

## 6. Architectural Elements and Responsibilities

This section identifies the architectural elements required to realize Levels
1 and 2. Each element is marked by maturity:

-   **Established** — exists in the current implementation.
-   **Defined here** — defined in this draft at a depth sufficient to begin
    implementing the associated capability.
-   **Deferred** — the responsibility is known from Levels 1 and 2; its
    architectural design belongs to subsequent Level 3 work.

No one-to-one mapping between functional areas and elements is asserted. The
depth of definition below is the minimum sufficient to begin; deeper design
for each capability is scoped by the Sufficiency Criterion as capabilities are
implemented.

### 6.1. Established elements

| Element | Responsibility | Owns / boundary |
|---|---|---|
| **Domain** (`adr_core`) | `adr::core::Task` domain model, status, transitions. No I/O, no external dependencies. | `src/core/*`; public interface governed by ADR-STD-001. |
| **Repository** (`adr_repo_api` + `adr_repo` + `adr_sqlite_repo`) | The supported `TaskRepository` abstraction and its error types; InMemory and SQLite adapters. | `adr_repo_api` owns the contract, neither implementation. Both adapters depend on `adr_repo_api` independently; neither adapter depends on the other. `SQLite::SQLite3` is private to `adr_sqlite_repo`. |
| **Application entry** (`adr`) | Application entry point. | Depends only on the domain; does not depend on `adr_repo_api` or either adapter. |

These elements are referenced, not redefined. Their contracts and boundaries
are governed by the existing records: component-boundaries.md,
repository-abstraction-ownership.md, and ADR-CONTRACT-001.

### 6.2. Elements defined here

These elements carry the responsibilities needed to move beyond the current
MVP. For each element defined here, Level 3 fixes its responsibility, boundary,
and architectural relationships; deeper internal design is deferred. The contracts required for a particular implementation are not necessarily
fixed at Level 3; they must be specified and approved before that implementation
begins, in accordance with ADR-STD-001 (§7.1). This is consistent with the
Sufficiency Criterion (§3.2): the architecture need only be sufficiently defined
for the particular implementation scope under consideration, not for every
capability at once.

#### 6.2.1. Orchestrator

**Responsibility.** The Orchestrator is ADR's central coordinating element
(Level 1 §4.2). It exercises understanding, planning, conceptual
decomposition, execution coordination, analytical evaluation of its own work, and reaching
its own conclusion that the objective has been achieved, across the functional
areas. These are constituent parts of the work itself (the Orchestrator's own
analytical evaluation and internal conclusion), and are not independent
verification. It is an architectural subject that
uses and coordinates capabilities; it is not a peer functional area and is not
identical to the current LLM harness or a particular model.

**Boundary.** The Orchestrator owns coordination and integration across
functional areas. It does not own the intellectual content of a solution
(that belongs to Intellectual Work), the independent assessment of a result
(that belongs to Quality Control and requires mandatory context separation,
§9.3), or the Owner's acceptance (which always remains the Owner's decision).
The Orchestrator may issue a signal that verification is required; what is passed
to Quality Control is that signal and the materials needed to assess the work,
and not the Orchestrator's conclusion or its preceding analysis. That signal is
the trigger for the independent assessment (§6.2.3, §9.3); it is not itself the
assessment.

**Deferred design.** Internal decomposition of the Orchestrator, the exact
split of coordination versus intellectual-work elements, model assignment, and
the operational procedure for proceeding/provisional/stop are deferred (see
§11). The Orchestrator acts within delegated authority; not every suspension
or architectural uncertainty requires escalation to the Owner (deferred).

#### 6.2.2. Owner interaction

**Responsibility.** Maintain effective two-way interaction between ADR and the
Owner: receiving goals and constraints, requesting information and decisions,
presenting progress and results, obtaining approvals, enabling intervention,
and recording acceptance, rejection, or requested corrections.

**Boundary.** This element is the boundary with the Owner. It is
client/harness-agnostic: no GUI, CLI, or particular client is prescribed
(Level 1 §4.4). It does not make the underlying capability decisions; it
carries them to and from the Owner.

**Deferred design.** The concrete client, transport, and presentation
technology are deferred. The interaction protocol and the data exchanged across
the boundary are defined as needed by the capability being implemented.

#### 6.2.3. Quality control

**Responsibility.** Independently assess the correctness, completeness, and
readiness of engineering results against established objectives, requirements,
and acceptance criteria; report deficiencies; assess readiness for Owner
acceptance.

**Boundary.** Quality Control operates with **context separation** from the
work it assesses: the Auditor must not receive the Orchestrator's conclusion or
preceding analysis before completing the independent assessment (Level 1 §6;
Level 2 §3.4). This does not require structural separation of Quality Control
from the Orchestrator. Quality Control identifies and reports deficiencies; it
does not correct them.

**Deferred design.** The verification mechanisms, evidence requirements, and
competence-matching procedures are deferred (see §9.3). The resource assigned
to an assessment is selected as part of execution-management resource
allocation, matching required competence to the matter verified (Level 2 §3.4).

#### 6.2.4. Task Management

**Responsibility.** Task Management is responsible for controlled operations on Task entities and for managing their lifecycle. It mediates permitted Task operations between
consumers and the Domain and Repository, and ensures that Task domain
invariants are respected whenever lifecycle operations are performed. It provides the
controlled boundary through which the Orchestrator and other authorized actors
perform permitted Task operations.

**Boundary.** The responsibilities involved are separated by ownership:

-   the **Domain** owns the Task model, its valid states, and transition rules;
-   the **Repository** owns persistence and retrieval;
-   **Task Management** owns controlled operations and lifecycle management.

Task Management does not make engineering decisions on behalf of the
Orchestrator. The Orchestrator retains its intellectual and coordination
responsibility; Task Management enables those responsibilities to be carried out
over Task state without exposing uncontrolled direct mutation.

**Deferred design.** The internal structure of Task Management, the precise set
of permitted operations, and the interaction mechanisms through which it is
reached are deferred (see §11). Only the responsibility, boundary, and
architectural relationships of Task Management are fixed here.

### 6.3. Deferred elements

The following responsibilities are known from Levels 1 and 2. Their
architectural design belongs to subsequent Level 3 work and is not fixed here.

Establishing Task Management does not complete the architectural design of
Execution Management. Resource allocation, dependency and parallelism
management, executor coordination, and results integration remain deferred to
subsequent Level 3 work; Task Management is a controlled boundary over Task
lifecycle, not the full execution-management architecture.

The elements below (replaceable model providers, executors, tools and external
information sources, and persistence beyond the repository) are part of the 
execution infrastructure that Level 1 §4.1 establishes as a cross-cutting
enabling foundation. This is deliberately not a sixth functional area and not a
single dedicated architectural element or software component: these means
support the functional areas from outside and are realized dynamically by
whatever resources are available. Their concrete decomposition is deferred,
consistent with Level 1 §4.1. They are distinct from the cross-cutting concerns
described in §9, which are governing constraints on every element rather than
the enabling means by which capabilities are provided.

-   **Memory and learning** — preservation, organization, retrieval, and
    improvement of knowledge, experience, and skills (Level 1 §3.5, Level 2
    §3.5).
-   **Model providers** — replaceable providers of intellectual capabilities
    (Level 1 §4.1). A contract stub exists in `docs/architecture/contracts/`.
-   **Executors** — resources to which execution work is allocated
    (Level 2 §3.3). A contract stub exists in
    `docs/architecture/contracts/`.
-   **Tools and external information sources** — means used by the system
    (Level 1 §4.1).
-   **Persistence beyond the repository** — retention, cleanup, deletion,
    archival, and history/audit independent of working records (roadmap),
    and persistence of execution results: the outcome of execution work and
    its association with the originating Task. Deletion and archival are
    administrative operations over stored data, not Task state transitions.
    Execution-result persistence is distinct from Task lifecycle persistence
    (the Repository, ADR-CONTRACT-001) and from Task lifecycle control
    (Task Management, ADR-CONTRACT-003). The owner of persisted result state
    is explicit at the boundary (§9.4); whether its realization requires a
    dedicated component, and that component's identity, dependencies, and
    interfaces, are Level 4 design decisions subject to Owner approval.
    Storing a result confers no approval or acceptance status on it and
    establishes no provenance or derivation relationship between stored items.

## 7. Contracts and Interaction Mechanisms

### 7.1. Contracts

Every cross-component dependency is either covered by an approved contract or
is explicitly identified as an architectural violation (ADR-STD-001 §2).
Supported interfaces (ADR-STD-001 §2) are governed by ADR-STD-001 §5, §7, and
§8; the full specification depth of ADR-STD-001 §3 applies to externally
exposed (Tier 3) interfaces.

The `docs/architecture/contracts/` directory holds contract documents that
record the interfaces between architectural elements. At the time of this
draft these are placeholders; the TaskRepository contract
(ADR-CONTRACT-001) is the established example and governs the repository
element. Task Management requires its own contract(s), distinct from
ADR-CONTRACT-001. ADR-CONTRACT-001 remains the Repository contract and must not
be treated as an application-facing Task Management API. New contracts are
developed incrementally, as specific capabilities are
prepared for implementation, at the depth required by their tier and risk.
Each contract must be specified and pass the applicable approval lifecycle of
ADR-STD-001 before the implementation of the corresponding interface or
capability begins, except for explicitly authorized exploratory prototypes, as
permitted by ADR-STD-001. This does not require that all contracts for the
entire system be completed in advance.

### 7.2. Interaction mechanisms

Interaction between elements crosses declared boundaries and carries data and
control through contracts. The mechanisms by which elements communicate
(preparation of statements, submission of work, delivery of results, flow of
context and evidence) are specified at the boundary, not inside it. Mechanisms
that carry observable effects — state changes, resource lifetime, error
propagation, timing, nondeterministic inputs — are subject to ADR-STD-001 §3.5
and must be deterministic and reproducible under controlled inputs wherever
reasonably possible.

## 8. Dependency Model and Boundaries

### 8.1. Current dependency graph

Dependency convention: every arrow points from the **dependent** (the target
that links or requires) to the **dependency** (the target that is linked or
required).

```
adr_core  (STATIC)
   ▲  INTERFACE
adr_repo_api  (INTERFACE: TaskRepository abstraction + error types)
   ▲  PUBLIC              ▲  PUBLIC
adr_repo (InMemory)      adr_sqlite_repo (SQLite)
                          ─▶ SQLite::SQLite3  (PRIVATE)

adr_repo_tests          PRIVATE ─▶ adr_repo
adr_sqlite_repo_tests   PRIVATE ─▶ adr_sqlite_repo, SQLite::SQLite3
adr (executable)        PRIVATE ─▶ adr_core
adr_tests               PRIVATE ─▶ adr_core
```

### 8.2. Invariants

-   No adapter depends on another adapter.
-   The abstraction is owned by `adr_repo_api`, not by either implementer.
-   `SQLite::SQLite3` is private to `adr_sqlite_repo`.
-   The `adr` application does not depend on `adr_repo_api` or either adapter.
-   Include directives and the physical header layout are unchanged.
-   Every new element and dependency introduced at Level 3 must respect these
    invariants and must be reflected in the build dependency graph so that the
    declared boundaries stay consistent with it (ADR-STD-001 §2).

### 8.3. Task Management boundary

Task Management depends on the Domain for the Task model and transition rules,
and on the Repository for persistence and retrieval. Consumers interact with Task Management only through its
declared boundary. External actors must not bypass Task Management to mutate
Task state directly through Repository operations. This boundary is expressed at
the architectural level here; its concrete realization is deferred (see §11).

## 9. Cross-Cutting Architectural Concerns

These concerns constrain every element. They are addressed at the architectural
boundary; their detailed mechanisms are deferred where the design belongs to
subsequent work.

### 9.1. Authority

The authority of the Orchestrator scales with the irreversibility of the
action, the radius of its consequences, and the degree of externality —
whether the action involves external systems and resources — and the required
authorization level is set by the worst of the three (Level 1 §5). Risk
discovery belongs to every executor; authorization routing belongs to the
Orchestrator; decisions within the Owner's authority belong to the Owner
(Level 2 §4.1–4.2). The detailed authorization matrix and the operational
procedures for proceeding/provisional/stop are deferred (Level 1 §5.2, Level 2
§4.3, §3.1 above).

### 9.2. Sufficiency and authority are distinct

Architectural sufficiency determines whether the architecture is defined enough
to implement a capability. The authority to act on that work is a separate
concern governed by §9.1 and deferred operational procedures. Passing the
Sufficiency Criterion does not confer authority to act, and the two must not be
conflated (§3.1, §4).

### 9.3. Independent verification

The architecture must allow independent verification of its implementation
against the applicable functional responsibilities and architectural
requirements (Level 1 §6, Level 2 §3.4). The separation of the executor and
auditor contexts is mandatory. The requirements for evidence, its provenance,
and its adequacy are deferred to the design of the quality-control and
verification mechanisms; this criterion does not prescribe an evidence
catalogue or a fixed volume of sufficient evidence (§3.4).

### 9.4. State management

State that crosses or outlives a single element — Task state, shared context,
persisted results — has an explicit owner. Ownership defines who may mutate it,
under what invariants, and how other elements observe it. State ownership and
its invariants are specified at the boundary; internal state representation is
private to the owning element. The details of shared-context lifecycle and
persistence beyond the repository are deferred (§6.3, roadmap).

### 9.5. Observability

The architecture exposes the seams necessary for independent verification and
for the Owner to observe progress and results. Observable behavior must not
depend on nondeterministic sources (wall clock, randomness, thread
scheduling, external state) unless the contract defines those dependencies and
their effects (ADR-STD-001 §3.5). The concrete observability surfaces and
metrics are deferred.

## 10. Extension Points

The architecture preserves extension points where their necessity is justified
by established and reasonably identified requirements, and does not bake in
directions that would block those requirements:

-   **Replaceable model providers** — intellectual capabilities are provided by
    replaceable models; no capability is bound to a particular model or harness
    (Level 1 §4.1, Level 2 §2).
-   **Dynamic role assignment** — functional responsibilities are assigned to
    available resources; no area is permanently tied to a model or agent
    (Level 2 §2).
-   **Multiple independent perspectives** — several actors may decompose the
    same objective from different roles; the Orchestrator compares and
    reconciles them (Level 2 §4.4).
-   **Replaceable persistence** — the repository abstraction has multiple
    independent adapters; no adapter depends on another, and the abstraction is
    owned separately from either implementer.

Extension points are identified by responsibility, not enumerated exhaustively.
An extension that requires a new element, a new boundary, a changed contract,
or a changed interaction mechanism triggers a return to Level 3 (§5, §12).

## 11. Decided and Deferred

### Decided by this draft

-   The Architecture Sufficiency Criterion and its scope (§3).
-   The definition of architectural element (§4).
-   The design principles (§5).
-   The established elements and their invariants (§6.1, §8).
-   The Orchestrator, Owner interaction, Quality Control, and Task Management as
    elements with the responsibilities and boundaries fixed here (§6.2).
-   The mandatory context separation for Quality Control (§6.2.3, §9.3).
-   The independence of architectural sufficiency from the authority to act
    (§9.2).
-   The extension points that must be preserved (§10).

### Deferred to subsequent Level 3 work

-   Internal decomposition of the Orchestrator; the exact split of
    coordination versus intellectual-work elements; model assignment.
-   The operational procedure for proceeding / continue provisionally / stop,
    and the Orchestrator's authority to act within delegated boundaries
    (§3.1).
-   The concrete Owner-interaction client, transport, and presentation.
-   The quality-control and verification mechanisms, evidence requirements,
    and competence-matching procedures (§3.4, §9.3).
-   Memory and learning; model providers; executors; tools and external
    sources; persistence beyond the repository (§6.3). For execution-result
    persistence, the responsibility is identified in §6.3 and explicit
    ownership at its boundary is required (§9.4). Whether its realization
    requires a dedicated component, and that component's identity,
    dependencies, and interfaces, are Level 4 design decisions subject
    to Owner approval.
-   The full Execution Management architecture and its remaining
    responsibilities — resource allocation, dependency and parallelism
    management, executor coordination, and results integration (§6.3).
-   The internal design of Task Management, including its permitted operations
    and interaction mechanisms (§6.2.4).
-   The exhaustive authorization matrix and the reporting-policy mechanism
    (Level 1 §5.2, Level 2 §4.3).

## 12. Return to Level 3

Level 3 is revisited when implementation:

-   requires a new architectural element or boundary;
-   changes an existing contract or interaction mechanism; or
-   exposes a genuine architectural gap.

A gap must not be concealed by a local workaround (§3.6). Architectural changes
discovered during implementation must be reflected in the architecture (§5).

## 13. What this draft does not decide

-   It does not redefine Levels 1 and 2, nor ADR-STD-001 or ADR-CONTRACT-001.
-   It does not map functional areas one-to-one to components, services,
    processes, or agents.
-   It does not prescribe internal implementation, algorithms, model
    selection, or private data structures.
-   It does not establish an approval procedure, an authority matrix, or an
    operational go/no-go procedure.
-   It does not enumerate every future element, contract, or extension.
-   It does not authorize implementation; it defines the architecture within
    which implementation may safely begin.

**This draft is not Approved until the Project Owner gives an explicit
decision.**
