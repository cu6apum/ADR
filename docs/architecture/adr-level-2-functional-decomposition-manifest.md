# ADR Level 2 --- Functional Decomposition Manifest

**Status:** Draft for Owner Review\
**Version:** 0.2\
**Date:** 6 December 2026

## 1. Purpose

This manifest defines the functional decomposition of ADR at Level 2.

Its purpose is to identify the principal areas of responsibility
required for ADR to operate as an autonomous, coordinated engineering
system built on existing AI models, tools and computational resources.

Level 2 defines **what ADR must be capable of doing and where
responsibilities lie**. It does not prescribe implementation, internal
algorithms, concrete agents, model assignments or infrastructure.

The five functional areas are interconnected responsibilities within one
system, not independent subsystems or sequential workflow stages.

## 2. Scope and architectural boundaries

ADR is an engineering coordination system that organizes existing
intellectual capabilities into a coherent, controlled and effective
engineering team.

ADR does not develop or train new AI models. Existing models are
replaceable providers of intellectual capabilities. ADR is responsible
for coordinating their work, managing shared context, organizing
execution, verifying results and maintaining controlled continuity of
knowledge and experience.

The following principles govern this decomposition:

-   Functional responsibilities must not be confused with software
    components, agents or organizational roles.
-   Responsibilities may be performed by different models or tools,
    individually or collaboratively.
-   Assignment of responsibilities is dynamic; no functional area is
    permanently tied to a particular model or agent.
-   One model may perform multiple responsibilities, and multiple models
    may contribute to one responsibility.
-   Architectural decomposition must remain limited to responsibilities
    with genuine independent significance.
-   Implementation details and future capabilities are outside the scope
    of this manifest.

References in this manifest to the Orchestrator, Auditor and executor
denote functional roles and responsibilities, not permanently assigned
agents or model identities. Their assignment is dynamic and must remain
consistent with the responsibility and competence required in each case.

## 3. Functional areas

### 3.1 Owner Interaction

**Purpose:** Maintain effective two-way interaction between ADR and the
Owner throughout the engineering process.

Responsibilities:

-   **Goal setting and clarification** --- receiving and clarifying
    objectives, requirements, constraints and acceptance criteria.
-   **Information acquisition** --- requesting information, context and
    decisions that ADR cannot obtain independently.
-   **Progress communication** --- informing the Owner about progress,
    significant findings, problems and relevant changes.
-   **Approval and permissions** --- requesting and obtaining Owner
    authorization where required.
-   **Intervention and direction** --- enabling the Owner to intervene,
    redirect work or resolve matters requiring human judgment.
-   **Goal, constraint and scope change handling** --- processing
    Owner-authorized changes during ongoing work and reconciling
    affected work accordingly.
-   **Result presentation and acceptance** --- presenting completed work
    for the Owner's consideration and recording acceptance, rejection or
    requested corrections.

Owner Interaction is not intended to require continuous Owner
participation. ADR should operate autonomously within its authorized
boundaries and involve the Owner when necessary.

### 3.2 Intellectual Work

**Purpose:** Provide the intellectual capabilities required to
understand engineering objectives, investigate problems and develop
coherent solutions.

Responsibilities:

-   **Task and context understanding** --- interpreting objectives,
    requirements, constraints and available information.
-   **Research and investigation** --- gathering and analyzing relevant
    information, examining existing systems and identifying unknowns.
-   **Solution development** --- generating, evaluating and refining
    possible approaches.
-   **Analytical evaluation** --- assessing assumptions, alternatives,
    trade-offs and potential consequences during ongoing work.
-   **Conceptual decomposition and planning** --- decomposing
    engineering objectives into meaningful conceptual parts and
    developing a coherent plan.
-   **Reconciliation of independent perspectives** --- comparing
    divergent decompositions, analyses or proposed solutions and
    resolving conflicts into a coherent result.
-   **Adaptation to new information** --- reassessing relevant
    assumptions, decisions and plans when significant new information or
    changed conditions arise.

Intellectual decomposition defines the conceptual structure and logic of
the work. It does not, by itself, define the executable tasks or
allocate resources.

Analytical evaluation performed during solution development is distinct
from independent verification of the resulting work, which belongs to
Quality Control.

### 3.3 Execution Management

**Purpose:** Organize, coordinate and control the execution of
engineering work.

Responsibilities:

-   **Executable task formation** --- transforming conceptual plans into
    concrete, executable and allocatable tasks.
-   **Resource and executor allocation** --- assigning work to available
    models, agents, tools and other resources.
-   **Dependency and execution management** --- managing task
    dependencies, ordering, parallelism and execution constraints.
-   **Progress coordination** --- tracking execution status and
    coordinating ongoing work.
-   **Execution coordination** --- managing collaboration and
    information exchange between executors.
-   **Results integration** --- integrating outputs produced by
    different executors into a consistent working result.
-   **Rework coordination** --- organizing corrections and additional
    work following discoveries, failures or quality assessments.

Execution Management owns the operational organization of work. It does
not replace the intellectual responsibility for developing or
reconciling engineering solutions.

### 3.4 Quality Control

**Purpose:** Independently assess the correctness, completeness and
readiness of engineering results.

Responsibilities:

-   **Requirements verification** --- checking results against
    established objectives, requirements and acceptance criteria.
-   **Correctness verification** --- assessing whether the result is
    technically and logically correct.
-   **Defect and inconsistency detection** --- identifying errors,
    omissions, contradictions and other deficiencies.
-   **Independent audit** --- conducting an independent assessment of
    the result, separated from the Orchestrator's prior conclusions and
    analysis.
-   **Readiness assessment** --- determining whether the result is
    sufficiently verified to be presented to the Owner.

The resource assigned to an assessment must have competence appropriate
to the matter being assessed and access to sufficient evidence.
Assigning that resource is part of Resource and executor allocation
 (§3.3), which must match the required competence to the subject and
scope of the verification. The Auditor remains responsible for ensuring
that an assessment is not presented as conclusive when these conditions
are not met.

An assessment may produce three outcomes:

1.  Positive conclusion --- the result satisfies the applicable
    verification criteria.
2.  Negative conclusion --- identified deficiencies prevent a positive
    conclusion.
3.  Inability to reach a justified conclusion --- available competence,
    evidence or information is insufficient.

Uncertainty must not be disguised as either a positive or a negative
conclusion.

When additional verification is possible, the Orchestrator organizes it.
When a matter requires Owner judgment, interpretation or acceptance of
risk, it is escalated through Owner Interaction.

**Independence principle:** Quality Control operates with context
separation. The Auditor must not receive the Orchestrator's conclusion
or preceding analysis before completing the independent assessment. This
does not require structural separation of Quality Control from the
Orchestrator.

Quality Control identifies and reports deficiencies. Their correction
and subsequent verification return to the general engineering work
cycle.

### 3.5 Memory and Learning

**Purpose:** Preserve, organize and improve the knowledge and experience
available to ADR over time.

Responsibilities:

-   **Information preservation** --- retaining relevant information,
    decisions, context and engineering results.
-   **Knowledge organization** --- structuring stored information for
    reliable retrieval and reuse.
-   **Context retrieval and provision** --- supplying relevant
    historical and contextual information to ongoing work.
-   **Skills lifecycle management** --- maintaining, evaluating and
    evolving reusable skills and working methods.
-   **Experience accumulation and analysis** --- identifying potentially
    useful experience and evaluating its applicability.
-   **Method improvement** --- developing proposals for improving ADR's
    methods, practices and effectiveness.

**Initial approval principle:** Potentially useful experience and
proposed changes to established knowledge or methods are submitted to
the Owner for confirmation before being promoted to accepted experience.

The Owner may explicitly change this approval policy in the future,
including by category.

Owner confirmation establishes acceptance within ADR's knowledge base;
it does not make an objectively false statement true. Provenance,
supporting evidence and conditions of applicability must be preserved.

## 4. Cross-cutting responsibilities and principles

Certain responsibilities extend across functional areas and must not be
artificially assigned to a single area.

These are cross-cutting functional responsibilities. They are distinct
from the cross-cutting execution-infrastructure foundation identified in
Level 1 §4.1, which concerns the physical and technical means supporting
execution.

### 4.1 Risk discovery and assessment

Every executor must identify and assess relevant risks within the scope
of its work.

This includes recognizing potential consequences, uncertainties,
dependencies and changes that may affect the safety, correctness or
acceptability of the work.

### 4.2 Authorization routing

The Orchestrator determines whether an identified risk or proposed
action requires additional authority and, where necessary, initiates the
corresponding approval process through Owner Interaction.

The required authorization level is determined by the irreversibility
of the action, the radius of its consequences, and the degree of
externality — whether the action involves external systems and resources
— in accordance with the Level 1 autonomy principle.

Risk assessment and authorization routing are distinct responsibilities:

-   Executors identify and assess risks.
-   The Orchestrator determines the required authorization level and
    routes approval requests.
-   The Owner provides decisions within the Owner's authority.

### 4.3 Handling significant new information

ADR must support an Owner-configurable reporting policy that determines
which categories of newly discovered information, changed assumptions or
conditions executors are required to report to the Orchestrator,
including cases the executor itself considers unlikely to be significant.

The initial policy must favor reporting uncertain cases over silently
withholding potentially relevant information.

An executor must report information whenever the active Owner-defined
policy requires it, regardless of the executor's own assessment of
significance. An executor must also escalate information it identifies
as materially affecting the work, regardless of whether the active
policy requires its reporting.

The Orchestrator evaluates reported information, determines its potential
consequences and decides whether existing risk assessments, decisions,
plans, task decomposition or required authority levels need revision.

The Owner must be able to understand and control the active reporting
policy. The detailed configuration mechanism is outside the scope of
Level 2.

### 4.4 Reconciliation of independent work

When multiple executors independently analyze or decompose the same
engineering objective, the Orchestrator must ensure that their relevant
perspectives are compared and that conflicts requiring resolution are
addressed.

The intellectual comparison and resolution of divergent analyses or
solutions belong to Intellectual Work (§3.2). The Orchestrator is
responsible for ensuring that this work is organized and brought to a
coherent outcome. Integration of execution outputs remains the
responsibility of Execution Management (§3.3).

Independent perspectives are a means of improving the quality of
decisions, not a mandatory procedure for every task.

## 5. Authority, verification and acceptance

The following principles govern the transition from engineering work to
Owner acceptance.

1.  The Orchestrator must conclude that the assigned objective has been
    achieved.
2.  The Auditor must independently provide a positive conclusion.
3.  Both positive conclusions are necessary conditions for presenting
    the result to the Owner as completed.
4.  A negative audit conclusion requires corrective work and subsequent
    verification.
5.  An inconclusive audit requires additional verification or escalation
    to the Owner, as appropriate.
6.  The Orchestrator's conclusion and the Auditor's conclusion do not
    constitute Owner acceptance.

**Final acceptance always remains the exclusive decision of the Owner.**

The Owner may accept, reject or return the presented result for further
work.

## 6. Interaction between functional areas

The five functional areas operate as a coordinated whole.

Their interaction is not limited to a single direction or sequence:

-   Owner Interaction provides direction, decisions and authorization
    throughout the work.
-   Intellectual Work develops and revises the engineering understanding
    and solution.
-   Execution Management organizes and coordinates the actual work.
-   Quality Control independently assesses results and provides
    feedback.
-   Memory and Learning supplies context and preserves approved
    experience.

Information, findings and decisions may flow between any relevant areas
as required.

In particular, quality findings may initiate further intellectual work
and execution; new discoveries may require reassessment; and Owner
decisions may change the direction or scope of ongoing work.

No functional area is intended to operate in isolation.

## 7. Non-prescriptive nature of the decomposition

The responsibilities listed under each functional area are not a
mandatory sequence of operations.

Their ordering does not establish a fixed workflow, execution pipeline
or required order of invocation.

The actual organization of work must remain adaptive to the nature,
complexity, uncertainty and constraints of each engineering objective.

Level 2 establishes responsibility boundaries and required capabilities
while preserving freedom in how those capabilities are organized and
implemented.

## 8. Architectural commitment

This manifest establishes the functional decomposition of ADR at Level
2.

Subsequent architectural work must remain consistent with its principles
and boundaries.

Any proposed extension, reinterpretation or redistribution of
responsibilities must be evaluated against the established purpose of
ADR and approved architectural decisions.

The manifest does not authorize implementation choices or introduce
additional functional areas.
