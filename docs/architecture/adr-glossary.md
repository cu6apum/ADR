# ADR Glossary

**Version:** 0.1
**Status:** Draft for Owner Review
**Date:** 2026-12-12
**Basis:** `docs/terminology-audit-2026-12-12/TERMINOLOGY-INVENTORY.md`, Revision 2
(commit `3bcc226`), and the Owner review positions of 2026-12-11/12 recorded there.
**Identifier:** none assigned — the identifier register families do not include a
glossary family; any allocation would be an Owner decision at commit time.

## Purpose and use

A practical reference for architecture and implementation work. Not an
encyclopedia of ADR nouns: strict terminology applies only where architectural
boundaries, responsibility, authority, and contracts depend on it; everything
else stays ordinary language (Owner position, inventory 2026-12-11).

Three classes of entries:

- **Class 1 — normative terms.** Established meaning and authority.
- **Class 2 — required distinctions.** Relationships between concepts that must
  not be conflated; each explains the relation, not two parallel definitions.
- **Class 3 — open terms.** Used in documents without an approved definition.
  No definitions are invented to fill gaps.

**Authority marking.** Every entry cites its source and the source's status.
Approved sources establish project-wide definitions; sources marked *(draft)* or
*(working foundation)* do not — entries relying on them are marked **pending**
and carry the approval dependency. Marking rule: an entry is marked **pending**
when its definition has no Approved-source anchor; entries anchored by an
Approved source (ADR-STD-001, Level 2, ADR-CONTRACT-001) carry no pending
marker, and supplementary draft or working-foundation sources keep their
per-source status citations. The glossary does not resolve architectural
questions: where a term requires an architectural decision, the decision belongs
to the level that owns it, and the entry stays open.

| Source | Status |
|---|---|
| Level 1 (`ADR-functional-decomposition-level-1-2026-12-05.md`) | working architectural foundation — **not Approved** until an explicit Owner decision |
| Level 2 (`adr-level-2-functional-decomposition-manifest.md`) | **Approved** (v0.2) |
| Level 3 (`adr-level-3-implementation-architecture.md`) | Draft for Owner Review |
| Level 4 (`adr-level-4-detailed-design.md`) | Draft for Owner Review |
| ADR-STD-001 (`interface-contract-standard.md`) | **Approved** (v1.0) |
| ADR-CONTRACT-001 (`task-repository-contract.md`) | **Approved** |
| ADR-CONTRACT-002 (`ADR-contract-002.md`) | Draft for Owner Review |
| ADR-CONTRACT-003 (`ADR-contract-003.md`) | Owner Review |
| AQ-001 / AQ-002 (`open-arch-questions/ADR-open-questions.txt`) | AQ-001: established direction, not an open question; AQ-002: open, deferred |
| ARCH-PROPOSAL-007 | Proposed — not an approved decision |
| Scope guardrail (`.agents/skills/adr-scope-discipline/SKILL.md`, rule 3) | project skill record |

---

## Class 1 — Normative terms

### Category terms

**1. functional area**
One of the five broad areas of Level 1: Interaction with the owner; Intellectual
work; Execution management; Quality control; Memory and learning (L1 §3 —
working foundation). The five are interconnected responsibilities within one
system, not independent subsystems or workflow stages (L2 §1 — Approved).
*Relations:* execution infrastructure is **not** a sixth peer area (L1 §3, §4.1);
an area is not a software component (L3 §2 — draft) and does not map one-to-one
to implementation forms (L1 §4.6); an area may be realized by several elements,
one element may span several areas (L3 §2/§4 — draft). See Class 2 #1.
*Source:* L1 §3 (working foundation); L2 §1 (Approved); L3 §2/§4 (draft).

**2. functional responsibility**
A responsibility within a functional area (L3 §4 — draft). Level 2 defines where
responsibilities lie and how areas interact (L3 §2; L2 §1 — Approved).
*Relations:* a functional responsibility is not an architectural element (L3
§2/§4); separation of responsibilities does not by itself prove or require a
separate software component (C3 §2.2 — Owner Review; ARCH-PROPOSAL-007 §3).
See Class 2 #1.
*Pending:* the compact definition is Level 3 §4 (Draft for Owner Review);
Approved Level 2 uses the term normatively (L2 §2 principle) without defining it.
*Source:* L3 §4 (draft); L2 §1 (Approved).

**3. architectural element**
"A distinguishable part of the implementation architecture that carries
responsibilities and owns a boundary" (L3 §4 — draft). It is neither a
functional area, nor a functional responsibility, nor a software component (L3
§3.2, §4). *Relations:* an element is realized by one or several software
components; a component realizes one or several elements (L3 §4). Established
elements: Domain, Repository, Application entry (L3 §6.1); defined at draft
depth: Orchestrator, Owner interaction, Quality control, Task Management (L3
§6.2). See Class 2 #1.
*Source:* L3 §4 (draft — **pending** Owner approval of Level 3).

**4. software component**
"An independently identifiable architectural unit, normally represented by a
CMake build target or another explicitly declared unit in the ADR architecture"
(ADR-STD-001 §2 — **Approved**). Its declared boundary defines which symbols,
interfaces, and data formats other components are authorized to depend on;
boundaries MUST be documented in the component inventory and MUST be consistent
with the build dependency graph (STD §2). *Relations:* a component realizes one
or several elements (L3 §4 — draft); the number and names of components are not
decided at Level 1 (L1 §7 — working foundation). See Class 2 #1, #10.
*Source:* ADR-STD-001 §2 (Approved).

### Participant terms

**5. role**
A role performed by a participant. Normative anchor (L2 §2 — **Approved**):
references in Level 2 records to the Orchestrator, Auditor and executor denote
functional roles and responsibilities, **not** permanently assigned agents or
model identities; assignment is dynamic. Specialized roles (parser, auditor,
router, researcher, and others) may emerge over time; the need for a role must
follow from a real responsibility and a justified boundary (L1 §2, §4.3 —
working foundation). *Relations:* a role is not an architectural element or a
software component (L2 §2; L1 §4.6). Other contexts where "role" appears —
governance role (STD §10.1), composition/wiring role (`component-boundaries.md`)
— are not separate architectural entities; see Recorded Owner positions.
*Source:* L2 §2 (Approved); L1 §4.3 (working foundation).

**6. agent / participant**
*Agent:* used in the sources for work-performing participants alongside models
and tools (L2 §3.3); no source gives a compact definition. **Working
clarification** (Owner-taxonomy wording, not a source definition): an
intellectual participant. In ADR-STD-001 (**Approved**) "automated agent" is a
governance category: participants include human developers and
automated agents (§8); the Project Owner role cannot be delegated to an
automated agent; recommendations, reviews, and verification reports from agents
are advisory evidence and do not constitute approval (§10.1). The number,
identity, or topology of agents is not decided (L1 §7 — working foundation); no
functional area is permanently tied to a particular model or agent (L2 §2 —
Approved). *Participant:* the broadest term — any party to the process, human or
automated (STD §8, §10.1). *Related contract term:* **actor** (C3 §1.2 — Owner
Review): a Consumer is "any authorized actor"; an actor can be a software
component, so "actor" in contracts is broader than "agent". See Class 2 #1.
*Source:* STD §8/§10.1 (Approved); L2 §2 (Approved).

**7. model (AI model)**
A replaceable source of intellectual capabilities (L2 §2 — **Approved**: "Existing
models are replaceable providers of intellectual capabilities"; one model may
perform multiple responsibilities, and multiple models may contribute to one
responsibility). Per Owner position, unqualified "model" means AI model; the
other sense requires a qualifying combination — domain model, data model,
lifecycle model, provenance model, authority model (see Class 2 #3). The
Orchestrator is not identical to a particular model (L1 §4.2). *Relations:*
models are execution-infrastructure means (L1 §4.1); "model provider" is the
replaceable source concept (L2 §2; L3 §10 — draft).
*Source:* L2 §2 (Approved).

**8. tool**
An execution-infrastructure means used by the system (L3 §6.3 — draft: "Tools
and external information sources — means used by the system"; L1 §4.1 — working
foundation). Listed among replaceable model providers, executors, tools and
other resources (L4 §4.4 — draft). *Relations:* distinct from model (source of
intellectual capabilities) and agent (see #6); tools are one kind of
execution-infrastructure "means" (see #15). The meta-sense "the tool being used
to build ADR" (L1 §4.2) is a contrastive usage, not a term of art.
*Pending:* the definition rests on Level 3 §6.3 (Draft for Owner Review) and
Level 1 §4.1 (working foundation); no Approved source defines the term.
*Source:* L3 §6.3 (draft); L1 §4.1 (working foundation).

**9. Orchestrator**
One subject described at three levels — **cross-level correspondence rules, not
sequential lifecycle states** (Owner position):

- *Level 1 §4.2 (working foundation):* the **future** central intellectual and
  coordinating system of ADR; not a peer functional area; not identical to the
  current LLM harness or a particular model; the implementation arrangement (one
  process, several services, multiple agents) is not prescribed.
- *Level 2 §2 (Approved):* a **functional role** and responsibility — not a
  permanently assigned agent or model identity; assignment is dynamic.
- *Level 3 §6.2.1 (draft):* an **architectural element** — the central
  coordinating element; owns coordination and integration across functional
  areas; does not own the intellectual content of a solution, independent
  assessment, or Owner acceptance.

*Correspondence rule:* each level describes the same subject in its own
category — Level 1 states what ADR must be capable of (future system), Level 2
states where the responsibility lies (functional role), Level 3 fixes structure
and boundary (architectural element). Reading any one level's description as
exhaustive of the others is a category error. *Contract-side characterisation*
(C3 §1.2, §2.3 — Owner Review): consumer and holder of the engineering
decision — a relation to contracts, **not a fourth category** (Owner correction
1, 2026-12-12). *Invariants:* not a peer functional area; not a model or the
current harness; role assignment dynamic (L2 §2; L3 §10). See Class 2 #4.
*Source:* L1 §4.2 (working foundation); L2 §2 (Approved); L3 §6.2.1 (draft).

**10. Auditor**
The role responsible for independent assessment within Quality Control (L2 §3.4
— **Approved**; L1 §6 — working foundation: separation of the executor and
auditor contexts is **mandatory**). The Auditor must not receive the
Orchestrator's conclusion or preceding analysis before completing the
independent assessment (L2 §3.4; L3 §6.2.3 — draft); this does not require
structural separation of Quality Control from the Orchestrator (L2 §3.4).
*Relations:* distinct from analytical self-evaluation inside Intellectual Work
(L2 §3.2 — Approved: "Analytical evaluation performed during solution development
is distinct from independent verification of the resulting work, which belongs
to Quality Control"); "evaluator" (an empty stub filename) is **not** an
established term — see Class 2 #6.
*Source:* L2 §3.4 (Approved); L1 §6 (working foundation).

**11. Owner / Project Owner**
The human owner of ADR; the ultimate authority for approving supported interface
contracts (Tier 2 and Tier 3), exceptions to ADR-STD-001, and the classification
of code as exploratory prototype or production implementation (STD §10.1 —
**Approved**). This role cannot be delegated to an automated agent (STD §10.1);
final acceptance always remains the exclusive decision of the Owner (L2 §5 —
Approved). *Relations:* distinct from the ownership relation — see Class 2 #12;
Owner Interaction is the functional area carrying this relationship (L1 §3.1;
L2 §3.1).
*Source:* STD §10.1 (Approved); L2 §5 (Approved).

**12. interface / contract**
*Interface (STD §2, §9 — Approved):* a **public interface** is an externally
exposed interface (Tier 3), intentionally exposed beyond its owning component
for authorized external components or integrations; a **Tier 2** interface is an
internal component interface between a producer and its consumers within the
architecture; an interface with a documented contract is a **supported
interface**. The public/private distinction is determined by architectural
component boundaries and declared dependencies, **not** merely by file names,
directory structure, C++ access specifiers, or namespace names (STD §2).
*Contract (STD §10 — Approved):* "The contract is the authoritative agreement
between components. Implementation code is required to conform to it, not to
redefine it." Lifecycle: Draft → Review → Approved → Implemented → Verified →
Deprecated/Retired (STD §6). Contracts record interfaces between architectural
elements (L3 §7.1 — draft). A distinct contract is not a distinct component
(ARCH-PROPOSAL-007 §4 B — proposed record). See Class 2 #8, #10.
*Source:* ADR-STD-001 §2/§6/§9/§10 (Approved).

### Object terms

**13. Approved Artifact**
A result that has attained an approval status, as used in Level 1 §5.5; "this is
a status, not a storage concept" (C2 §1.1 — draft). A draft does **not** become
an approved artifact automatically (L1 §5.5 — working foundation). *Pending:*
defined only in a draft contract and a working-foundation level; not yet an
approved project-wide definition. *Relations:* distinct from Stored Object — see
Class 2 #11; approval status also applies to experience ("accepted experience",
L2 §3.5 — Approved).
*Source:* C2 §1.1 (draft — **pending**); L1 §5.5 (working foundation).

**14. Stored Object**
A discrete piece of digital content persistently retained under ADR-CONTRACT-002,
including original input materials, documents, images, generated files, execution
results, and supporting evidence (C2 §1 — draft). A **Logical Stored Object** is
the continuing identity across versions; a **Stored Object Version** is one
immutable instance with its own reference (C2 §3). Storage is independent of Task
and interaction-thread lifecycle (C2 §8). *Pending:* the definition depends on
C2's approval status — C2 is Draft for Owner Review; until it is approved, the
term's project-wide force is pending. *Relations:* distinct from Approved
Artifact — see Class 2 #11; the category "persistence beyond the repository"
with which C2 §13 (draft) associates it is deliberately not modeled as a single
architectural element (L3 §6.3 — draft).
*Source:* C2 §1/§3 (draft — **pending** approval of C2).

### Infrastructure term

**15. execution infrastructure**
The cross-cutting **enabling foundation that supports the five functional
areas** (L1 §4.1 — working foundation); **not a sixth peer functional area**
(L1 §3, §7 — working foundation). The technical means that make the system's
capabilities possible: replaceable models, tools, external information sources,
execution processes, and persistent storage (L1 §4.1; L3 §6.3 — draft). Its items are called **means** (L1 §4.1; L2 §4; L3
§6.3; L4 §4.4). *Deferral chain:* L1 §4.1 leaves the concrete architectural
representation to Level 2; the Level 2 manifest does not take it up; L3 §6.3
(deferred) leaves the decomposition open; C2 §13 (draft) **proposes** a
component interpretation of Stored Object Storage and defers its concrete
responsibility, boundary, and interaction design to Level 4 — a proposal inside
a contract under review, **not an approved architectural placement**; the SOS
boundary question remains open (Class 3 #5). *Relations:* distinct from
cross-cutting functional responsibilities and from cross-cutting architectural
concerns — see Class 2 #9.
*Pending:* the classification rests on Level 1 §4.1 (working foundation — not
Approved until an explicit Owner decision); Level 3 §6.3 is draft.
*Source:* L1 §4.1 (working foundation); L3 §6.3 (draft).

---

## Class 2 — Required distinctions

**1. functional area / functional responsibility / architectural element /
software component.**
A chain of levels, not four names for one thing: Level 1 areas state what ADR
must be capable of; Level 2 responsibilities state where responsibility lies
within an area; Level 3 elements are the structural units that carry those
responsibilities and own boundaries; components are the build units that realize
elements. Realization relations (L3 §2/§4 — draft): an element is realized by one
or several components; a component realizes one or several elements; an element
may span several areas; one area may be realized by several elements. Negative
rules: an area is not a component (L3 §2); a responsibility is not an element
(L3 §2/§4); responsibility separation does not prove or require a separate
component (C3 §2.2 — Owner Review); areas do not map one-to-one to CMake
targets, libraries, services, processes, agents, or directories (L1 §4.6).
Guardrail: "Do not turn functional capabilities into assumed software components
or dedicated agents" (scope guardrail, rule 3).

**2. functional capability vs functional area.**
The sources currently use "capability" in several ways: L3 §4 equates a
functional area with "a fundamental capability"; L3 §3.2 assesses sufficiency
against "a particular functional capability" (implementation-scope unit); C2 §13
calls Stored Object Storage "one specific, bounded capability"; the guardrail
prohibits turning functional capabilities into assumed components. Whether
"functional capability" is identical to "functional area", a decomposition of
it, or a third concept is **unresolved** — see Class 3 #1. What this entry
prevents: treating "capability" as automatically area-equivalent, or as
justifying a component by itself.

**3. AI model vs domain model / data model.**
Unqualified "model" means **AI model** — a replaceable source of intellectual
capabilities (L2 §2 — Approved). The data/conceptual sense requires a qualifying
combination: domain model (L3 §6.1; C3 §2.2), data model (L4 §3.4), metadata or
provenance model (C2 §4.1, §5), lifecycle model (L4 §3.4), authority model
(L4 §4.7). The two senses are unrelated; mixing them produces false architectural
claims (for example, "the model owns the Task model" conflates a capability
source with the Domain element). Owner position, 2026-12-12: fix AI model as
the unqualified meaning; use qualifying combinations for the rest.

**4. Orchestrator: future system / functional role / architectural element.**
One subject, three level-specific descriptions, governed by the cross-level
correspondence rule in Class 1 #9 — **not** sequential lifecycle states (Owner
position). Level 1 states the future-system sense; Level 2 fixes the
functional-role sense with dynamic assignment (Approved rule); Level 3 fixes the
architectural-element boundary. The contract-side consumer/decision-holder
characterisation (C3) is a relation to contracts, not a fourth category. The
entry prevents both failures: collapsing the three senses into one, and treating
any single level's description as exhaustive.

**5. executor: functional role vs execution resource vs reporting actor.**
Three documented placements, not one unified definition. The only normative role
designation is the L2 §2 rule (Approved): references to executor in Level 2
records denote functional roles and responsibilities, not permanently assigned
agents or model identities. L2 §3.3 (Approved) **describes** the responsibility
of resource and executor allocation — "assigning work to available models,
agents, tools and other resources" — and uses "executors" as collaborating
output producers; it does not define the term. L3 §6.3 (draft) characterises
executors as "resources to which execution work is allocated", citing L2 §3.3 —
a deferred execution-infrastructure item; this is a draft characterisation, not
a Level 2 definition. L4 §3.8 (draft) describes behaviour: "An executor reports
the outcome of its work and provides the resulting materials". Records must
state which placement they mean; the glossary does not merge them.

**6. Auditor vs evaluator; independent audit vs analytical self-evaluation.**
**Auditor** is established (L2 §3.4 — Approved; L1 §6). **"Evaluator"** appears
only as an empty stub filename (`docs/architecture/contracts/evaluator.md`) and
is **not** an established term — two names for one apparent concept, with no
document linking them (inventory E1). Separately: **independent audit**
(Quality Control, L2 §3.4) is distinct from **analytical evaluation** performed
during solution development (Intellectual Work, L2 §3.2 — Approved). Resolution
of the stub-name conflict belongs to the separate stub cleanup after terminology
agreement (Owner ruling), not to this glossary.

**7. Task entity vs Engineering work item.**
**Task entity** — the domain entity `adr::core::Task` (C1 — Approved; C3 —
Owner Review; L3 §6.1 — draft). **Engineering work item** — the unit of
engineering activity in Levels 1–2 (L1 §5.4 task records; L2 §3.3 "executable
tasks"). Owner positions, 2026-12-12: capitalization alone does **not**
distinguish them (casing can depend on context and editorial style); the two
concepts are named explicitly; **the relationship between them remains open** —
see Class 3 #6. This entry prevents both failures: assuming the Level 2 work
item and the domain entity are the same object, and relying on casing as a
normative rule.

**8. Component boundary vs responsibility boundary vs encapsulation boundary vs
authorization boundary.**
Four established senses of "boundary" (inventory D3):

- *Component boundary* (STD §2 — Approved): declared; defines which symbols,
  interfaces, and data formats other components may depend on; documented in the
  component inventory; consistent with the build dependency graph.
- *Responsibility boundary* (L2 §7; L3 §6.2.1–§6.2.4, the per-element
  "Boundary." paragraphs): where responsibilities lie;
  does not by itself prove or require a component boundary (C3 §2.2).
- *Encapsulation boundary* (C1 §2 — Approved): the interface header; "a
  namespace is not an encapsulation boundary".
- *Authorization boundary* (L4 §4.7 — draft): authority routing constraints.

Owner position: **namespace names do not establish encapsulation or privacy
boundaries** — the public/private distinction is determined by declared
dependencies, not by file names, directory structure, C++ access specifiers, or
namespace names (STD §2 — Approved; C1 §2 — Approved).

**9. Cross-cutting functional responsibilities vs execution-infrastructure
foundation vs cross-cutting architectural concerns.**
Three distinct catalogues, already distinguished in the sources:

- *Cross-cutting functional responsibilities* (L2 §4 — Approved): responsibilities
  extending across areas — risk discovery, authorization routing, handling of
  significant new information, reconciliation. L2 §4 states they are distinct
  from the execution-infrastructure foundation.
- *Execution-infrastructure foundation* (L1 §4.1 — working foundation): the
  physical and technical **means** supporting execution (Class 1 #15).
- *Cross-cutting architectural concerns* (L3 §9 — draft): **governing
  constraints** on every element — authority, sufficiency-vs-authority,
  independent verification, state management, observability. L3 §6.3 states the
  concerns are distinct from the enabling means.

The distinction prevents treating a constraint, a means, and a responsibility
catalogue as one "cross-cutting" blob.

**10. Contract vs component.**
A distinct **contract** is not a distinct **component**, and the two are not the
same claim (ARCH-PROPOSAL-007 §4 B — proposed record); no norm limits a
component to a single contract (same source). Contracts record interfaces between
architectural elements (L3 §7.1 — draft); components are build units (STD §2 —
Approved). What this prevents: inferring "new contract → new component" or
"responsibility split → component split" without an architectural decision
(C3 §2.2 — Owner Review).

**11. Stored Object vs Approved Artifact.**
Approved Artifact is a **status**, not a storage concept (C2 §1.1 — draft); the
contract never determines, records, or implies approval status (C2 §1.1). A
Stored Object may be presented for acceptance and may attain Approved Artifact
status; storage does not confer status, and a draft does not become an approved
artifact automatically (L1 §5.5 — working foundation). Both terms are currently
defined in pending sources (C2 draft; L1 working foundation) — see Class 1 #13,
#14.

**12. Project Owner vs ownership relation.**
**Project Owner / Owner** (capitalised) — the human participant and ultimate
authority (STD §10.1 — Approved; Class 1 #11). **Ownership relation** — who may
mutate state, or what a component owns: "explicit owner", "owning element" (L3
§9.4 — draft); the "Owns" column of the component inventory; "architectural
ownership" (C1 §1 — Approved). STD §10.1 itself uses both words in one sentence
("the human owner of ADR"). Rule: the participant is a defined term; ownership
is a relation, not a participant.

---

## Class 3 — Open terms

No definitions are invented here. Each entry states current usage, what remains
unresolved, and which document or activity should settle it.

**1. functional capability.**
*Current usage:* L1 §1/§2 (what the system must be capable of; fundamental
capabilities); L3 §4 equates a functional area with "a fundamental capability";
L3 §3.2 uses "a particular functional capability" as the implementation-scope
unit; C2 §13 (draft) uses "one specific, bounded capability"; the scope
guardrail prohibits turning functional capabilities into assumed components.
*Unresolved:* whether the concept is identical to functional area, a
decomposition of it, or a third concept — no single anchor in the sources
(inventory A2). *Settled by:* an Owner decision for this glossary; if the
decision would change Level 1 or Level 3 meaning, it must be returned to those
levels — the glossary wording cannot settle an architectural question.

**2. interaction thread.**
*Current usage:* ADR-CONTRACT-002 only (draft): §1, §2, §3.3, §8, §11 —
lifetime-independence rules ("An interaction thread does not own the lifetime of
stored objects it references"). *Unresolved:* defined nowhere in any source; its
relation to the Owner Interaction functional area (L1 §3.1; L2 §3.1) is not
recorded. *Settled by:* Owner ruling recorded in the inventory — keep as an open
term, do not invent a definition; any definition belongs to a future design
activity that does not yet have a named document (C2 §11 places interaction-thread
history and ownership out of the contract's scope).

**3. execution activity.**
*Current usage:* L4 §3.8 (draft) — "Completion of an execution activity does
not, by itself, imply completion of the corresponding Task"; C2 §3.3/§8 (draft) —
references do not identify execution activities; relationships are managed
outside the contract. *Unresolved:* defined nowhere; its relation to Task,
executor reporting (L4 §3.8), and work representation is not recorded. *Settled
by:* the Level 3 Execution Management design (deferred, L3 §6.3/§11) and/or an
Owner ruling; AQ-002 governs work representation (open, deferred).

**4. architectural layer.**
*Current usage:* AQ-001 (established direction — verified record): the layered
architecture with Ports & Adapters and inward-pointing dependencies names five
technical layers — Domain, Application, Infrastructure, Presentation, Composition
Root — which "are responsibility/dependency-direction boundaries, not five
architectural levels of ADR, and not every Level 3 architectural element maps to
one layer". STD §3.1 (Approved) requires "Architectural layer and component
ownership" in contract identity. ARCH-PROPOSAL-007 ties namespace `adr::app` to
"Application layer per AQ-001". *Unresolved:* whether STD §3.1's "architectural
layer" means AQ-001's technical layers is not recorded; the layer ↔ element ↔
component relation is only partially stated (AQ-001: not every element maps to
one layer). *Settled by:* an Owner terminology decision for this glossary on the
correspondence; AQ-001 itself is an established direction and is not re-litigated
here.

**5. provider (contract-side meaning).**
*Current usage:* "model provider" — the replaceable source of intellectual
capabilities (L2 §2 — Approved; L3 §6.3/§10 — draft); "the provider" in C2
(draft) — the party responsible for storing, retrieving, and describing Stored
Objects (C2 §2); stub names llm-provider / memory-provider / skill-provider —
terms no document establishes (inventory E1). *Unresolved:* the contract-side
meaning. Owner position, 2026-12-12: "provider" in CONTRACT-002 does **not**
establish a standalone software component; the contract describes the provider's
responsibility, and SOS's architectural placement is itself an open question.
Proposed formulation (a proposal, **not** an approved definition): *provider —
the party that implements the provision of the capability described by the
contract; its concrete architectural and software form is determined separately.*
*Settled by:* Owner approval of the formulation for this glossary; the concrete
form belongs to the Stored Object Storage boundary work (not started).

**6. Engineering work items ↔ Task entities — the relationship.**
*Current usage:* two concepts are named (Class 2 #7): Task entity (`adr::core::Task`,
Approved contract) and Engineering work item (L1 §5.4; L2 §3.3). *Unresolved:*
whether Level 2's "executable tasks" are the same objects as `adr::core::Task`.
The convergence is plausible — Task Management exists precisely to control such
records (L3 §6.2.4) — but it is an inference, not a recorded decision. Owner
positions: capitalization is not the rule; the relationship remains open. *Settled
by:* the Level 3 Execution Management decomposition (deferred; AQ-002 governs
work representation — open, deferred until implementation evidence requires a
decision) and the Task Management Level 4 design; whichever level decides must
record it there.

---

## Recorded Owner positions (2026-12-11/12)

Preserved without reinterpretation; each is cross-referenced to the entry that
carries it.

1. `service` remains an ordinary word, not a normative architectural entity; it
   is not entered into the architectural dictionary unless a real need arises
   (inventory B4).
2. `process` and `service` must not be merged into one definition (inventory B4,
   correction 4).
3. Capitalization alone does not distinguish Task entity from Engineering work
   item (inventory C3, correction 3; Class 2 #7).
4. The relationship between Task entity and Engineering work item remains open
   (Class 3 #6).
5. `provider` in CONTRACT-002 does not establish a standalone software component
   (inventory E2, correction 2; Class 3 #5).
6. The Orchestrator's three architectural contexts are explained by cross-level
   correspondence rules, not presented as sequential lifecycle states (inventory
   B7, correction 1; Class 1 #9, Class 2 #4).
7. A functional responsibility or capability does not automatically justify a
   software component (L3 §2/§4 — draft; C3 §2.2 — Owner Review; guardrail rule
   3; Class 2 #1, #2).
8. Namespace names do not establish encapsulation or privacy boundaries (STD §2
   — Approved; C1 §2 — Approved; Class 2 #8).
9. `harness` has two different usages — LLM/external harness (L1 §4.2, §7; L3
   §6.2.1/§6.2.2/§10) and contract test harness (C1 §0/§2 — Approved) — which
   must be kept apart (inventory B6; Owner ruling: separate the two senses).
10. `interaction thread` and `execution activity` remain open; no definitions
    are invented (Class 3 #2, #3).
11. `resource` is not defined unless a genuinely necessary need appears
    (inventory E4; Owner ruling).

---

## Established / Implemented collision — record and required Owner decision

**The collision (inventory D9, correction 5; evidence G5).** One word, two
maturity states:

- L3 §6 (draft): "**Established** — exists in the current implementation."
- L3 §3.3 (draft): "'established' mechanisms and decisions mean those defined by
  Levels 1 and 2 or by previously adopted Level 3 decisions. It does **not** mean
  that the corresponding mechanisms must already have been implemented."

The collision is already live in committed records, which use the second sense:
the Task Management task document's status is "Established and recorded… The
boundary is decided and recorded; **not implemented**"; `component-boundaries.md`
uses "established fact, provisional mechanism" and "not yet established" (graph
consistency); ARCH-PROPOSAL-007 §7 uses "nothing is established and nothing is
recorded".

**Candidate distinction (a terminology proposal — NOT an approved change):**

- `Implemented` — exists in the current implementation.
- `Established` — decided and recorded by an adopted architectural decision.

Supporting fact: ADR-STD-001 §6 (Approved) already uses "Implemented" as a
contract-lifecycle status meaning "one or more implementations exist", so the
candidate aligns with the approved standard's vocabulary.

**Required Owner decision (recorded separately; not taken by this document):**

- (a) adopt the rename candidate — requires a Level 3 amendment (protected
  document; explicit authorisation) and a check of the record-level status
  vocabulary ("Established and recorded", "met/unmet", "provisional", inventory
  G8);
- (b) keep both senses with an explicit qualifier rule;
- (c) defer.

Until decided: do not silently redefine existing status vocabulary; Level 3 is
not modified by this glossary; records concerning Stored Object Storage must not
call it "established" in either sense.

---

## Maintenance note

This glossary is a reference, not a decision record. Class 3 entries are settled
in the documents or activities named in each entry, never by glossary wording.
When an Owner decision lands, the affected entry moves class or is updated in a
new version of this document; the inventory remains the evidence base. Source
corrections identified during the audit (the Established/Implemented rename
candidate, stub cleanup, the contract directory split) are tracked separately and
are **not** performed by this document.
