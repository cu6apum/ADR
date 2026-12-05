# ADR --- Functional Architecture, Level 1

## Discussion conclusions and working architectural baseline

**Date:** 2026-12-05\
**Audience:** Project Owner and Ornith\
**Status:** Level 1 working architectural foundation; not a frozen module
design. This finalized Level 1 revision is not Approved until the Project
Owner gives an explicit decision.

------------------------------------------------------------------------

## 1. Purpose of this document

This document records the conclusions of the discussion that established
the first level of ADR's functional decomposition.

The purpose is to preserve the shared architectural understanding so
that the Project Owner and Ornith can return to it without
reconstructing the discussion from chat history.

This is a description of **what the system must be capable of doing**,
not a decision about how many software components, agents, services,
modules, or specialized roles must exist.

## 2. Architectural approach

ADR is being designed as an open, extensible engineering system. Its
architecture must be capable of growing as real responsibilities and
needs emerge.

At this stage, decomposition deliberately remains broad:

-   identify fundamental capabilities of the system;
-   establish understandable boundaries between those capabilities;
-   avoid prematurely prescribing internal components and specialized
    agent roles;
-   allow later decomposition to follow actual responsibilities, use
    cases, and evidence from implementation.

The architecture is not expected to contain every future role from the
outset. Roles such as parser, auditor, router, researcher, and others
may emerge over time. Their eventual existence is neither denied nor
mandated now. They should be introduced when a concrete responsibility
justifies them.

This is an important distinction: **an open architecture is extensible,
but it does not need to anticipate and enumerate every extension in
advance.**

## 3. Level 1 functional areas

The agreed Level 1 decomposition contains **five** broad functional
areas. Execution infrastructure is not a sixth peer area; it is a
cross-cutting enabling foundation and is described in section 4.

### 3.1. Interaction with the owner

The system must interact with its human owner. This includes, at a broad
level:

-   receiving goals and assignments;
-   clarifying ambiguity and missing constraints;
-   requesting knowledge or decisions when needed;
-   presenting progress, findings, and results;
-   obtaining approvals where the system's authority is insufficient;
-   allowing the owner to intervene and retain ultimate authority;
-   presenting completed work for acceptance.

A graphical interface is one possible means of interaction, not a
separate fundamental functional area at this level. The interaction
capability should not be equated with any particular GUI, CLI, or
client.

### 3.2. Intellectual work

The system must be capable of understanding and pursuing goals. At this
broad level, this includes:

-   interpreting objectives and constraints;
-   investigating unknowns and gathering relevant information;
-   reasoning about possible approaches;
-   planning and decomposing work conceptually;
-   choosing methods and tools;
-   evaluating assumptions and conclusions;
-   revising its approach when evidence or circumstances require it.

This area describes the intellectual capability, not a mandatory list of
agent roles or a particular model architecture.

### 3.3. Execution management

The system must organize and coordinate the work needed to pursue a
goal. Broad responsibilities include:

-   representing work as tasks;
-   managing task states and lifecycle;
-   decomposing work into manageable units;
-   assigning work to available agents or execution resources;
-   representing dependencies;
-   coordinating parallel and asynchronous work;
-   synchronizing results and handling task progression.

The existing Task domain and repository work are an early, limited
foundation for this area. They do not mean that autonomous orchestration
or multi-agent execution already exists.

The task lifecycle is not proposed as a separate sixth Level 1 area. At
this level it belongs naturally within execution management. Whether its
internal responsibilities later warrant distinct components is an
implementation question for a later stage.

### 3.4. Quality control

The system must evaluate whether its work and conclusions are reliable
and whether the intended result has actually been achieved.

At this level, the area includes:

-   checking results against goals and acceptance criteria;
-   examining evidence and assumptions;
-   detecting errors, omissions, and contradictions;
-   challenging conclusions rather than merely confirming them;
-   identifying unresolved risks or uncertainty;
-   determining whether the result is ready to be presented for owner
    acceptance.

This is a capability area, not a commitment to implement a dedicated
Auditor agent immediately. Independent auditing remains an important
architectural principle, ensured by context separation (section 6), but
the eventual roles, processes, and component boundaries are intentionally
left open.

### 3.5. Memory and learning

The system must preserve and reuse knowledge and experience, and improve
its methods over time.

At this level, this includes:

-   retaining relevant knowledge and prior experience;
-   making useful information available to future work and agents;
-   preserving the reasons and evidence behind important decisions;
-   distinguishing validated knowledge from hypotheses, uncertain
    information, and obsolete material;
-   improving reusable working methods based on experience;
-   managing the applicability and reliability of accumulated methods.

Skills belong within this broad area for now. They are reusable ways of
acting, and their lifecycle is part of how the system preserves and
improves its methods. Skills are not a separate Level 1 subsystem merely
because they may later need their own data structures or management
mechanisms.

The distinction between Knowledge, Skills, and Experience remains
useful:

-   **Knowledge:** what the system knows.
-   **Skills:** how the system can perform a kind of work.
-   **Experience:** what happened in previous work, what was learned,
    and under what conditions.

Their detailed internal architecture is outside the scope of this Level
1 agreement. Its implementation is not designed at this stage.

## 4. Cross-cutting architectural clarifications

### 4.1. Execution infrastructure is a cross-cutting enabling foundation

The initial proposal included a sixth area called execution
infrastructure, covering such things as models, tools, external
information sources, processes, and persistent storage.

Its intended meaning is the set of technical means that make the
system's capabilities possible. These means are not themselves a
catalogue of agent roles or business functions.

Execution infrastructure is an **enabling foundation that supports the
five functional areas**, not a sixth peer capability. Keeping it visible
is useful because ADR depends on replaceable models, tools, external
sources, execution processes, and persistent storage, but its presence
must not force a false equivalence between capabilities and resources.

The conceptual classification of execution infrastructure as a cross-cutting
enabling foundation is established by this document. Its concrete
architectural representation, including whether it warrants a distinct
implementation layer, is left to Level 2.

No detailed infrastructure decomposition is approved by this document.

### 4.2. The Orchestrator is ADR's future central system

The Orchestrator is understood as the **future** central intellectual and
coordinating system of ADR. It combines and exercises capabilities such
as understanding goals, planning, decomposition, execution coordination,
critical evaluation, and result verification.

Therefore, the Orchestrator should not be listed as a peer functional
area alongside intellectual work, execution management, or quality
control. It is an architectural subject that uses and coordinates
capabilities across those areas.

The Orchestrator is **not** identical to the current LLM harness or a
particular model. It is the system ADR is moving toward, not the tool
being used to build it. This does not prescribe whether the eventual
implementation will be one process, several services, multiple agents, or
another arrangement.

### 4.3. Specialized roles are intentionally deferred

No fixed inventory of roles is being established at Level 1.

Parser, Auditor, Router, Researcher, and other specialized roles may be
introduced as the system evolves. The need for a role should follow from
a real responsibility and a justified boundary, not from a desire to
populate an architecture diagram.

The system should remain open to such extensions without requiring that
they all be designed now.

### 4.4. GUI is a means of owner interaction

A GUI may be an important user-facing client, but the underlying
capability is interaction with the owner. The architecture should not
confuse a particular presentation technology with the function it
serves.

No GUI or CLI implementation decision is made here.

### 4.5. Skills belong to memory and learning

Skills are included in memory and learning at this level. Their future
internal complexity may justify dedicated components or services, but
that is not a reason to elevate them to a peer functional area now.

### 4.6. Do not mix functional decomposition with implementation structure

The Level 1 areas do not map one-to-one to CMake targets, libraries,
services, processes, agents, or repository directories.

A functional boundary can later be implemented by one or several
components. Conversely, one component may support multiple functional
areas. Those decisions require further analysis and should not be
inferred from this document.

### 4.7. Terminology note: the name "ADR"

The name "ADR" is used in two senses in this project: the name of the
system being built, and the document type Architecture Decision Record.
This overlap is a small terminology trap, not an architectural issue, but
the project glossary should account for it to avoid confusion.

## 5. Principle of autonomy and delegation of authority

### 5.1. The principle

**The authority of the Orchestrator scales with the irreversibility of
the action, the radius of its consequences, and the degree of externality
— whether the action involves external systems and resources.**

Because these three dimensions are not linear, the required authorization
level is set by the **worst of the three**: a low score on one dimension
does not compensate for a high score on another. A technically reversible
action may still carry irreversible external consequences, and that
externality must be weighed on its own.

### 5.2. Initial orientations of authority

These are initial orientations, not an exhaustive authorization matrix.
The detailed matrix is deferred to a later stage.

-   **Autonomous:** investigation, method selection, hypothesis testing,
    decomposition within the approved plan, read, build and test in a
    sandbox.
-   **Autonomous within an isolated working space:** preparing drafts,
    documents, proposals and patches.
-   **Requires authorization:** changing production source files,
    CMake/build configuration, tests, adding or removing dependencies.
-   **High bar, explicit owner authorization:** commit/push, changing the
    project goal, approved architecture decisions, contracts and
    standards.
-   **Not permitted without separate explicit authorization:**
    irreversible external actions and deletion of user data.

### 5.3. Special decision on work-plan change (initial stage)

At this initial stage, **changing the work plan requires owner
authorization.**

The Orchestrator may independently detect a problem, investigate it,
prepare an alternative plan and submit a proposal. It may **not** switch
to a new plan on its own.

The owner decides when to relax this constraint. The Orchestrator is not
entitled to raise its own level of autonomy on its own initiative.

### 5.4. Tasks and execution

The distinction must be kept explicit:

-   Creating task records **within the approved plan** is autonomous.
-   Creating a task that **changes the plan or its boundaries** requires
    agreement.
-   Creating a task does **not**, by itself, grant authorization for its
    execution.
-   Execution is subject to the same authority constraints as the actions
    it entails.

### 5.5. Drafts and approved artifacts

Document status must be unambiguous. A draft does **not** become an
approved artifact automatically.

The physical arrangement for storing drafts is left to Level 2.

Changing skills and other own methods is also evaluated by its actual
blast radius, and is not treated as automatically safe.

## 6. Independent auditing: separation of contexts

The separation of the executor and auditor contexts is **mandatory**.

The auditor receives:

-   the original goal;
-   the acceptance criteria;
-   the source materials needed;
-   the work result;
-   the evidence.

Until it has completed its own evaluation, the auditor does **not**
receive the Orchestrator's conclusion or its argumentation.

A single model may perform both roles, but the contexts must be
separated. This is not absolute independence, but a substantially stronger
protection against anchoring.

Two information flows must be kept separate:

-   **executor → owner:** the patch, the diff, the argumentation and the
    proposal for agreement;
-   **executor → auditor:** the materials for an independent check,
    without the Orchestrator's conclusion.

These channels must not contaminate the independent evaluation.

## 7. What is agreed --- and what is not

### Agreed

1.  ADR is decomposed at this stage in broad functional terms, into five
    functional areas.
2.  The architecture is open and should be extensible.
3.  Specialized roles and components will emerge as justified needs
    become clear.
4.  The Level 1 proposal is a working foundation, not a frozen module
    structure.
5.  Execution infrastructure is a cross-cutting enabling foundation, not
    a sixth peer functional area.
6.  The Orchestrator is ADR's future central system, not the current
    harness or a particular model.
7.  GUI is a means of owner interaction, not a separate fundamental
    function.
8.  Skills belong within memory and learning at this level.
9.  Authority scales with irreversibility, radius of consequences and
    externality; the authorization level is set by the worst of the three.
10. Independent auditing is ensured by separation of the executor and
    auditor contexts.
11. Premature decomposition and speculative component proliferation
    should be avoided.
12. The next design step is Level 2 functional decomposition.

### Not agreed or not decided

This discussion does **not** decide:

-   the final number or names of software components;
-   the number, identity, or topology of agents;
-   whether each functional area maps to one module, service, or
    process;
-   the detailed internal decomposition of the Orchestrator;
-   the detailed architecture of memory, learning, or Skills;
-   the GUI, CLI, or external harness;
-   implementation technologies or infrastructure choices;
-   the exhaustive authorization matrix (deferred; only initial
    orientations are fixed here);
-   the physical storage of drafts (deferred to Level 2);
-   when, if ever, the initial work-plan authorization constraint is
    relaxed;
-   the implementation roadmap or authorization to begin coding.

## 8. Relationship to the current implementation

The current MVP has a limited Task domain and lifecycle, repository
abstraction, and InMemory/SQLite persistence adapters, with contract and
smoke-test coverage.

This is an initial implementation foundation related primarily to
execution management and persistence. It is not yet an autonomous
engineering agent and does not already provide the full capabilities
described in this functional decomposition.

This document does not authorize implementation changes, commits, or
pushes. It records architectural understanding only.

## 9. Guiding principle

**First identify the capabilities ADR must possess. Introduce roles,
components, and implementation boundaries only when the responsibilities
and evidence justify them.**

The goal is an extensible architecture, not an architecture diagram
crowded with speculative entities.

The immediate next step is Level 2 functional decomposition, preserving
the same discipline: deepen the understanding of the capabilities
without prematurely turning them into a fixed component inventory.
