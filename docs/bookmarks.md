# ADR Project Bookmarks

A compact navigation and continuity index for the Project Owner and collaborators. This file records checkpoints; it does not replace architecture documents, contracts, or research reports.

## Source of truth

- Repository: `cu6apum/ADR`, working branch `review`.
- The status in each document's own header is authoritative; if it conflicts with this index, trust the document.
- Scope guardrail: `.agents/skills/adr-scope-discipline/SKILL.md` — stay within the agreed level; "build the ring, not a coral reef."

## Current working checkpoint — 2026-12-07

### 1. Task Management Foundation

**Repository:** `cu6apum/ADR`, branch `review`.

**Approved baseline**
- `docs/contracts/task-repository-contract.md` — ADR-CONTRACT-001, version 0.1, status **Approved**.
- Task domain and InMemory/SQLite repository foundation independently reviewed by Ornith.
- Independent test run reported:
  - `adr_tests`: 251/251
  - `adr_repo_tests`: 43/43
  - `adr_sqlite_repo_tests`: 0 failures
- No blocking technical defects identified.

**Next intended slice — not yet authorized for implementation**
- Design the application-level Task Management control boundary.
- Author its own contract, distinct from ADR-CONTRACT-001 (planned as ADR-CONTRACT-003, currently Draft for Owner Review).
- Enforce the controlled lifecycle path: retrieve Task copy → validate/apply Domain transition → persist the resulting Task.
- Prevent consumers from bypassing lifecycle control by directly persisting arbitrary reconstructed Task states.
- Keep Repository lifecycle-agnostic; keep `Task::reconstitute()` as a restoration mechanism.
- Task Management applies authorized operations and lifecycle rules; it does not make engineering decisions on behalf of the Orchestrator.
- Exclude resource allocation, dependencies, parallelism, executor coordination, and result integration from this initial slice.

**Before proceeding**
- Reconcile the stale sentence in ADR-CONTRACT-001 §10.1 claiming the overall contract remains Review. The header and final approval marker say Approved. No change has been made.

**Next hand-off:** Ornith prepares Level 4 design and a draft Task Management contract. No implementation until Owner review and authorization.

### 2. OpenCode research track

**Purpose:** Study OpenCode as a mature, independent engineering runtime and source of proven mechanisms. Do not assume it should be adopted wholesale, embedded, or reduced to a library.

**Pinned source revision:** `anomalyco/opencode` commit `736eee925684b26e042bfbd55df105dc49ea63d6`. Findings are specific to this revision unless re-verified.

**Completed research branches**
1. Intellectual Work: context assembly, model request/runner, agents and subagents, background results.
2. Tools, Integrations & Trust Boundaries: tool contracts, permissions, policy composition, MCP, plugin trust.
3. State, Persistence & Recovery: SQLite, event bus, projections, Inbox/Outbox, jobs, restart recovery, blobs.
4. System Architecture & Lifecycle: server composition root, HTTP/API, CLI/TUI, GUI/Desktop, SDK, embedded host.
5. Coupling analysis: Session, Job, Inbox, BlobStore, Bus, persistence and recovery are strongly interconnected; they are not clean standalone modules.

**Integration surfaces identified**
- Standalone HTTP server with typed API/client.
- Embedded host using the same service graph without its own listener; embedder owns access control and lifecycle.
- ACP adapter over stdio; a protocol adaptation, not necessarily the full native API.

**Important distinctions**
- OpenCode Session ≠ ADR Task.
- OpenCode parent agent ≠ ADR Orchestrator.
- OpenCode permission ≠ ADR authority.
- Parent-result integration ≠ independent Quality Control.
- OpenCode BlobStore ≠ ADR Artifact/Stored Object Storage.

**Owner's latest architectural direction**

Do not preselect who hosts whom. Compare:
- ADR hosts OpenCode as an execution runtime;
- OpenCode hosts ADR's coordination/governance capabilities;
- a joint runtime with peer responsibilities and an agreed boundary.

Assess state ownership, lifecycle, invocation direction, authority preservation, and architectural reversibility. No integration decision or ADR changes have been approved.

**Next research step**

Continue evidence-driven comparison: verify HTTP execution completion/result retrieval, abort and permission workflows, workspace/worktree isolation, and ACP capability limits. Then derive a neutral minimal interaction boundary. Do not implement yet.

**Research artefacts**

See the dated OpenCode research notes in the working research workspace. Their paths must be verified before reuse or linking; this index intentionally does not invent repository paths for external notes.

## Canonical paths (navigation)

Architecture levels:
- Level 1 — Functional Architecture: `docs/architecture/ADR-functional-decomposition-level-1-2026-12-05.md`
- Level 2 — Functional Decomposition: `docs/architecture/adr-level-2-functional-decomposition-manifest.md`
- Level 3 — Implementation Architecture: `docs/architecture/adr-level-3-implementation-architecture.md`
- Level 4 — Detailed Design: `docs/architecture/adr-level-4-detailed-design.md`
- Level 5 — Implementation: `src/`, `tests/`, `CMakeLists.txt`
- Design principles: `docs/architecture/principles.md` (⚠ currently empty — not a source of truth yet)

Standards and contracts:
- Interface Contract Standard (ADR-STD-001): `docs/standards/interface-contract-standard.md`
- ADR-CONTRACT-001 — TaskRepository: `docs/contracts/task-repository-contract.md`
- ADR-CONTRACT-002 — Stored Object: `docs/contracts/ADR-contract-002.md`
- ADR-CONTRACT-003 — Task Management: `docs/contracts/ADR-contract-003.md`
- Provider / component contracts: `docs/architecture/contracts/`

Implementation and open questions:
- Implementation inventory: `docs/implementation/implementation-inventory.md`
- Component boundaries: `docs/architecture/component-boundaries.md`
- Open questions register: `docs/open-arch-questions/ADR-open-questions.txt`
- Provenance: `docs/open-arch-questions/ADR-provenance.md`

Roadmap and decisions:
- Roadmap: `docs/roadmap.txt`
- Core technology decision: `docs/adr/ADR-001-core-technology.md`

## Bookmark maintenance

- Add dated checkpoints when a substantial decision or research stage is completed.
- Record status explicitly: approved decision, open question, hypothesis, or completed research.
- Link to canonical repository documents/commits where possible.
- Keep this file short; detailed reasoning belongs in the relevant document or research note.
