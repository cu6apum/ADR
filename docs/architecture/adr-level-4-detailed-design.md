# ADR Level 4 --- Detailed Design

**Status:** Draft for Owner Review
**Version:** 0.1
**Date:** 6 December 2026

## 1. Purpose

Level 4 defines the detailed design of architectural elements established at Level 3, producing the specifications necessary for their implementation at Level 5.

It translates architectural responsibilities, boundaries, contracts, dependencies and interaction mechanisms into sufficiently precise design decisions, internal structures, algorithms and behavioural rules.

Level 4 details the implementation architecture established at Level 3. It does not redefine that architecture or introduce architectural decisions that belong to Level 3.

Detailed design is developed incrementally, in preparation for the implementation of particular capabilities or architectural elements. The entire system does not need to be fully detailed before implementation can begin.

## 2. Relationship to Other Architectural Levels

Level 4 builds upon the decisions established at the preceding levels:

- **Level 1 — Functional Architecture:** establishes the fundamental capabilities ADR must possess.
- **Level 2 — Functional Decomposition:** defines the responsibilities, boundaries and interactions constituting those capabilities.
- **Level 3 — Implementation Architecture:** establishes the architectural elements, their responsibilities, boundaries, contracts, dependencies and interaction mechanisms.
- **Level 4 — Detailed Design:** specifies how particular architectural elements and their internal structures are designed for implementation.
- **Level 5 — Implementation:** creates, tests and integrates the working system.

Level 4 consumes the architectural decisions of Level 3 and produces detailed design specifications for Level 5.

It must preserve the distinction between functional responsibilities, architectural elements and their eventual software implementation.

## 3. Scope of Detailed Design

Detailed design addresses the internal construction and behaviour of an architectural element to the extent required for its intended implementation.

Depending on the element and its responsibilities, detailed design may include:

### 3.1 Internal Structure

- Internal parts and their responsibilities.
- Relationships and interactions between internal parts.
- Internal organisation and separation of concerns.
- Relevant object, module or other implementation structures.

### 3.2 Interfaces and Contracts

- Concrete interface definitions.
- Operations, parameters and return values.
- Data structures and representations.
- Preconditions, postconditions and invariants.
- Error and exceptional conditions.

Contracts must comply with ADR-STD-001 and the applicable approval lifecycle. Detailed design does not authorize implementation against an unapproved contract, except where an explicitly authorized exploratory prototype is permitted by the standard.

### 3.3 Behaviour and Algorithms

- Operational behaviour of the element.
- Algorithms and processing rules.
- Relevant sequences of operations.
- State transitions and behavioural invariants.
- Handling of normal and exceptional execution paths.

### 3.4 Data Design

Where applicable:

- Internal data models.
- Persistence structures and schemas.
- Data validation and integrity rules.
- Data transformations and serialization.
- Data lifecycle and retention behaviour.

When a capability involves Memory and Learning (Level 1 §3.5; Level 2 §3.5), detailed design may address the lifecycle of knowledge, skills and experience. This lifecycle is an independent design subject: it may use storage and persistence mechanisms, but it is not reducible to repository data lifecycle, persistence or retention design. The Memory and Learning mechanisms and lifecycle model are not defined at this stage.

### 3.5 Concurrency and Resource Lifecycle

Where applicable:

- Concurrent execution and synchronization.
- Ownership and lifetime of resources.
- Coordination of parallel operations.
- Cancellation and termination behaviour.
- Protection against relevant race conditions and inconsistent states.

### 3.6 Failure Handling and Recovery

Where applicable:

- Recognized failure conditions.
- Error propagation and handling.
- Recovery and retry behaviour.
- Preservation of consistency after failures.
- Relevant degradation and termination behaviour.

### 3.7 Verification Design

Detailed design identifies the properties and behaviours that must be verified during implementation.

Depending on the element, this may include:

- Verifiable design invariants.
- Expected behaviour and boundary conditions.
- Test scenarios and expected outcomes.
- Relevant integration and failure scenarios.
- Traceability between requirements, design decisions and verification.

Detailed verification procedures, independent assessment responsibilities and system-wide Quality Control mechanisms remain governed by their respective architectural responsibilities and standards. Their design must not be prematurely replaced by local implementation-level decisions.

### 3.8 Task Completion and Status Transition Authority

Completion of an execution activity does not, by itself, imply completion of the corresponding Task.

An executor reports the outcome of its work and provides the resulting materials. The Orchestrator evaluates this information in the context of the Task and determines the appropriate next action, including whether a Task status transition is warranted.

The Orchestrator may delegate bounded decision-making authority within the permissions and constraints established by ADR. Such delegation does not transfer the architectural responsibility for task coordination to Task Management.

Task Management provides the controlled mechanism for carrying out authorized Task operations. It enforces the applicable lifecycle rules and persists the resulting state. It does not independently infer task completion from execution events or make engineering decisions on behalf of the Orchestrator.

A mechanical status transition triggered solely by an executor completion signal is therefore insufficient to constitute Task Management.

The topics above are applicable according to the element's actual requirements. They do not constitute a mandatory checklist requiring every element to have every category of design specification.

## 4. Design Constraints and Principles

Detailed design must comply with the following principles.

### 4.1 Architectural Conformance

Design decisions must preserve the responsibilities, boundaries, dependencies and interaction mechanisms established at Level 3.

A Level 4 decision must not silently change the implementation architecture.

### 4.2 Contract Compliance

Design must comply with approved contracts and applicable standards.

Any required contract must pass its applicable approval lifecycle before implementation begins, subject to explicitly permitted exceptions.

### 4.3 Cross-cutting Requirements

Detailed design must respect established cross-cutting requirements and constraints applicable to the element.

The absence of a designed mechanism does not remove the obligation to respect an established requirement or constraint.

This includes the observability constraint that observable behaviour must not depend on nondeterministic sources such as wall clock, randomness, thread scheduling or external state, unless the applicable contract defines those dependencies and their effects (Level 3 §9.5).

### 4.4 Extensibility

Design must preserve extension points where their necessity is justified by established and reasonably identified requirements.

It must avoid speculative abstractions, unnecessary generalization and universal mechanisms introduced solely for hypothetical future needs.

Detailed design of execution-infrastructure means (replaceable model providers, executors, tools and other resources, Level 3 §6.3) is scoped to the particular resource being integrated at the time. This preserves replaceability and avoids speculative generalization. Integrating a new resource does not, by itself, require a return to Level 3; a return is required only when the integration reveals a need to change an architectural element, boundary, dependency or contract (see §8).

### 4.5 Explicit Decisions

Material design decisions must be identifiable and distinguishable from:

- established requirements;
- assumptions;
- provisional decisions;
- unresolved questions.

An unresolved design issue must not be represented as resolved.

### 4.6 Proportionality

The depth and formality of detailed design must be proportionate to the element's responsibilities, complexity, risk and implementation scope.

Detailed design must provide sufficient precision for reliable implementation without producing documentation that has no corresponding engineering value.

### 4.7 Context Separation and Authority Model

Detailed design must preserve the mandatory context separation required for independent Quality Control assessment (Level 1 §6; Level 2 §3.4; Level 3 §6.2.3, §9.3), and must preserve the established authority and authorization model, including applicable authorization boundaries and routing (Level 1 §5; Level 2 §4.2; Level 3 §9.1). This preserves the established principles and boundaries of the authority and authorization model; the detailed authorization matrix and operational procedures deferred at Level 3 (§9.1) remain deferred and are not assumed to be established at Level 4.

These constraints must not be bypassed or undermined through internal data flows, shared state, context composition, or other detailed-design choices. They are design invariants, not optional properties.

## 5. Detailed Design Deliverables

Depending on the element and its implementation scope, Level 4 may produce:

- Detailed design specifications.
- Interface and data structure definitions.
- Behavioural and state-transition models.
- Algorithm descriptions.
- Persistence and data specifications.
- Error-handling and recovery specifications.
- Verification specifications.
- Design decision records.
- Traceability between requirements, architecture, design and verification.

These deliverables are not a mandatory document set for every architectural element.

Their purpose is to make the relevant design decisions sufficiently precise, explicit and verifiable for implementation.

The form of a deliverable may be textual documentation, diagrams, schemas, formal specifications or other suitable engineering artefacts.

Design decision records at Level 4 are local design notes documenting decisions made within established architectural boundaries. They are not, merely by being recorded, architectural decision records. Where a design decision requires changing an established architectural element, boundary, dependency or contract, it must be referred to the appropriate architectural level (see §7, §8). This clarification introduces no new ADR governance process.

## 6. Design Sufficiency Criterion

Detailed design sufficiency is assessed within an architecture that has already met the applicable Level 3 architecture-sufficiency criterion (Level 3 §3). This criterion assesses detailed-design sufficiency only; it does not duplicate or create a second assessment of Level 3 architecture sufficiency. Level 3 establishes architectural boundaries and identifies the required contracts and interaction mechanisms. Contracts required for a particular implementation are specified and approved before that implementation begins, in accordance with ADR-STD-001 (§3, §6).

Detailed design for a particular implementation scope is sufficiently defined when:

1. **Implementation responsibilities are clear.** The responsibilities and expected behaviour of the element within the implementation scope are understood.
2. **Required contracts are ready.** Interfaces and contracts necessary for the implementation have been specified and have passed the applicable approval lifecycle.
3. **Relevant behaviour is defined.** Internal behaviour, algorithms and state transitions are sufficiently specified for the intended implementation.
4. **Relevant failure conditions are addressed.** Applicable error handling, recovery and consistency expectations are sufficiently defined.
5. **Verification is supported.** The properties and behaviours requiring verification can be identified and related to the design.
6. **Architectural conformance is preserved.** The design complies with Level 3 decisions and applicable cross-cutting requirements and constraints.
7. **Unresolved issues remain visible.** No unresolved design issue or architectural gap is concealed as a resolved decision.

Sufficiency is assessed relative to the particular implementation scope under consideration.

It does not require the detailed design of every architectural element or capability before implementation of any part of ADR can begin.

If a required design decision cannot be made without changing an established architectural decision, the matter must be returned to Level 3.

## 7. Incremental Development and Design Evolution

Detailed design is developed incrementally as particular capabilities and architectural elements are prepared for implementation.

It may be refined during implementation when new information or implementation findings require clarification of decisions that remain within the established Level 3 architecture.

Such refinement must not invalidate approved contracts, bypass applicable standards or silently alter established architectural boundaries and responsibilities.

Where a proposed design change exceeds the authority of Level 4, it must be referred to the appropriate preceding architectural level.

Detailed design specifications should remain aligned with the actual implementation. Superseded decisions must not continue to be presented as current design.

## 8. Return to Level 3

Detailed design may reveal issues that cannot be resolved within the established implementation architecture.

Examples include:

- An architectural boundary that cannot support the required behaviour.
- An undocumented dependency or interaction.
- A conflict between established architectural decisions.
- A required capability that cannot be realized within the established architecture.
- A necessary extension point that has not been provided for.
- A cross-cutting requirement that cannot be satisfied by the established architecture.

Such issues must be returned to Level 3 for architectural analysis and resolution.

A local design workaround must not be presented as having resolved an architectural gap.

The result of any required architectural revision must be reflected in the relevant Level 3 decisions before dependent detailed design proceeds on the basis of the revised architecture.

## 9. What Level 4 Does Not Decide

Level 4 does not:

- Redefine the functional architecture established at Level 1.
- Change the functional responsibilities or boundaries established at Level 2.
- Redefine the implementation architecture established at Level 3.
- Introduce architectural elements or system-wide dependencies without Level 3 justification.
- Change system-wide authority, autonomy or ownership rules.
- Redesign the responsibilities of Orchestrator, Quality Control or other functional areas.
- Replace system-wide verification and Quality Control requirements with local design procedures.
- Prescribe implementation details that belong to Level 5.
- Require complete detailed design of the entire system before implementation begins.
- Introduce additional architectural levels.

## 10. Relationship to Implementation

Level 4 provides the detailed design basis for Level 5 implementation.

Level 5 realizes the design in working software and verifies the implementation against applicable requirements, approved contracts and detailed design specifications.

Implementation findings may require refinement of detailed design. Such refinements are permissible within the established Level 3 architecture.

Where implementation reveals an issue that cannot be resolved within Level 4 authority, the issue must be returned to the appropriate preceding level rather than concealed by an implementation-specific workaround.

## 11. Architectural Discipline

The purpose of Level 4 is to reduce implementation ambiguity and prevent avoidable design decisions from being made implicitly during coding.

It is not to anticipate every implementation detail, prescribe every line of code or produce a complete description of the future system before development begins.

Detailed design must be sufficiently precise to support reliable implementation, sufficiently limited to remain useful, and sufficiently consistent to preserve the integrity of the overall architecture.

**Level 4 details the architecture. Level 5 builds the system.**
