# ADR Terminology Inventory — working collection

**Status:** Working collection for Owner review. **Not a glossary.** Contains no
normative definitions of its own; every definition below is quoted from a source
document. The glossary is drafted only after this inventory is reviewed and
approved (Owner direction, 2026-12-11).

**Revision 2 — 2026-12-12.** Owner verdict on revision 1: working basis
**accepted**, not yet fully ready for the Glossary transition. Five corrections
applied in this revision (B4 service, B7 Orchestrator, C3 Task/task, D9
established, E2 provider), each marked with the Owner's position. A second pass
over the three document groups the first pass did not cover is recorded in
**Part G** (`component-boundaries.md`, `principles.md`, ARCH-PROPOSAL-007 and
its sibling task record). The Glossary organization instruction is recorded
before the closing section. Awaiting Owner review of this revision.

**Date:** 2026-12-12
**Method:** direct reading of all sources plus case-insensitive occurrence counts
and context extraction. No term was classified from memory; every sense listed
below is backed by a quoted location.

**Sources scanned (9):**

| Short | File |
|---|---|
| L1 | `docs/architecture/ADR-functional-decomposition-level-1-2026-12-05.md` (417 lines) |
| L2 | `docs/architecture/adr-level-2-functional-decomposition-manifest.md` (380) |
| L3 | `docs/architecture/adr-level-3-implementation-architecture.md` (580) |
| L4 | `docs/architecture/adr-level-4-detailed-design.md` (283) |
| STD | `docs/standards/interface-contract-standard.md` (327) |
| C1 | `docs/contracts/task-repository-contract.md` (ADR-CONTRACT-001, 355) |
| C2 | `docs/contracts/ADR-contract-002.md` (278) |
| C3 | `docs/contracts/ADR-contract-003.md` (326) |
| REG | `docs/identifier-register.md` (223) |

Adjacent documents noted but not inventoried (outside the Owner's stated scope):
`docs/open-arch-questions/ADR-provenance.md`, ARCH-PROPOSAL-006 and its task
record. **Revision 2:** the Owner-directed second pass added `component-boundaries.md`,
`principles.md` (empty — see G1), ARCH-PROPOSAL-007
(`task-management-component-boundary.md`) and its sibling record
`task-management-boundary-establishment-task.md`; findings are in Part G.

**Flag legend:**

- `[DEF]` — a normative definition exists in the sources (quoted below).
- `[UNDEF]` — used as a term but defined nowhere in the sources.
- `[MULTI]` — one word, several distinct senses across or within documents.
- `[XCAT]` — the term is used across several of the Owner's categories.
- `[SYN]` — candidate case of different terms for one concept, or one concept
  carried by several names.
- `[OK]` — single consistent sense found; no action obvious.

**Occurrence counts** are case-insensitive substring/word matches per source,
collected 2026-12-12; they indicate density, not correctness.

The Owner's category table (direction of 2026-12-11) was written in Russian. This
inventory refers to the categories by their English names — functional area,
functional capability, architectural element, software component, role, agent,
model, service, tool, artifact, stored object — which map one-to-one onto the
table entries. Where the Owner proposed a definition in Russian, it is rendered
in English and marked as translated.

---

## Part A — the four category terms

### A1. functional area

**Occurrences:** L1=7, L2=9, L3=14, L4=1, C3=1.

**What the sources establish:**

- L1 §3: "The agreed Level 1 decomposition contains **five** broad functional
  areas. Execution infrastructure is not a sixth peer area; it is a cross-cutting
  enabling foundation." The five (§3.1–§3.5): Interaction with the owner;
  Intellectual work; Execution management; Quality control; Memory and learning.
- L1 §1: the document describes "what the system must be capable of doing, not a
  decision about how many software components, agents, services, modules, or
  specialized roles must exist."
- L1 §4.6: "The Level 1 areas do not map one-to-one to CMake targets, libraries,
  services, processes, agents, or repository directories."
- L2 §1: "The five functional areas are interconnected responsibilities within one
  system, not independent subsystems or sequential workflow stages."
- L3 §2: "A functional area (Level 1) is not a software component."
- L3 §4: "a **functional area** (Level 1) — a fundamental capability".
- L4 §2: "Level 1 — Functional Architecture: establishes the fundamental
  capabilities ADR must possess."

**Senses found:** one consistent sense — the five L1 areas, plus the explicit
negative rule that execution infrastructure is not an area.

**Category per Owner taxonomy:** this *is* the Owner's first category —
functional area.

**Flags:** `[OK]`, with one anchor for the glossary: L3 §4 characterises an area
as "a fundamental capability" — this ties A1 to A2 and must be carried into the
glossary deliberately, not by accident.

### A2. capability / functional capability / capable

**Occurrences:** capabilit-: L1=14, L2=6, L3=21, L4=7, C1=3, C2=1; capable:
L1=3, L2=1, L3=1.

**Senses found (at least five):**

1. *System capabilities in general* — L1 §1 "what the system must be capable of
   doing"; L1 §2 "identify fundamental capabilities of the system"; L4 §2
   "establishes the fundamental capabilities ADR must possess".
2. *≈ functional area* — L3 §4 "a functional area (Level 1) — a fundamental
   capability"; L1 §4.4 "the underlying capability is interaction with the owner"
   (GUI is a means, the capability is the area).
3. *Unit of implementation scope* — L3 §3.1–§3.2: the Sufficiency Criterion
   determines whether the architecture "is sufficiently defined to begin
   implementing a particular functional capability"; L3 §9.2; L4 §1 "in
   preparation for the implementation of particular capabilities".
4. *Bounded feature within a category* — C2 §13: "Stored Object Storage is one
   specific, bounded capability within that category" (the category being
   "persistence beyond the repository").
5. *Implementation/adapter feature* — C1 §8: "neither implementation is held to
   the other's capabilities"; "persistence is a SQLite capability, not a common
   one".

Also: L1 §4.2 / L3 §6.2.1 — the Orchestrator "combines and exercises
capabilities" / "uses and coordinates capabilities" (sense 1 applied to one
subject).

**Category per Owner taxonomy:** the Owner's second category — functional
capability — has **no single anchor** in the sources. Sense 2 equates capability
with functional area; sense 3 treats "a capability" as a smaller unit that an
implementation scope is assessed against; sense 4 applies the word to a component
feature. These are not the same concept.

**Flags:** `[MULTI]`, `[XCAT]`. **Open question for the glossary (not resolved
here):** is "functional capability" (Owner's category) identical to "functional
area", a decomposition of it, or a third concept? L3 §4's equation
(area = fundamental capability) and L3 §3's "particular functional capability"
as implementation unit point in different directions. The SOS investigation ran
into exactly this: C2 §13 calls Stored Object Storage "a bounded capability"
while also calling it "a standalone software component".

### A3. architectural element / element

**Occurrences:** "architectural element": L3=19, L4=12, C2=2, C3=2; element
(bare): L3=58, L4=21, C2=2, C3=3.

**Normative definition — L3 §4 (lines 154–172), quoted in full substance:**

> Level 3 must define "architectural element" sufficiently to distinguish it
> from: a **functional area** (Level 1) — a fundamental capability; a
> **functional responsibility** (Level 2) — a responsibility within a functional
> area; a **software component** (ADR-STD-001 §2) — an independently
> identifiable build unit, normally a CMake target or another explicitly declared
> unit…
>
> An architectural element is a distinguishable part of the implementation
> architecture that carries responsibilities and owns a boundary. … An element is
> realized by one or several software components; a component realizes one or
> several elements; an element may span several functional areas.

Reinforced by:

- L3 §2 (lines 52–57): "A functional area (Level 1) is not a software component.
  A functional responsibility (Level 2) is not an architectural element. An
  architectural element (Level 3) is not necessarily a CMake target or a single
  code module. One element may span several functional areas; one functional area
  may be realized by several elements; one element may be realized by several
  build components."
- L3 §3.2 condition 2: "An architectural element is a distinguishable part of the
  implementation architecture with its own responsibilities and boundaries; it is
  neither a functional area, a functional responsibility, nor a software
  component."
- L4 §2 (line 29): "It must preserve the distinction between functional
  responsibilities, architectural elements and their eventual software
  implementation."

**Established inventory of elements (L3):** §6.1 Established — Domain
(`adr_core`), Repository (`adr_repo_api` + `adr_repo` + `adr_sqlite_repo`),
Application entry (`adr`). §6.2 Defined here — Orchestrator, Owner interaction,
Quality control, Task Management. §6.3 Deferred — memory and learning; model
providers; executors; tools and external information sources; persistence beyond
the repository.

**Senses found:** one consistent sense. Bare "element" in L3/L4 always means
architectural element. C2 §13 uses the phrase correctly ("not a dedicated
architectural element at Level 3").

**Category per Owner taxonomy:** this *is* the Owner's third category —
architectural element. `[DEF]`, `[OK]`.

**Note for the glossary:** L3 §4 is the only place where all four category terms
are defined against each other in one passage. It is the natural anchor for the
glossary's Part A, but it defines element *by contrast*; the positive definition
is one sentence ("a distinguishable part of the implementation architecture that
carries responsibilities and owns a boundary").

### A4. software component / component

**Occurrences:** "software component": L1=2, L3=4, C2=1, C3=6; component
(bare): STD=33, C3=19, L3=13, L1=12, C1=8, C2=8, REG=3; "build component": L3=1.

**Normative definition — STD-001 §2 (line 28), quoted:**

> For the purposes of this standard, a component is an independently
> identifiable architectural unit, normally represented by a CMake build target
> or another explicitly declared unit in the ADR architecture.

Plus the boundary rule (STD §2, line 30): "A declared component boundary defines
which symbols, interfaces, and data formats other components are authorized to
depend on. These boundaries MUST be documented in the component inventory or
equivalent architectural records and MUST be consistent with the build dependency
graph."

L3 §4 restates it for architectural reasoning (see A3).

**Cross-category rules found:**

- L1 §1, §4.6, §7: the number and names of software components are not decided at
  Level 1; areas do not map one-to-one to components.
- L3 §2: "one element may be realized by several build components".
- C3 §2.2: "This separation is between **architectural responsibilities**, not
  between software components. A functional or responsibility boundary does not,
  by itself, prove or require a separate software component, library, or process…
  Whether these responsibilities are realized as one or several software
  components is a Level 4 decision."
- C2 §13: "Stored Object Storage is a standalone software component classified as
  execution infrastructure (Level 1 §4.1)."

**Related words used as parallel implementation forms (never defined):** module,
library, process, service, target (see B8, and D-list below). L1 §4.6 lists
"CMake targets, libraries, services, processes, agents, or repository
directories" as the things areas do not map to; L3 §13 lists "components,
services, processes, or agents".

**Category per Owner taxonomy:** this *is* the category term (Software
component). `[DEF]`, `[OK]` — but note the definition is standard-scoped ("for
the purposes of this standard"); L3 §4 extends it to architecture. The glossary
should state that the STD definition governs.

---

## Part B — participant terms

### B1. role

**Occurrences:** L1=14, L2=2, L3=3, STD=1, C3=1, REG=1.

**Senses found (three):**

1. *Functional role / responsibility* — L2 §2 (lines 49–52), the normative rule,
   quoted: "References in this manifest to the Orchestrator, Auditor and executor
   denote functional roles and responsibilities, not permanently assigned agents
   or model identities. Their assignment is dynamic…"
2. *Specialized participant role that may emerge* — L1 §2: "Roles such as parser,
   auditor, router, researcher, and others may emerge over time"; L1 §4.3: "No
   fixed inventory of roles is being established at Level 1… The need for a role
   should follow from a real responsibility and a justified boundary, not from a
   desire to populate an architecture diagram"; L1 §9: "Introduce roles,
   components, and implementation boundaries only when the responsibilities and
   evidence justify them."
3. *Governance role* — STD §10.1: "The Project Owner is the human owner of ADR
   who holds final responsibility… **This role** cannot be delegated to an
   automated agent."

Also L3 §10: "Dynamic role assignment — functional responsibilities are assigned
to available resources; no area is permanently tied to a model or agent"; L3 §10
"several actors may decompose the same objective from different roles".

**Category per Owner taxonomy:** the Owner's role category — a role performed by
an agent or another participant. `[MULTI]` — senses 1 and 2 are close but not identical (sense 1 is a
responsibility-denotation rule inside L2; sense 2 is an open catalogue of future
participant roles); sense 3 is a governance usage. The glossary must decide
whether "role" covers the Project Owner's governance role or whether that is a
distinct sense.

### B2. agent / participant / actor

**Occurrences:** agent: L1=12, L2=5, STD=6, L3=2, REG=1; participant: STD=3,
L3=1; actor: L3=3, C2=1, C3=2.

**What the sources establish:**

- *Agent* — an intellectual participant, always discussed as something **not yet
  fixed**: L1 §1 "not a decision about how many… agents… must exist"; L1 §7
  "the number, identity, or topology of agents" not decided; L2 §1 "does not
  prescribe… concrete agents"; L2 §2 "no functional area is permanently tied to
  a particular model or agent". In STD, "automated agent" is a governance
  category: §8 "Participants, including human developers and automated agents";
  §10.1 "This role cannot be delegated to an automated agent", "Recommendations,
  reviews, and verification reports from agents are advisory evidence. They do
  not constitute approval."
- *Participant* — the broadest term: any party to the process, human or
  automated (STD §8, §10.1 "other participants, including automated agents";
  L3 §3.1 "the authority of the participants").
- *Actor* — contract usage: C3 §1.2 defines Consumer as "Any authorized actor
  (the Orchestrator, or another authorized component)". **An actor can be a
  software component**, not only an intellectual participant. C2 §3.3 lists "a
  Task, interaction thread, execution activity, or actor" as things references do
  not identify.

**Flags:** `[SYN]` — three overlapping words for participants with different
scopes: participant ⊇ agent; actor is contract-scoped and can denote a component.
The Owner's category list has Agent but not participant/actor; the glossary needs
all three, with the containment rule stated. `[XCAT]` for actor (component vs
intellectual participant).

### B3. model / model provider

**Occurrences:** model: L2=10, L3=18, L4=7, L1=6, C2=4, C3=3, C1=2, STD=1.

**Senses found (two, unrelated):**

1. *AI model — source of intellectual capabilities* — L2 §2: "ADR does not
   develop or train new AI models. Existing models are replaceable providers of
   intellectual capabilities"; "One model may perform multiple responsibilities,
   and multiple models may contribute to one responsibility"; L1 §4.2 "not
   identical to the current LLM harness or a particular model"; L1 §6 "A single
   model may perform both roles" (executor and auditor); L3 §10 "Replaceable
   model providers — intellectual capabilities are provided by replaceable
   models; no capability is bound to a particular model or harness".
2. *Data / conceptual model* — L3 §6.1 Domain "adr::core::Task domain model";
   C3 §2.2 "the **Domain** (adr::core) owns the Task model"; C2 §109 "provenance
   model", §163 "The metadata model MUST permit future extension", §238
   "system-wide provenance model"; L4 §66 "Internal data models", §72 "lifecycle
   model", §183 "state-transition models", §4.7 "authority and authorization
   model"; STD §102 "cost model".

**Flags:** `[MULTI]` — the single most overloaded word in the corpus. The Owner's
proposed category definition for Model — a source of intellectual capabilities
(translated from the Owner's Russian formulation) — fixes sense 1; sense 2
needs a different word or an explicit qualifier ("data model", "domain model").
Note also: "model provider" (L2 §2, L3 §6.3/§10) is the *replaceable source*
concept; the empty stub `docs/architecture/contracts/llm-provider.md` narrows to
"LLM" (see Part E).

### B4. service

**Occurrences:** L1=5, L3=1, STD=2. **No definition anywhere.**

**Usages:** L1 §1 "how many software components, agents, services, modules, or
specialized roles must exist"; L1 §4.2 "one process, several services, multiple
agents, or another arrangement"; L1 §4.5 "may justify dedicated components or
services"; L1 §4.6 and §7 (parallel implementation forms); L3 §13 "components,
services, processes, or agents"; STD §2 "service interfaces" (an interface type
within the standard's scope); STD §6 "adopted into service" (production usage).
Empty stub: `docs/architecture/contracts/application-service.md` (0 bytes).

**Flags:** `[UNDEF]`. **Owner review 2026-12-12 (correction 4):** the earlier
proposed definition — a running program process, or the service it provides —
conflated **two distinct concepts** (process and service). They must not be merged
into one definition. The Owner is not convinced that ADR currently needs
`service` as a normative term at all.

**Recorded position:** `service` may remain an ordinary word and is **not entered
into the architectural dictionary as a standalone entity** unless a real need
arises. "Service" appears only inside enumerations of implementation forms that
the documents deliberately leave open, which supports that position. Consequence
for the cleanup track: the stub filename `application-service.md` (E1) must be
reconciled with this decision — either renamed to an established term or removed
in the separate stub cleanup after terminology agreement.

### B5. tool

**Occurrences:** L1=4, L2=3, L3=3, L4=1, STD=1.

**Senses found:**

1. *Execution-infrastructure means used by the system* — L1 §4.1 (tools among
   "models, tools, external information sources, processes, and persistent
   storage"); L2 §1 "built on existing AI models, tools and computational
   resources"; L2 §3.3 "assigning work to available models, agents, tools and
   other resources"; L3 §6.3 "**Tools and external information sources** — means
   used by the system (Level 1 §4.1)"; L4 §4.4 "execution-infrastructure means
   (replaceable model providers, executors, tools and other resources…)".
2. *The tooling used to build ADR (meta sense)* — L1 §4.2: the Orchestrator "is
   the system ADR is moving toward, **not the tool being used to build it**".

STD §2 lists "external provider and tool adapters" among interface types.

**Category per Owner taxonomy:** the Owner's tool category — a means of performing
concrete operations — matches sense 1. `[MULTI]` minor — sense 2 is a one-off contrastive use; worth a
note, not a rename. Overlap with "means": tools are one kind of means (see D6).

### B6. harness

**Occurrences:** L1=3, L3=3, C1=2. **No definition.**

**Senses found (two, unrelated):**

1. *LLM / external harness* — L1 §4.2 "not identical to the current LLM
   harness"; L1 §7 "the GUI, CLI, or external harness" (not decided); L3 §6.2.1
   same phrase; L3 §6.2.2 "client/harness-agnostic"; L3 §10 "no capability is
   bound to a particular model or harness".
2. *Contract test harness* — C1 §0: "The only consumer that exists today is the
   shared contract test harness"; C1 §2: "the shared contract test harness
   (`tests/repository_contract.hpp`)".

**Flags:** `[MULTI]`, `[UNDEF]`. Same word for the AI tooling environment and
for a test fixture. The glossary must separate them (or rename the test usage).

### B7. Orchestrator

**Occurrences:** L1=11, L2=13, L3=20, L4=4, C2=1, C3=6.

**Three architectural contexts (Owner review 2026-12-12, correction 1: these are
the categories; the contract-side characterisation below is a relation, not a
fourth category — recording it as one would create a new category confusion
while removing an old one):**

- L1 §4.2 — *future system*: "understood as the **future** central intellectual
  and coordinating system of ADR… an architectural subject that uses and
  coordinates capabilities… **not** identical to the current LLM harness or a
  particular model… This does not prescribe whether the eventual implementation
  will be one process, several services, multiple agents, or another
  arrangement." Also L1 §4.2: "should not be listed as a peer functional area".
- L2 §2 (lines 49–52) — *functional role*: the normative rule quoted under B1.
  L2 §3.4, §4.2–§4.4, §5: Orchestrator conclusions, authorization routing,
  reconciliation responsibility.
- L3 §6.2.1 — *architectural element*: "The Orchestrator is ADR's central
  coordinating element (Level 1 §4.2)… It is an architectural subject that uses
  and coordinates capabilities; it is not a peer functional area and is not
  identical to the current LLM harness or a particular model." Boundary: owns
  coordination and integration across functional areas; does not own intellectual
  content, independent assessment, or Owner acceptance. §9.1: authority scales
  with irreversibility/radius/externality.

**Contract-side characterisation (a relation to contracts, recorded separately so
as not to create a new category confusion):**

- C3 — *consumer and decision-holder*: §1.2 Consumer "Any authorized actor (the
  Orchestrator, or another authorized component)"; §1.2 "Engineering decision…
  belongs to the Orchestrator's intellectual responsibility (Level 2). Task
  Management never makes it"; §2.3 exclusions.
- C2 §8: "An Orchestrator-produced integrated result MUST be stored as an
  independently identifiable stored object."

**Flags:** `[XCAT]` — the term appears in three architectural categories (future
system / functional role / architectural element) plus a contract-side relation
(consumer/decision-holder). The sources do not contradict each other — each level
speaks in its own category and L2's rule explicitly bounds L2 usage — but nothing
states the cross-level rule, and the reader is currently left to reconstruct the
relations between the meanings. The glossary entry must carry: which sense applies
at which level, **explicit transition rules between the senses** (Owner question
3, 2026-12-11: the rules must be explicit, not implied), and the invariants (not
a peer area; not a model; not the current harness; role assignment dynamic).

### B8. executor

**Occurrences:** L1=4, L2=13, L3=7, L4=3, C2=1, C3=2. Empty stub
`docs/architecture/contracts/executor.md` (0 bytes).

**Senses / placements found:**

- L1 §6 — *context in the auditing separation*: "The separation of the executor
  and auditor contexts is **mandatory**"; information flows "executor → owner"
  and "executor → auditor".
- L2 §2 rule — *functional role* (quoted under B1). L2 §3.3 "Resource and
  executor allocation — assigning work to available models, agents, tools and
  other resources"; L2 §4.1 "Every executor must identify and assess relevant
  risks"; §4.3 reporting policy; §4.4 multiple independent executors.
- L3 §6.3 — *deferred execution-infrastructure item*: "Executors — resources to
  which execution work is allocated (Level 2 §3.3). A contract stub exists in
  `docs/architecture/contracts/`." §11 deferred list includes "executors".
- L4 §3.8 — *actor reporting outcomes*: "An executor reports the outcome of its
  work and provides the resulting materials. The Orchestrator evaluates this
  information…"
- C3 §2.3: Task Management does not "assign executors, dependencies, or
  resources". C2 §1: "execution results" context.

**Flags:** `[XCAT]` — executor is simultaneously a functional role (L2), an
infrastructure resource class (L3 §6.3), and a reporting actor (L4 §3.8). L2 §3.3
itself blends role and resource: allocation assigns work "to available models,
agents, tools and other resources" — the executor *is* whatever resource is
assigned. The glossary must state whether "executor" names the role, the
resource, or both, and how that relates to agent/model/tool.

### B9. auditor

**Occurrences:** L1=8, L2=5, L3=2. Empty stub `docs/architecture/contracts/evaluator.md`
(0 bytes).

**What the sources establish:**

- L1 §6 — auditor as the second context in mandatory separation; receives goal,
  acceptance criteria, source materials, work result, evidence; does not receive
  the Orchestrator's conclusion before completing evaluation.
- L2 §2 rule — functional role (quoted under B1). L2 §3.4 Quality Control:
  "Independent audit — conducting an independent assessment…"; "The Auditor
  remains responsible for ensuring that an assessment is not presented as
  conclusive when these conditions are not met"; §5: "The Auditor must
  independently provide a positive conclusion."
- L3 §6.2.3 / §9.3 — context separation is a boundary property of the Quality
  control **element**; "the Auditor must not receive the Orchestrator's conclusion
  or preceding analysis before completing the independent assessment".

**Flags:** `[SYN]` — the documents use **Auditor** everywhere, while the empty
stub in `docs/architecture/contracts/` is named **evaluator.md**. Two names, one
apparent concept, no document linking them. Also note L2 §3.4 "Analytical
evaluation performed during solution development is distinct from independent
verification of the resulting work" — "evaluation" itself carries a second,
distinct sense (self-evaluation inside Intellectual Work vs independent audit).
The glossary must resolve Auditor vs evaluator and the evaluation senses.

### B10. Owner (Project Owner) / owner (ownership)

**Occurrences:** owner: L1=14, L2=30, L3=20, L4=3, STD=9, C1=21, C2=2, C3=11,
REG=12.

**Senses found (two):**

1. *The Project Owner — human participant and ultimate authority* — STD §10.1
   (normative): "The Project Owner is the ultimate authority for approving
   supported interface contracts (Tier 2 and Tier 3), exceptions to this
   standard, and the classification of code as exploratory prototype or
   production implementation. The Project Owner is the human owner of ADR who
   holds final responsibility for project direction, architectural approval, and
   acceptance of significant changes. This role cannot be delegated to an
   automated agent." L2 §5: "Final acceptance always remains the exclusive
   decision of the Owner." L1 §3.1 Owner Interaction is the functional area for
   this relationship.
2. *Ownership relation / owning element* — L3 §9.4: "State that crosses or
   outlives a single element — Task state, shared context, persisted results —
   has an **explicit owner**. Ownership defines who may mutate it… internal state
   representation is private to the **owning element**." C1 §1 "Architectural
   ownership"; C1 §2 "Component boundary, ownership, consumers"; L3 §6.1 table
   column "Owns / boundary"; component-boundaries.md uses "Owns" as a column.
   Note STD §10.1 itself mixes both: "the human **owner** of ADR".

**Flags:** `[MULTI]` — participant vs ownership relation, frequently adjacent in
the same sentence (L3 §9.4; STD §10.1). The glossary must fix the participant
sense (capitalised "Project Owner" / "Owner") and the relation sense
("ownership", "owning element"), and state that documents may use both.

---

## Part C — object terms

### C1. artifact / Approved Artifact

**Occurrences:** L1=2, C2=3.

**What the sources establish:**

- L1 §5.5 "Drafts and approved artifacts": "Document status must be unambiguous.
  A draft does **not** become an approved artifact automatically. The physical
  arrangement for storing drafts is left to Level 2."
- C2 §1.1 (normative terminology section, quoted): "**Approved Artifact.** A
  result that has attained an approval status, as used in Level 1 §5.5
  ('Drafts and approved artifacts'). This is a status, not a storage concept."
  And: "The two concepts are distinct. This contract never determines, records,
  or implies the Approved-Artifact status of anything; it only stores, retrieves,
  and describes Stored Objects."

**Flags:** `[DEF]` for Approved Artifact (C2 §1.1 + L1 §5.5). `[OK]` — the
status-vs-storage separation is already explicit. Note for the glossary: "draft"
itself is used both as a document status (L1 §5.5, and every document header
"Draft for Owner Review") and as stored content; the two should be separated
there too. Also L2 §3.5 "approved experience" and L2 §6 "preserves approved
experience" — approval status applied to knowledge, a third usage site.

### C2. stored object

**Occurrences:** C2=76, C3=5, REG=1. **Defined only in C2.**

- C2 §1.1: "**Stored Object.** A discrete piece of digital content persistently
  retained under this contract. This contract governs Stored Objects and their
  versions." C2 §1: "A stored object is a discrete piece of digital content
  retained by ADR, including original input materials, documents, images,
  generated files, execution results, and supporting evidence."
- C2 §3: Logical Stored Object (continuing identity) vs Stored Object Version
  (immutable instance); §3.3 reference semantics; §10 invariants.
- C3 uses it only in exclusions (§2.3 "own or alter Stored Object… state",
  §8, §11) — consistent with C2's definition by reference.
- REG: one row (the contract identifier).

**Flags:** `[DEF]` (C2-only), `[OK]` within the contract. **Open observation for
the glossary:** "stored object" is defined by a *Draft for Owner Review* contract
and appears in no Level 1–4 document; Level 3 §6.3 names the category
"persistence beyond the repository" without using the term. The term's normative
force depends on C2's approval status — the glossary should record that
dependency rather than freeze the definition prematurely.

### C3. Task (domain entity) / task (work item)

**Occurrences:** task: C1=100, C3=117, L3=33, L4=10, L1=10, L2=7, C2=18, REG=21.

**Senses found (two):**

1. *Domain entity* `adr::core::Task` — C1 throughout (the contract subject);
   C3 throughout (Task Management operations on Task entities); L3 §6.1 Domain
   "adr::core::Task domain model"; L3 §6.2.4 "controlled operations on Task
   entities"; L4 §3.8 "the corresponding Task".
2. *Work item in the engineering sense* — L1 §5.4 "Tasks and execution":
   "Creating task records within the approved plan is autonomous… Creating a task
   does not, by itself, grant authorization for its execution"; L2 §3.2 "Task and
   context understanding"; L2 §3.3 "**Executable task formation** — transforming
   conceptual plans into concrete, executable and allocatable tasks", "task
   dependencies, ordering, parallelism"; L3 §6.2.4 (Task Management as element);
   C2 §8 "Task lifecycle", "Completing, cancelling, or failing a Task".

**Flags:** `[MULTI]`. **Owner review 2026-12-12 (correction 3):** the
capitalisation difference is a real signal but **must not become the normative
rule** — casing can depend on context and editorial style, so it cannot carry a
normative distinction by itself.

**Recorded resolution path:** two explicit concepts are required, independent of
casing:

- **Task entity** — the domain entity (`adr::core::Task`, governed by
  ADR-CONTRACT-001/003).
- **Engineering work item** — the unit of engineering activity described in
  Levels 1–2 (L1 §5.4 task records; L2 §3.3 "executable tasks").

**The relation between the two concepts remains open.** Nowhere is it stated that
Level 2's "executable tasks" are the same objects as `adr::core::Task` — L3
§6.2.4 makes Task Management responsible for "Task entities" while L2 §3.3
describes task formation as an Intellectual Work / Execution Management
responsibility. The convergence is plausible (Task Management exists precisely to
control such records) but is an inference, not a recorded decision. The glossary
carries the two concepts as distinct entries (Class 2 distinction) and records
the relation as open (Class 3), with the deciding document named.

### C4. Domain

**Occurrences:** C3=41, C1=17, L3=7, L1=2, STD=1.

- L3 §6.1: "**Domain** (`adr_core`) — `adr::core::Task` domain model, status,
  transitions. No I/O, no external dependencies." Established element.
- C3 §2.2: "the **Domain** (adr::core) owns the Task model, its valid states, and
  the transition rules"; §1.2 "Admissibility… a yes/no fact about the Domain
  rules".
- C1: "domain-invariant violations", "No knowledge of or control over the domain
  lifecycle".

**Flags:** `[OK]` — one sense: the architectural element owning the Task model
(= `adr_core`). Note the element name "Domain" vs the component name "adr_core"
vs the namespace "adr::core" — three names for one element; the glossary should
record the mapping (L3 §6.1 already does: "**Domain** (`adr_core`)").

### C5. repository

**Occurrences:** C1=44, C3=41, L3=14, REG=6, L1=3, C2=2, L4=1, STD=1.

**Senses found:**

1. *The Repository architectural element / TaskRepository contract* — L3 §6.1
   "**Repository** (`adr_repo_api` + `adr_repo` + `adr_sqlite_repo`)"; C1 (the
   contract); C3 §2.2 "the **Repository** (ADR-CONTRACT-001) owns persistence and
   retrieval".
2. *"Persistence beyond the repository"* — L3 §6.3, §9.4: the deferred category
   of retention/cleanup/deletion/archival/history-audit "independent of working
   records"; C2 §1 "independently of Task Repository, Task lifecycle management".
   Here "the repository" means the current working-records store (Task
   persistence), contrasted with Stored Object storage.
3. *Git repository* — REG ("Repository text", "Git history"), bookmarks/audit
   prose. Contextual, low risk.

**Flags:** `[MULTI]` minor — senses 1 and 2 are related but distinct (element vs
category contrast). The glossary should fix sense 1 as the term of art and treat
"persistence beyond the repository" as a quoted category name, not a component
name. Note C2 §13's careful phrasing: the category "is deliberately not modeled
as a single architectural element".

### C6. interaction thread

**Occurrences:** C2=6 only. **Defined nowhere.**

C2 §1 "individual interaction threads"; §2 "own interaction threads or work
histories"; §3.3 "Neither reference identifies a Task, interaction thread,
execution activity, or actor"; §8 "interaction-thread lifecycle", "An
interaction thread does not own the lifetime of stored objects it references";
§11 "interaction-thread history and ownership" (out of scope).

**Flags:** `[UNDEF]` — a term with contract-level weight (lifetime independence
rules) but no definition in any source. L1 §3.1 / L2 §3.1 "Owner Interaction" is
a functional area, not a thread; nothing connects them. The glossary must either
define it or record that C2 uses it as an open term whose definition belongs to
a later design (and say which).

### C7. execution activity / actor (object-side)

**Occurrences:** "execution activity": L4=1, C2=1. **Defined nowhere.**

L4 §3.8: "Completion of an execution activity does not, by itself, imply
completion of the corresponding Task. An executor reports the outcome of its
work…"; C2 §3.3, §8: references do not identify "execution activities";
"Relationships between stored objects, Tasks, threads, and execution activities
are managed outside this contract."

**Flags:** `[UNDEF]` — same class of problem as C6: load-bearing term, no
definition. Related undefined neighbours: "work histories" (C2 §2), "shared
context" (L3 §9.4 — used, lifecycle deferred), "persisted results" (L3 §9.4).

### C8. knowledge / skills / experience

**Occurrences:** knowledge: L1=6, L2=5, L3=1, L4=1, C1=1; skill: L1=9, L2=2,
L3=1, L4=1, REG=1; experience: L1=5, L2=7, L3=1, L4=1.

- L1 §3.5 (normative for this triad): "The distinction between Knowledge,
  Skills, and Experience remains useful: **Knowledge:** what the system knows.
  **Skills:** how the system can perform a kind of work. **Experience:** what
  happened in previous work, what was learned, and under what conditions." Plus:
  "Skills belong within this broad area for now… Skills are not a separate Level
  1 subsystem merely because they may later need their own data structures";
  L1 §4.5 "Skills belong to memory and learning".
- L2 §3.5: responsibilities (information preservation, knowledge organization,
  context retrieval, skills lifecycle management, experience accumulation and
  analysis, method improvement); "Initial approval principle: Potentially useful
  experience… submitted to the Owner for confirmation before being promoted to
  accepted experience."
- L4 §3.4: the Memory-and-Learning lifecycle "may use storage and persistence
  mechanisms, but it is not reducible to repository data lifecycle, persistence
  or retention design".

**Flags:** `[DEF]` (L1 §3.5), `[OK]`. Note for the glossary: "skill" also
appears as a stub name (`skill-provider.md`, empty) and in REG-adjacent prose;
"accepted experience" (L2 §3.5) is an approval-status concept adjacent to
Approved Artifact (C1 above).

---

## Part D — architecture and standard terms

### D1. interface / public interface / supported interface / Tier 1–2–3

**Occurrences:** interface: STD=47, C1=40, C3=14, L3=10, C2=6, L4=4, L1=1, REG=8.

**Normative definitions — STD §2 (quoted):** "A public interface is an
externally exposed interface classified as Tier 3 under §9. It is intentionally
exposed beyond its owning component for use by authorized external components or
integrations." And: "An interface classified under §9 as a Tier 2 internal
component interface or a Tier 3 externally exposed interface, and having a
documented contract under §3, is a supported interface."

STD §9 tiers: 1 internal implementation detail (no independent contract
required); 2 internal component interface (contract proportionate to complexity
and risk); 3 externally exposed (full specification, review, approval,
verification).

C1 §0 and C3 §0 both apply the tiers to themselves (both Tier 2, with rationale
sections). C3 §0 notes reclassification to Tier 3 is possible "if it is exposed
beyond the ADR process… fixed at Level 4".

**Flags:** `[DEF]`, `[OK]` — the most strongly defined term family in the corpus.
One caution: "interface" also carries the C++ sense (abstract base class, e.g.
C1's `adr::repo::TaskRepository` header). The glossary should state that the
STD sense governs and the C++ sense is an implementation realization.

### D2. contract

**Occurrences:** STD=54, C1=57, C3=52, L3=44, REG=27, L4=17, C2=17.

- STD §10 (core principle, quoted): "**The contract is the authoritative
  agreement between components. Implementation code is required to conform to
  it, not to redefine it.**" STD §1: "The contract must define observable
  behavior and remove ambiguity about responsibilities, assumptions, and
  guarantees."
- STD §6 lifecycle: Draft → Review → Approved → Implemented → Verified →
  Deprecated/Retired.
- L3 §7.1: contracts record interfaces between architectural elements; the
  `docs/architecture/contracts/` directory "holds contract documents" (see Part
  E — the real contracts live elsewhere).

**Flags:** `[DEF]`, `[OK]`. Note the word family: "interface contract" (contract
documents), "contract test" (verification), "contract tests MUST derive their
expected behavior from the approved contract". No competing sense found.

### D3. boundary

**Occurrences:** C3=32, L3=23, C1=10, STD=6, L4=4, C2=5, L1=2, REG=2.

**Senses found (four, all in use):**

1. *Component boundary* — STD §2: "A declared component boundary defines which
   symbols, interfaces, and data formats other components are authorized to
   depend on." The sense used by component-boundaries.md and the TM work.
2. *Encapsulation boundary* — C1 §2: "The encapsulation boundary is this
   interface header, **not** the `adr::repo` namespace — a namespace is not an
   encapsulation boundary."
3. *Responsibility / functional boundary* — L2 §7 "Level 2 establishes
   responsibility boundaries"; L3 §6.2.x per-element "Boundary." paragraphs;
   C3 §2.2 "A functional or responsibility boundary does not, by itself, prove
   or require a separate software component".
4. *Authorization boundary* — L4 §4.7 "applicable authorization boundaries and
   routing"; L1 §5 authority model.

**Flags:** `[MULTI]` — one word, four established senses, and the SOS work just
demonstrated the confusion risk (CONTRACT-002 §13 "boundary… developed at Level
4" = sense 1/3 mixture; the TM corrective passes were partly about separating
sense 1 from sense 3). The glossary must enumerate the senses and state which
document uses which. This is arguably the highest-value entry for preventing
architectural confusion.

### D4. component inventory / register

**Occurrences:** inventory: STD=1, C2=1, C3=2, L1=2; REG is titled "Identifier
Register".

- STD §2: boundaries "MUST be documented in the component inventory or equivalent
  architectural records". The component inventory in practice is
  `docs/architecture/component-boundaries.md` (its own header: "This document is
  the component inventory for ADR").
- L1 §9: "without prematurely turning them into a fixed component inventory" —
  speculative-usage sense.
- REG: a different record type — "It is **not** a navigation index.
  `docs/bookmarks.md` serves that role"; REG records identifier allocations only.

**Flags:** `[OK]` with a note: two record families must not be conflated —
**component inventory** (boundaries, STD §2) vs **identifier register**
(identifiers, REG) vs **bookmarks** (navigation). L1's speculative "component
inventory" usage should be quoted, not adopted.

### D5. cross-cutting

**Occurrences:** L1=5, L2=3, L3=7, L4=4.

**Senses found (three, deliberately distinguished in one place):**

1. *Cross-cutting enabling foundation* — L1 §4.1: execution infrastructure "is
   an **enabling foundation that supports the five functional areas**, not a
   sixth peer capability".
2. *Cross-cutting functional responsibilities* — L2 §4 (lines 230–236, quoted):
   "Certain responsibilities extend across functional areas and must not be
   artificially assigned to a single area. These are cross-cutting functional
   responsibilities. **They are distinct from the cross-cutting execution-infrastructure
   foundation identified in Level 1 §4.1**, which concerns the physical and
   technical means supporting execution." (Risk discovery, authorization routing,
   significant-new-information handling, reconciliation.)
3. *Cross-cutting architectural concerns / requirements* — L3 §9: "These concerns
   constrain every element" (authority, sufficiency-vs-authority, independent
   verification, state management, observability); L3 §6.3: "They are distinct
   from the cross-cutting concerns described in §9, which are governing
   constraints on every element rather than the enabling means by which
   capabilities are provided"; L4 §4.3 "established cross-cutting requirements and
   constraints".

**Flags:** `[MULTI]` — but note L2 §4 and L3 §6.3 **already distinguish senses 1
and 3 explicitly**. Sense 2 (L2) vs sense 3 (L3) is the subtle pair: both are
"constraints/responsibilities that extend across areas", one is a responsibility
catalogue (L2 §4.1–4.4), the other a governing-constraint catalogue (L3 §9.1–9.5).
The glossary must keep all three with the existing distinction quotes as anchors.

### D6. execution infrastructure / means

**Occurrences:** "execution infrastructure": L1=5, L3=1, C2=1; means: L1=5,
L2=2, L3=3, L4=1, C3=2, STD=1.

- L1 §4.1 (normative): "Execution infrastructure is an **enabling foundation
  that supports the five functional areas**, not a sixth peer capability… The
  conceptual classification… is established by this document. Its concrete
  architectural representation, including whether it warrants a distinct
  implementation layer, is left to Level 2. No detailed infrastructure
  decomposition is approved by this document."
- "Means" as the category word for its items — L1 §4.1: "These means are not
  themselves a catalogue of agent roles or business functions"; L2 §4: "the
  physical and technical means supporting execution"; L3 §6.3: "these means
  support the functional areas from outside and are realized dynamically by
  whatever resources are available"; L4 §4.4: "execution-infrastructure means
  (replaceable model providers, executors, tools and other resources, Level 3
  §6.3)".
- C2 §13 classifies Stored Object Storage as "execution infrastructure (Level 1
  §4.1)".
- Competing sense of "means": method/way — C3 ("expressed *through* the returned
  result… by these means"), STD §3.5 context. Minor.

**Flags:** `[DEF]` for execution infrastructure (L1 §4.1), `[OK]` for "means" as
the infrastructure-items word, with the minor method/way collision noted. **The
deferral chain matters for the glossary:** L1 §4.1 leaves concrete representation
to Level 2; the Level 2 manifest never picks it up (no occurrence of "execution
infrastructure" or "persistence" in L2 except the §4 distinction quote); L3 §6.3
defers decomposition again; C2 §13 places one specific capability (SOS) at Level
4. The glossary should record this chain so a future reader does not assume a
Level 2 decision exists.

### D7. consumer / producer

**Occurrences:** consumer: C3=27, C1=14, STD=1, L3=2; producer: C1=4, C3=1,
STD=1.

- C3 §1.2 (normative): "**Consumer.** Any authorized actor (the Orchestrator, or
  another authorized component) that invokes Task Management through its declared
  boundary. A consumer is *not* authorized to bypass this boundary and drive the
  Repository directly."
- C1 §2: Producer = "code that constructs `adr::core::Task` objects and the
  repository instances"; Consumers = the contract test harness today, application
  code intended/future.
- STD §5: "The same contract test suite SHOULD be executable against all
  interchangeable implementations of an interface."

**Flags:** `[DEF]` (C3 §1.2 for consumer), `[OK]`. Note the actor overlap (B2):
a consumer can be a component, not only an intellectual participant.

### D8. ADR (the name)

**Occurrences:** pervasive; the source itself flags it.

- L1 §4.7 (normative terminology note, quoted): "The name 'ADR' is used in two
  senses in this project: the name of the system being built, and the document
  type Architecture Decision Record. This overlap is a small terminology trap,
  not an architectural issue, but **the project glossary should account for it**
  to avoid confusion."
- Identifier families (REG): `ADR-NNN` decision records, `ADR-STD-NNN`
  standards, `ADR-CONTRACT-NNN` interface contracts — three document families
  sharing the prefix.

**Flags:** `[DEF]` (L1 §4.7), and it is the one place where a source document
**already mandates** a glossary. The glossary entry must cover: system name,
document-type name, and the three identifier families.

### D9. established / defined here / deferred (maturity markers)

**Occurrences:** L3 §6 maturity scheme; "established" defined at L3 §3.3.

- L3 §6: "**Established** — exists in the current implementation. **Defined
  here** — defined in this draft at a depth sufficient to begin implementing the
  associated capability. **Deferred** — the responsibility is known from Levels 1
  and 2; its architectural design belongs to subsequent Level 3 work."
- L3 §3.3: "'established' mechanisms and decisions mean those defined by Levels 1
  and 2 or by previously adopted Level 3 decisions. It does **not** mean that the
  corresponding mechanisms must already have been implemented."

**Flags:** `[DEF]` — and, per **Owner review 2026-12-12 (correction 5)**, this is
a **genuine collision, not a contextual variation**: one word denotes two
different maturity states. It must **not** be resolved by a single glossary
paragraph.

**Recorded position:** consider renaming one of the two statuses — candidate:
**Implemented** for "exists in the current implementation" (L3 §6 marker) and
**Established** for "defined by adopted decisions, not necessarily implemented"
(L3 §3.3 sense). This is a **candidate fix to the original Level 3** — a
protected document; any change requires Owner authorisation and is tracked
separately from the glossary.

**Evidence from the second pass (Part G, G5):** the committed Task Management
records already use the second sense — the task document's status is "Established
and recorded… The boundary is decided and recorded; **not implemented**";
`component-boundaries.md` uses "established fact, provisional mechanism" and
"not yet established" (graph consistency); ARCH-PROPOSAL-007 §7: "nothing is
established and nothing is recorded" / "the boundary must be both established and
recorded". The rename candidate therefore matches how the records already use the
word.

This matters directly for SOS: CONTRACT-002 §13 and the inventory must not call
SOS "established" in either sense until the collision is resolved.

---

## Part E — structural findings adjacent to terminology

These are not terms themselves, but the inventory would be incomplete without
them; each affects how terminology can be fixed.

### E1. Empty contract stubs use unestablished terms

`docs/architecture/contracts/` contains nine **0-byte** files: `README.md`,
`application-service.md`, `evaluator.md`, `executor.md`, `llm-provider.md`,
`memory-provider.md`, `planner.md`, `skill-provider.md`, `task-repository.md`.

Grep across L1–L4, STD, C1–C3: **none of the terms "evaluator", "planner",
"application-service", "llm-provider", "memory-provider", "skill-provider"
appears in any source document.** The stub names therefore introduce candidate
terms that no governing document establishes:

| Stub name | Closest established term | Tension |
|---|---|---|
| `evaluator.md` | Auditor (L1 §6, L2 §3.4) | different name for the apparent concept; "evaluation" also means self-evaluation in Intellectual Work (L2 §3.2) |
| `executor.md` | executor (L2 §3.3, L3 §6.3) | term exists; stub is empty though L3 §6.3 says "A contract stub exists" |
| `llm-provider.md` | model provider (L2 §2, L3 §10) | "LLM" narrows "model"; no document uses "LLM provider" |
| `memory-provider.md` | Memory and Learning (L1 §3.5) | "provider" here would be a third provider sense (see E2) |
| `skill-provider.md` | Skills (L1 §4.5) | same pattern |
| `planner.md` | conceptual decomposition and planning (L2 §3.2) | no document uses "planner" as a term |
| `application-service.md` | — | "service" undefined (B4) |
| `task-repository.md` | TaskRepository / ADR-CONTRACT-001 | the real contract lives in `docs/contracts/task-repository-contract.md` |

### E2. "provider" — three referents

1. *Model provider* — replaceable source of intellectual capabilities (L2 §2,
   L3 §6.3/§10).
2. *The provider* in C2 — "The provider is responsible for: accepting and
   persistently storing stored object content…" (C2 §2, ten occurrences).
   **Owner review 2026-12-12 (correction 2): the earlier reading — that
   "provider" in C2 names the Stored Object Storage software component itself —
   was a premature conclusion.** The contract describes the provider's
   responsibility; it does not follow that the provider is necessarily a
   standalone software component, especially while SOS's architectural placement
   is itself an open question (S1).
3. *Stub-name providers* — memory-provider, skill-provider, llm-provider (E1).

**Proposed formulation (Owner review 2026-12-12; a proposal, not an approved
definition):** *Provider — the party that implements the provision of the
capability described by the contract. Its concrete architectural and software
form is determined separately.*

`[MULTI]`: the same word denotes a capability source (L2/L3), the contract-side
party in C2 (form undetermined), and prospective contract subjects (stubs).
Second-pass evidence (G7): "provider" has **zero occurrences** in
`component-boundaries.md`, ARCH-PROPOSAL-007, and the boundary-establishment task
record — the term lives only inside C2 and the stub names, so the tension is
contract-internal, which supports the weakened formulation. The glossary must
separate these referents or record C2's usage as contract-internal shorthand —
which nothing currently states.

### E3. Contract location split

L3 §7.1: "The `docs/architecture/contracts/` directory holds contract documents
that record the interfaces between architectural elements. At the time of this
draft these are placeholders; the TaskRepository contract (ADR-CONTRACT-001) is
the established example…" — but ADR-CONTRACT-001 actually lives in
`docs/contracts/task-repository-contract.md`, and CONTRACT-002/003 live in
`docs/contracts/`. The stub directory and the real-contracts directory are
different places, and L3 §7.1 does not mention `docs/contracts/`. REG already
records the filename inconsistency ("Contract filenames are inconsistent") but
not the directory split. Terminology-adjacent; the glossary or a later cleanup
must reconcile which directory is canonical.

### E4. Terms used with contract-level weight but defined nowhere

Collected from C2/C3/L4: **interaction thread** (C6), **execution activity**
(C7), **work histories** (C2 §2), **shared context** (L3 §9.4, lifecycle
deferred), **persisted results** (L3 §9.4), **actor** outside contracts (B2),
**resource** (L2 §3.3 "models, agents, tools and other resources"; L3 §6.3
"resources to which execution work is allocated") — "resource" is used as an
umbrella word over model/agent/tool/executor without definition. Each needs a
glossary decision: define, or record as an open term with the owning design
named.

### E5. Existing cross-category rules already in the sources (anchors for the glossary)

The corpus already contains several explicit anti-conflation rules. The glossary
should collect them rather than invent new ones:

- L3 §2 / §4: area ≠ responsibility ≠ element ≠ component, with the
  realization relations (element realized by components; area realized by
  elements).
- L1 §4.6: areas do not map one-to-one to implementation forms.
- L2 §2: functional responsibilities ≠ software components/agents/organizational
  roles; Orchestrator/Auditor/executor denote functional roles, not agents or
  model identities; assignment dynamic.
- C3 §2.2: responsibility separation ≠ software component separation; the
  component realization is a Level 4 decision.
- L2 §4 / L3 §6.3: cross-cutting functional responsibilities ≠ execution
  infrastructure ≠ cross-cutting architectural concerns (D5).
- C2 §1.1: Approved Artifact is a status, not a storage concept; Stored Object
  and Approved Artifact are distinct.
- L1 §4.7: "ADR" system name vs document type — glossary mandated.
- L3 §3.3 / §6: "established" has two defined senses (D9).

---

## Part F — summary table (for the Owner's independent review)

| # | Term | Category (Owner taxonomy) | Defined? | Senses | Flags | Priority for glossary |
|---|---|---|---|---|---|---|
| A1 | functional area | functional area | implied (L1 §3, L3 §4) | 1 | OK | anchor |
| A2 | capability | functional capability | **no single anchor** | 5+ | MULTI, XCAT | **high** — Owner's category lacks a documentary definition |
| A3 | architectural element | architectural element | **yes (L3 §4)** | 1 | DEF, OK | anchor |
| A4 | software component | software component | **yes (STD §2)** | 1 | DEF, OK | anchor |
| B1 | role | role | partial (L2 §2 rule) | 3 | MULTI | high |
| B2 | agent / participant / actor | agent | partial (STD §8/§10.1) | 3 words, overlapping | SYN, XCAT | high |
| B3 | model | model | partial (L2 §2) | 2 unrelated | MULTI | **high** — most overloaded word |
| B4 | service | service | **no** | enumeration-only | UNDEF | decision recorded 2026-12-12: ordinary word; no normative entry unless need arises |
| B5 | tool | tool | partial (L1 §4.1, L3 §6.3) | 2 (minor) | MULTI | medium |
| B6 | harness | — | **no** | 2 unrelated | MULTI, UNDEF | medium |
| B7 | Orchestrator | 3 architectural contexts + contract-side relation | per-level | 3 contexts + relation | XCAT | **high** — transition rules between senses must be explicit |
| B8 | executor | role + resource class | partial (L2 §2 rule) | 3 placements | XCAT | high |
| B9 | auditor | role | partial | 1 + stub-name conflict | SYN (evaluator) | high |
| B10 | Owner / owner | participant vs ownership | yes for Project Owner (STD §10.1) | 2 | MULTI | medium |
| C1 | artifact / Approved Artifact | artifact | **yes (C2 §1.1, L1 §5.5)** | status vs content | DEF, OK | anchor |
| C2 | stored object | stored object | **yes (C2 §1.1)** | 1 | DEF, OK (C2-dependent) | anchor |
| C3 | Task entity / engineering work item | — | two concepts required | 2 | MULTI | **high** — casing is not the rule; relation open |
| C4 | Domain | architectural element | yes (L3 §6.1) | 1 | OK | note name mapping |
| C5 | repository | element + category contrast | yes (L3 §6.1) | 3 | MULTI minor | medium |
| C6 | interaction thread | — | **no** | 1 (undefined) | UNDEF | high — load-bearing in C2 |
| C7 | execution activity | — | **no** | 1 (undefined) | UNDEF | high |
| C8 | knowledge / skills / experience | — | **yes (L1 §3.5)** | 1 triad | DEF, OK | anchor |
| D1 | interface family | — | **yes (STD §2, §9)** | 1 + C++ sense | DEF, OK | anchor |
| D2 | contract | — | **yes (STD §10)** | 1 | DEF, OK | anchor |
| D3 | boundary | — | per-sense | **4** | MULTI | **highest** — four established senses |
| D4 | component inventory / register | — | yes (STD §2) | 2 record families | OK + note | medium |
| D5 | cross-cutting | — | distinguished in L2 §4 / L3 §6.3 | 3 | MULTI (pre-distinguished) | high |
| D6 | execution infrastructure / means | — | **yes (L1 §4.1)** | 1 + minor means collision | DEF, OK | anchor; record deferral chain |
| D7 | consumer / producer | — | yes (C3 §1.2) | 1 | DEF, OK | anchor |
| D8 | ADR (name) | — | **yes (L1 §4.7)** | 2 + 3 families | DEF, OK | mandated by L1 §4.7 |
| D9 | established / defined here / deferred | — | yes (L3 §3.3, §6) | 2 near-senses | DEF + note | medium — matters for SOS |
| D9 | established / defined here / deferred | — | yes (L3 §3.3, §6) | **2 maturity states — collision** | DEF, collision | **high** — rename candidate (Implemented / Established); Level 3 fix candidate |
| E1–E4 | stub names, provider senses, directory split, undefined load-bearing terms | — | — | — | see Part E | high |
| G1–G8 | second-pass findings (CB, principles, AP7 + task record) | — | — | — | see Part G | high |

---

## Part G — second pass (Owner instruction, 2026-12-12)

The first pass did not cover three document groups the Owner identified as
material for the terms boundary, component, ownership, and provider. This part
records that pass. Sources read in full:

| Short | File | Lines |
|---|---|---|
| CB | `docs/architecture/component-boundaries.md` | 194 |
| — | `docs/architecture/principles.md` | **0 (empty)** |
| AP7 | `docs/architecture/task-management-component-boundary.md` (ARCH-PROPOSAL-007) | 370 |
| TASK | `docs/architecture/task-management-boundary-establishment-task.md` | 232 |

TASK is included as the sibling record of ARCH-PROPOSAL-007 (the proposal-plus-task
pair is one record; AP7 §9 cites it as the precedent form). Flagged here so the
Owner can strike it from scope if a different inclusion was intended.

### G1. principles.md is empty — same class as the stubs

`docs/architecture/principles.md` is a 0-byte file. `docs/bookmarks.md` already
flags it: "Design principles: `docs/architecture/principles.md` (⚠ currently
empty — not a source of truth yet)". It is not a terminology source. Like the
contract stubs (E1), it is a file suggesting a concept that no document
establishes; the Owner's stub ruling (separate cleanup after terminology
agreement) applies to it as well.

### G2. A sixth capability usage — the scope guardrail (feeds A2)

AP7 §3 quotes the project scope guardrail: "Do not turn functional capabilities
into assumed software components" (`.agents/skills/adr-scope-discipline/SKILL.md`,
rule 3 — outside `docs/`). This is a prohibitive use of "functional
capabilities": capability is precisely what must not be automatically converted
into a component. It reinforces A2 — the resolution of "functional capability"
feeds boundary reasoning directly (SOS S1: C2 §13 calls SOS "a bounded
capability" while also "a standalone software component").

### G3. "layer" joins the undefined-term family (feeds E4)

AP7 §2.4: "Composition Root is not an established element… It is therefore a
**layer name**, not a unit that currently exists in the architecture" (AQ-001
names five technical layers and states that "not every Level 3 architectural
element maps to one layer"). Related uses: STD §3.1 requires "Architectural
layer and component ownership" in contract identity; AP7 Group 1 ties namespace
`adr::app` to "Application layer per AQ-001". So "layer" is used in STD, AQ-001,
and AP7 but defined nowhere. Layer vs element vs component needs a glossary
decision or an open-term record (Class 3).

### G4. Contract ≠ component and responsibility ≠ component rules (reinforce A4, D2, D3)

- AP7 §4 B Ground 1: "a distinct **contract** is not a distinct **component**,
  and the two are not the same claim."
- AP7 §3 Problem 2: "The argument 'Task Management is an independent
  architectural responsibility, therefore it needs its own component' does not
  hold" — quoting C3 §2.2. A boundary justified on responsibility separation
  alone "would therefore be reasoning in a circle"; the boundary must be
  justified by recorded invariants.

These are existing anchors for the glossary's Class 2 distinctions
(responsibility / element / component; contract / component).

### G5. "established" in committed records already uses sense 2 (evidence for correction 5)

- TASK status: "**Established and recorded — 2026-12-10**… The boundary is
  decided and recorded; **not implemented** — no CMake target, header, source,
  or test was created."
- CB: "established fact, provisional mechanism"; consistency with the **actual**
  build dependency graph "is **not yet established**".
- AP7 §7: "Until this happens, nothing is established and nothing is recorded";
  "the boundary must be both established and recorded".

The collision recorded at D9 is therefore already live in committed records, and
the rename candidate (Implemented = exists in code; Established = decided and
recorded) matches actual usage. The Level 3 fix remains a candidate requiring
Owner authorisation (protected document).

### G6. CB/AP7 terminology for boundary, ownership, namespace, role

- **component inventory**: CB header — "This document is the component
  inventory for ADR" (the D4 anchor in practice); AP7 and TASK each use "component
  inventory" 17 times as the recording destination required by STD §2.
- **ownership**: CB intro — "the ownership and dependency relationships between
  the CMake targets"; the "Owns" column; object-ownership usage ("does not
  acquire ownership, extend its lifetime, destroy it, or transfer it" — the A1
  injection contract). B10 sense 2 confirmed; no new sense found.
- **namespace**: CB — "identity — namespace `adr::app`, primary type
  `adr::app::TaskManagement`"; AP7 Group 1 — "Namespace | `adr::app` …
  **Derived, not assumed**". Namespace carries component identity and layer
  affiliation, never privacy: C1 §2 "a namespace is not an encapsulation
  boundary"; STD §2 "not merely by file names, directory structure, C++ access
  specifiers, or namespace names". AP7 §8.2 makes the same point for `adr::app`
  and `src/app/`.
- **role**: CB — "this is the composition/wiring role, whose assembly…" — a
  fourth context for B1 (wiring role), alongside functional role (L2 §2),
  emergent specialized role (L1 §4.3), and governance role (STD §10.1).
- **boundary**: CB/AP7/TASK use boundary 16/36/31 times — the documents where
  D3's senses were exercised hardest (component boundary, declared graph edge,
  invariant, include root). The corrective-pass history is itself evidence that
  sense 1 (component boundary) and sense 3 (responsibility boundary) must be
  kept apart.

### G7. "provider" absent from the second-pass group

Zero occurrences in CB, AP7, TASK. The term lives only inside C2 and the stub
names — cited in E2 (correction 2) as support for the weakened formulation.

### G8. Record-level status vocabulary (note, not a glossary target)

TASK/CB/AP7 use a status vocabulary — "Established and recorded", "met"/"unmet"
(preconditions), "provisional CMake expression", "open (OQ-12)", "decided, not
implemented". This vocabulary interacts with the D9 collision and should be
checked against whatever rename is decided. Under the Owner's strict-terminology
principle these are record-keeping words, not architectural terms; they are
listed so the rename decision can see them, not proposed for the glossary.

---

## Glossary organization (Owner instruction, 2026-12-12)

Recorded here so the glossary draft follows the agreed shape. The glossary is
**not** an encyclopedia of every ADR noun.

**Three classes of entries:**

1. **Class 1 — normative terms.** Clear definition, category, relations to other
   concepts, source of authority.
2. **Class 2 — distinctions.** Pairs and groups of terms that must not be mixed:
   area / responsibility / element / component; model / domain model; Task
   entity / engineering work item.
3. **Class 3 — open terms.** Used in documents but without an approved
   definition yet. The entry states the context and names the document where the
   decision must appear.

**Two governing rules:**

- The glossary must not become a way of accepting architectural decisions
  retroactively. If a term requires an architectural decision, it stays open
  (Class 3).
- Strict terminology only where architectural boundaries, responsibility,
  authority, and contracts depend on it. Everything else stays ordinary language.
  A dictionary that must be maintained separately from the system is the coral
  reef this project is trying to avoid.

**Owner rulings on structural findings (tracked separately, not automatically
glossary entries):**

| Finding | Ruling |
|---|---|
| Empty contract stubs (E1) | Separate cleanup after terminology agreement |
| Contract directory split (E3) | Documentation problem |
| interaction thread (C6) | Record as open term; do not invent a definition |
| execution activity (C7) | Same |
| resource (E4) | Define only if a real need appears |
| harness (B6) | Separate LLM harness from test harness |
| principles.md empty (G1) | Same class as the stubs; separate cleanup |

---

## What this inventory deliberately does not do

- It proposes no definitions. Every "definition" above is a quote from a source.
  Where the Owner's review proposed a formulation (E2 provider), it is marked as
  a proposal, not an approved definition.
- It resolves no open question. The flags mark questions; the Owner's review
  decides them. Where the Owner has ruled (corrections 1–5 and the Part F
  rulings), the ruling is recorded as a position with its evidence.
- It does not touch any source document. No file outside this working directory
  was modified.
- It does not adopt the Owner's category table as normative; the table is the
  review lens, and where a source disagrees (e.g. A2, B7), the disagreement is
  recorded, not smoothed over.

**Next step per Owner direction (revised 2026-12-12):** Owner review of this
revision; then the glossary draft in the three recorded classes; only after
Owner approval of the glossary — corrections to source documents (including the
D9 rename candidate, if adopted), the separate stub cleanup, and then the
resumed Stored Object Storage boundary work.
