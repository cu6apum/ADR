# ADR Interface Contract Standard

**Document ID:** ADR-STD-001  
**Version:** 1.0  
**Status:** Proposed  
**Scope:** All ADR components and integrations

## 1. Purpose

This standard defines mandatory requirements for designing, documenting, implementing, and verifying interfaces between ADR components.

Its purpose is to ensure that independently developed components remain compatible in both structure and behavior.

An interface is not considered sufficiently specified merely because its method signatures, data structures, or protocol schema are documented.

The contract must define observable behavior and remove ambiguity about responsibilities, assumptions, and guarantees.

Throughout this standard, *externally observable behavior* means any property of a component's interaction that a caller or another component can detect through return values, out-parameters, exceptions or error types, modifications to shared or persistent state, resource lifetime, or termination.

An internal mechanism — such as an internal variable, intermediate processing step, or in-process cache — is not itself part of the contract unless it affects behavior or guarantees observable across the component boundary. For example, cache implementation is private, but externally observable effects on response time, resource consumption, or external request counts may be contractually relevant.

Memory safety and defined (non-undefined) execution are always part of the contract. Undefined behavior is never an acceptable implementation outcome.

**Core principle: Specify the contract before implementing either side of the interface.**

## 2. Scope

For the purposes of this standard, a component is an independently identifiable architectural unit, normally represented by a CMake build target or another explicitly declared unit in the ADR architecture.

A declared component boundary defines which symbols, interfaces, and data formats other components are authorized to depend on. These boundaries MUST be documented in the component inventory or equivalent architectural records and MUST be consistent with the build dependency graph.

This standard applies to all declared component boundaries and interfaces, including:

- public C++ interfaces;
- interfaces between architectural layers;
- repository and storage abstractions;
- service interfaces;
- inter-process communication;
- JSON-RPC interfaces;
- data exchange formats;
- external provider and tool adapters;
- plugin interfaces introduced in future versions.

A public interface is an externally exposed interface classified as Tier 3 under §9. It is intentionally exposed beyond its owning component for use by authorized external components or integrations.

An interface classified under §9 as a Tier 2 internal component interface or a Tier 3 externally exposed interface, and having a documented contract under §3, is a supported interface. Governance in §5, §7, and §8 applies to all supported interfaces; the full specification depth in §3 applies only to externally exposed (Tier 3) interfaces.

The distinction between public interfaces and private implementation details is determined by architectural component boundaries and declared dependencies, not merely by file names, directory structure, C++ access specifiers, or namespace names.

Authorization to depend on a public interface is granted under the governance authority defined in §10.1.

Examples:

- A function in an anonymous namespace within a `.cpp` file is a private implementation detail.
- A header used exclusively within one component may contain private implementation declarations.
- A function or type exposed through a header or protocol explicitly designated for external use is a public interface when other components or integrations outside its owning component are authorized to depend on it.
- A component that depends on an undeclared internal symbol of another component creates an architectural boundary violation. Such accidental dependency does not automatically establish a supported public contract.

Every cross-component dependency MUST either be covered by an approved contract or be explicitly identified as an architectural violation.

Private implementation details that are not exposed through authorized component boundaries are outside the scope of this standard.

## 3. Mandatory Contract Specification

Every externally exposed public interface (Tier 3 in §9) MUST have a documented contract containing all sections specified below.

Internal component interfaces (Tier 2 in §9) MUST have a documented contract proportionate to their complexity and risk, covering at least the requirements necessary to prevent ambiguity and ensure safe interoperability.

Internal implementation details (Tier 1 in §9) do not require independent contracts, provided they remain within their declared component boundary.

Interfaces that have a contract under this section — Tier 2 and Tier 3 — are supported interfaces (see §2); §5, §7, and §8 govern them.

### 3.1. Identity and purpose

- Unique or unambiguous interface name.
- Contract version — a per-interface version, tracked independently of this standard's document version (see §10.2).
- Intended purpose.
- Architectural layer and component ownership.
- Explicit responsibilities.
- Explicit exclusions: what the interface does not provide.

### 3.2. Operations and data

For every operation, specify:

- operation name and signature;
- input parameters and their meaning;
- required and optional parameters;
- valid input ranges and constraints;
- output type and its exact semantics;
- possible outcomes;
- relevant state changes.

Data structures MUST define field meaning, types, units, nullability, constraints, and ownership where applicable.

For C++ interfaces, the contract MUST also specify:

- ownership and lifetime of passed and returned objects;
- value, reference, or pointer semantics;
- which side owns the underlying storage;
- exception-safety guarantee for each operation: no-throw, strong, basic, or no guarantee;
- the cost model of copying returned values where copying is part of the interface behavior.

The specified exception-safety guarantee MUST accurately describe the operation's behavior when an exception occurs. Implementations MUST NOT claim a stronger guarantee than they actually provide.

### 3.3. Preconditions and postconditions

Every operation MUST define:

- preconditions;
- postconditions;
- invariants that must remain valid;
- behavior when preconditions are not satisfied.

No implementation may silently assume undocumented preconditions.

### 3.4. Error semantics

The contract MUST distinguish:

1. Expected business outcomes.
2. Invalid input or violated preconditions.
3. Domain rule violations.
4. Infrastructure and operational failures.
5. Unexpected programming errors (internal defects).

For categories 1 through 4, specify representation and handling expectations.

Programming errors (category 5) are internal defects, not operational outcomes. They MUST NOT be presented as expected business outcomes, and their handling MUST NOT hide an invariant violation.

If continuing threatens the integrity of the state, fail-fast applies. Recovery is permitted only when the contract defines an explicit, safe recovery strategy.

A programming error MUST NEVER be masked as a normal operation.

Implementations MUST NOT silently convert one failure category into another.

### 3.5. Side effects and guarantees

Specify, where applicable:

- persistent state modifications;
- atomicity guarantees;
- transaction boundaries;
- idempotency;
- retry safety;
- ordering guarantees;
- resource ownership and lifetime;
- timeout and cancellation behavior;
- concurrency and thread-safety guarantees;
- determinism and the handling of nondeterministic inputs;
- externally observable resource consumption and operational limits where relevant.

Observable behavior MUST NOT depend on nondeterministic sources such as the wall clock, randomness, thread scheduling, or external state, unless the contract explicitly defines these dependencies and their effects on behavior.

When nondeterministic sources are part of the contract, their values or effects MUST be represented as explicit inputs or dependencies wherever reasonably possible.

The contract SHOULD define how such behavior can be controlled, tested, and reproduced. For example, time-dependent behavior may use an injected clock, and random behavior may use an injected generator or explicit seed.

The use of an external source does not exempt an implementation from deterministic and reproducible testing of the component's behavior under controlled inputs.

If a property is not guaranteed, explicitly state that it is unspecified or unsupported.

### 3.6. Compatibility

Specify:

- compatibility expectations;
- versioning rules;
- whether changes are backward-compatible;
- migration requirements;
- behavior when interacting with unsupported versions.

Changes to observable behavior are contract changes even when method signatures remain unchanged.

## 4. Normative Language

The terms MUST, MUST NOT, SHOULD, SHOULD NOT, and MAY are used as normative requirements.

- MUST / MUST NOT: mandatory requirements.
- SHOULD / SHOULD NOT: requirements that may be departed from only with documented justification.
- MAY: permitted optional behavior.

Implementations MUST NOT introduce additional externally observable behavior that contradicts or weakens the contract.

## 5. Contract Verification

Every supported interface MUST have an associated verification strategy, proportionate to its tier under §9.

As applicable, this includes:

- contract tests;
- boundary-value tests;
- invalid-input tests;
- failure-path tests;
- state-transition and invariant tests;
- compatibility tests;
- concurrency tests where concurrency is supported;
- deterministic tests using controlled external dependencies where applicable.

Contract tests MUST verify externally observable behavior rather than duplicate the implementation logic.

Contract tests MUST derive their expected behavior from the approved contract, not from the implementation being tested.

The same contract test suite SHOULD be executable against all interchangeable implementations of an interface.

Test fixtures and expected results MUST NOT rely on implementation-specific assumptions that are absent from the contract.

A component MUST NOT be accepted solely because its own implementation-specific unit tests pass.

## 6. Contract Lifecycle

The following lifecycle is mandatory:

1. **Draft** — contract is being defined.
2. **Review** — contract is checked for completeness, ambiguity, and consistency.
3. **Approved** — contract is authorized for implementation.
4. **Implemented** — one or more implementations exist.
5. **Verified** — implementations pass applicable conformance tests.
6. **Deprecated / Retired** — contract is scheduled for replacement or no longer supported.

Implementation MUST NOT begin against an unapproved contract, except for explicitly authorized exploratory prototypes.

An exploratory prototype MUST NOT be treated as a production implementation.

Whether code is an exploratory prototype or a production implementation is decided by the authority defined in §10.1, never by the author alone.

Prototype code MUST be isolated from production so that it cannot be adopted into service without re-entering this lifecycle.

## 7. Contract Changes

Any change to a supported interface's contract MUST include:

- documented rationale;
- impact analysis of dependent components;
- updated contract specification;
- updated verification tests;
- compatibility assessment;
- migration plan where required.

Breaking changes require explicit approval.

No component may independently redefine the semantics of a shared interface.

A change to this standard itself MUST be reviewed and approved under the governance rules in §10.1.

## 8. Ambiguity Rule

If a contract permits multiple reasonable interpretations of an observable behavior, it is incomplete.

The ambiguity MUST be resolved before implementation.

Participants, including human developers and automated agents, MUST NOT independently choose semantics for unspecified behavior when those semantics affect interoperability.

If behavior is intentionally unspecified, this MUST be explicitly documented.

The absence of a requirement MUST NOT be interpreted as permission to introduce arbitrary behavior that affects interoperability, safety, or documented guarantees.

This rule governs all supported interfaces (Tier 2 and Tier 3).

## 9. Definition of Done

The required depth of specification and verification is proportional to the interface's criticalness, complexity, and blast radius.

The following levels apply:

1. **Internal implementation detail** — no independent public contract is required, provided the implementation remains within its component boundary.
2. **Internal component interface** — requires a contract proportionate to its complexity and risk, sufficient to prevent ambiguity between its producer and consumers.
3. **Externally exposed interface** — requires the full contract specification, review, approval, and verification defined by this standard.

Proportionality scales the effort and depth of documentation and testing. It MUST NOT weaken mandatory requirements for externally exposed interfaces.

An externally exposed interface is considered complete only when:

- its contract is documented;
- its contract has been reviewed and approved;
- its implementation conforms to the contract;
- applicable contract tests pass;
- dependent components can rely on its documented guarantees;
- no unresolved ambiguity remains in its observable behavior.

## 10. Governance

This standard is mandatory for all ADR development participants, including human developers, automated agents, and external contributors.

Architectural decisions may introduce additional requirements but MUST NOT silently weaken this standard.

Exceptions require explicit documented approval.

**The contract is the authoritative agreement between components. Implementation code is required to conform to it, not to redefine it.**

### 10.1. Authority

The Project Owner is the ultimate authority for approving supported interface contracts (Tier 2 and Tier 3), exceptions to this standard, and the classification of code as exploratory prototype or production implementation.

The Project Owner is the human owner of ADR who holds final responsibility for project direction, architectural approval, and acceptance of significant changes. This role cannot be delegated to an automated agent.

The Project Owner may delegate technical review and recommendations to other participants, including automated agents, but retains final approval authority unless an explicit governance change is adopted.

A contract author, including an automated agent, MUST NOT self-approve its own contract.

An implementation author MUST NOT be the sole authority accepting that implementation.

Recommendations, reviews, and verification reports from agents are advisory evidence. They do not constitute approval.

All approvals and exceptions MUST be explicitly documented in the relevant project records.

### 10.2. Relationship to ADR decision records

This standard (ADR-STD-001) specifies how interfaces must be specified, implemented, and verified.

ADR decision records (ADR-NNN) document architectural decisions that shape the system and may impose additional constraints on interfaces.

Each interface contract has its own version, independent of the version of this standard and the version of any ADR decision record.

A change to this standard does not automatically change the version of every interface contract. An interface version changes when its own specified contract changes.

An ADR decision record MUST NOT silently waive or weaken a requirement of this standard.

If an ADR decision record and this standard appear to conflict:

1. The conflict MUST be explicitly identified and documented.
2. Until the conflict is resolved, the more restrictive requirement governing safety, integrity, or externally observable behavior applies where it can be determined without introducing another contradiction.
3. The Project Owner MUST resolve the conflict explicitly.
4. Resolution MUST be recorded through the applicable change process in §7, including an update to the standard or decision record where necessary.
5. Any approved exception MUST be explicit, scoped, justified, and documented. It MUST NOT be inferred from an architectural decision or implementation choice.

No implementation may independently resolve a conflict between this standard and an ADR decision record.
