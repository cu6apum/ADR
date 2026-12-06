# ADR Architectural Design Note — Stored Object Provenance

**Status:** Draft for Owner Review  
**Scope:** Cross-cutting architectural concern  
**Related:** ADR-CONTRACT-002, Level 1 §3.5 (Memory and Learning), Level 2 Memory and Learning, Level 3 §6.3

## 1. Problem

Stored Object versioning alone does not explain how a particular result was produced.

ADR must be able to establish:

- which source materials were used;
- which versions were used;
- which actor or process performed the work;
- within which Task or independent work context the work occurred;
- which resulting stored objects were produced;
- how an integrated result relates to its contributing materials.

An interaction thread is not an adequate system-wide provenance boundary. Stored Objects may be referenced by multiple threads and Tasks, and their useful lifetime may exceed the lifetime of any particular interaction.

## 2. Proposed Principle

Stored Object provenance should be represented as a graph of relationships between stored objects, versions, activities, and responsible actors.

The graph MUST support many-to-many relationships.

It MUST NOT assume that:
- one stored object belongs to only one Task;
- one stored object belongs to only one thread;
- one output has only one input;
- all work follows a single linear history.

## 3. Conceptual Model

The provenance model should distinguish:

- **Stored Object:** identifiable logical material.
- **Stored Object Version:** immutable content instance.
- **Activity:** work performed that consumes or produces stored objects.
- **Actor:** agent, model, tool, or human responsible for an activity.
- **Context:** Task or independent work context in which an activity occurs.

Relationships should capture which versions were used and which versions were produced.

Stored Object, Stored Object Version, Activity, Actor, and Context are investigative hypotheses for how provenance might be modeled, not established architectural elements. Adopting or formalizing any of them belongs to Level 3 and would require its own justification; at this stage they are considered only as possible ways to represent provenance.

## 4. Orchestrator Integration

An Orchestrator-produced integrated result is a distinct stored object with its own version history.

Its provenance should identify the contributing stored objects and versions.

The Orchestrator's integration activity should be distinguishable from executor activities that produced the source materials.

The provenance record does not itself establish that a result is correct, accepted, or verified.

## 5. Architectural Constraints

- Provenance MUST NOT be inferred solely from filenames, thread history, or timestamps.
- Storage MUST NOT become responsible for engineering interpretation.
- Provenance MUST NOT automatically confer authority to modify Task state.
- Provenance MUST preserve the distinction between source material, derived material, and integrated results.
- The model SHOULD permit future extension to evidence, verification, and Memory and Learning.

## 6. Deferred Decisions

The following remain open:

- ownership and lifecycle of provenance records;
- required provenance relationships;
- granularity of activity recording;
- actor identity and attribution;
- provenance persistence and query mechanisms;
- integrity and audit requirements;
- integration with Quality Control and Memory and Learning.

## 7. Reference Practice

The W3C PROV family of specifications is a relevant reference for evaluating the conceptual model. It should be studied as an established vocabulary and design resource, not adopted wholesale as ADR architecture.

**Recommendation:** preserve provenance as a cross-cutting architectural concern and determine its concrete boundaries when the relevant Memory, Execution Management, and persistence designs are developed.
