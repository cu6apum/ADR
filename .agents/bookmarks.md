---
name: adr-bookmarks
display-name: ADR Shared Bookmarks
description: Shared reference map of the ADR source-of-truth documents for all agents in this repo (implementation, independent architecture review, and any other agent).
---

# ADR — Shared Agent Bookmarks

Single map of the source-of-truth documents. Pull `review` before starting; this is the agreed baseline. Live status of any document is in its own header — if a status here conflicts with the document, trust the document.

Scope guardrail (always): `.agents/skills/adr-scope-discipline/SKILL.md` — stay within the agreed level; "build the ring, not a coral reef." Do not pre-design later stages, add subsystems, or expand scope unsolicited.

## Architecture levels (five-level model)
- Level 1 — Functional Architecture: `docs/architecture/ADR-functional-decomposition-level-1-2026-12-05.md`
- Level 2 — Functional Decomposition: `docs/architecture/adr-level-2-functional-decomposition-manifest.md`
- Level 3 — Implementation Architecture: `docs/architecture/adr-level-3-implementation-architecture.md`
- Level 4 — Detailed Design: `docs/architecture/adr-level-4-detailed-design.md`
- Level 5 — Implementation: `src/`, `tests/`, `CMakeLists.txt` (no separate Level 5 document exists)
- Design principles: `docs/architecture/principles.md`  (⚠ currently empty — not a source of truth yet)

## Standards
- Interface Contract Standard (ADR-STD-001): `docs/standards/interface-contract-standard.md`

## Contracts (interface agreements)
- ADR-CONTRACT-001 — TaskRepository: `docs/contracts/task-repository-contract.md` _(Approved)_
- ADR-CONTRACT-002 — Stored Object: `docs/contracts/ADR-contract-002.md` _(Finalized)_
- ADR-CONTRACT-003 — Task Management: `docs/contracts/ADR-contract-003.md` _(Draft for Owner Review)_
- Provider / component contracts (in review, not yet standardized): `docs/architecture/contracts/` — README plus application-service, evaluator, executor, llm-provider, memory-provider, planner, skill-provider, task-repository.

## Open architecture questions
- Register: `docs/open-arch-questions/ADR-open-questions.txt`
- Provenance: `docs/open-arch-questions/ADR-provenance.md`

## Implementation map
- Inventory (what actually exists, tested, documented): `docs/implementation/implementation-inventory.md`
- Component boundaries: `docs/architecture/component-boundaries.md`
- Repository abstraction ownership + implementation record: `docs/architecture/repository-abstraction-ownership.md`, `docs/architecture/repository-abstraction-implementation-task.md`

## Roadmap and decisions
- Roadmap: `docs/roadmap.txt`
- Core technology decision: `docs/adr/ADR-001-core-technology.md`

## Conventions
- Contracts are numbered ADR-CONTRACT-00N; new ones continue the sequence.
- A contract must not advance to Review/Approved and implementation must not begin against it until its component boundary is established at Level 4 and recorded in the inventory (ADR-STD-001 §2, §6).
- Every change to a supported interface needs documented rationale, impact analysis, updated spec and tests, and compatibility assessment (ADR-STD-001 §7).
