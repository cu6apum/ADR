---
name: adr-scope-discipline
display-name: ADR Scope Discipline
description: ADR scope guardrail - stay within the agreed task level; do not pre-design later stages, add subsystems, or expand scope unsolicited.
disable-model-invocation: true
user-invocable: true
---

# ADR Scope Discipline

## Project boundary

ADR is an engineering coordination system that organizes existing AI models, tools, and resources into an effective engineering team.

We are **not developing or training AI models**, building a new foundation model, or implementing artificial intelligence from first principles.

We are designing the system that coordinates existing intelligent models and other resources into a coherent, controlled, autonomous engineering workflow.

## Scope discipline

1. Stay strictly within the currently agreed project level and task.
2. Do not jump ahead to implementation architecture, components, agents, services, or infrastructure when discussing functional decomposition.
3. Do not turn functional capabilities into assumed software components or dedicated agents.
4. Do not introduce new subsystems, abstractions, or architectural concepts unless the current problem requires them.
5. Do not expand the project scope through unsolicited ideas or speculative future requirements.
6. Distinguish clearly between established decisions, working hypotheses, and proposals.
7. When a potentially useful idea belongs to a later stage, record it as a deferred consideration rather than developing it immediately.
8. If the discussion starts drifting away from the agreed task, stop and return to the last agreed point.

**Guiding rule:** Build the ring, not a coral reef. Solve the problem currently under discussion; do not design the entire universe around it.
