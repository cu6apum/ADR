# ADR Identifier Register

**Status:** Draft for Owner Review
**Date:** 2026-12-07
**Maintained by:** Qwen (for Project Owner review)

---

## Purpose

This register records which identifiers are allocated in ADR, where each
identified document lives, and which number is free next.

Its purpose is narrow: to prevent two documents from claiming the same number,
and to prevent a number from being assigned from memory. Before this register
existed, `ARCH-PROPOSAL-007` was assigned by continuation of the highest known
number, with no in-repo record to confirm it.

## What this register is not

- It is **not** a status register. It does not record whether a document is
  approved, under review, or draft.
- It is **not** a roadmap, a task backlog, or a list of planned identifiers.
- It is **not** a navigation index. `docs/bookmarks.md` serves that role.

## Authority

**The status of every document is authoritative in that document's own header.**
This register deliberately carries no status column, so that it cannot become a
second, potentially stale, statement of status. Where this register and a
document disagree about anything other than identity and location, **trust the
document**.

This follows the rule already recorded in `docs/bookmarks.md`: "The status in
each document's own header is authoritative; if it conflicts with this index,
trust the document."

---

## Identifier families

| Family | Subject | Allocated | Next free |
|---|---|---|---|
| `ADR-NNN` | decision records | 001 | 002 |
| `ADR-STD-NNN` | interface and engineering standards | 001 | 002 |
| `ADR-CONTRACT-NNN` | interface contracts | 001, 002, 003, 004, 005, 006 | 007 |
| `ARCH-PROPOSAL-NNN` | architectural proposals and decisions | 006, 007, 008 | 009 |
| `AQ-NNN` | open architectural questions | 001, 002 | 003 |

The three `ADR-*-001` identifiers belong to **different** families and denote
different documents. They are not interchangeable and must not be read as
versions of one another:

- `ADR-001` — a decision record.
- `ADR-STD-001` — a standard.
- `ADR-CONTRACT-001` — an interface contract.

---

## `ADR-NNN` — decision records

| Number | Document | Path |
|---|---|---|
| 001 | ADR-001: Технологическая основа ядра | `docs/adr/ADR-001-core-technology.md` |

Next free: **002**.

## `ADR-STD-NNN` — standards

| Number | Document | Path |
|---|---|---|
| 001 | ADR Interface Contract Standard | `docs/standards/interface-contract-standard.md` |

Next free: **002**.

## `ADR-CONTRACT-NNN` — interface contracts

| Number | Document | Path |
|---|---|---|
| 001 | ADR-CONTRACT-001 — TaskRepository Interface Contract | `docs/contracts/task-repository-contract.md` |
| 002 | ADR-CONTRACT-002 — Stored Object Contract | `docs/contracts/ADR-contract-002.md` |
| 003 | ADR-CONTRACT-003 — Task Management Interface Contract | `docs/contracts/ADR-contract-003.md` |
| 004 | ADR-CONTRACT-004 — Model Provider Adapter Interface Contract | `docs/contracts/ADR-contract-004.md` |
| 005 | ADR-CONTRACT-005 — Result Store Interface Contract | `docs/contracts/ADR-contract-005.md` |
| 006 | ADR-CONTRACT-006 — Executor Interface Contract | `docs/contracts/ADR-contract-006.md` |

Next free: **007**.

## `ARCH-PROPOSAL-NNN` — architectural proposals

| Number | Document | Path |
|---|---|---|
| 006 | Architecture Proposal — TaskRepository Abstraction Ownership | `docs/architecture/repository-abstraction-ownership.md` |
| 007 | Architecture Proposal — Task Management Component Boundary | `docs/architecture/task-management-component-boundary.md` |
| 008 | Architecture Proposal — First Working ADR Agent: Task Execution through One Model Provider | `docs/architecture/first-agent-execution-boundary.md` |

Next free: **009**.

**Note on 007.** This number was assigned by continuation before this register
existed, and its confirmation was recorded as an open question
(`ARCH-PROPOSAL-007` OQ-8). Allocating it here is what confirms it. Neither
proposal is recorded as a formal ADR; `ARCH-PROPOSAL-006` states that explicitly.

## `AQ-NNN` — open architectural questions

Both entries live in a single register file, not in separate documents.

| Number | Subject | Path |
|---|---|---|
| 001 | Layered vs Tree vs Hybrid architecture for the technical dependency structure | `docs/open-arch-questions/ADR-open-questions.txt` |
| 002 | Representation of engineering work | `docs/open-arch-questions/ADR-open-questions.txt` |

Next free: **003**.

---

## Allocation rule

**Take the next free number in the family.** Numbers are identifiers, not a
record of creation history: a document's number does not encode when it was
written, and no ordering should be inferred from it.

Concretely:

1. Determine the family from the subject of the document.
2. Read the "Next free" value for that family in this register.
3. Use it, and increment that value in the same change that introduces the
   document.

A number is **not** reclaimed once released by a document. If a proposal is
superseded, its number stays allocated and the superseding document takes a new
number. This keeps references in other documents from silently pointing at a
different document over time.

The Project Owner confirms allocation at the time a document is committed. An
agent assigns the next free number; it does not treat the assignment as approval
of the document's content.

---

## Known naming inconsistencies

These are recorded so that they are visible.

| Observation | Detail |
|---|---|
| Contract filenames are inconsistent | `ADR-CONTRACT-001` lives in `task-repository-contract.md` (descriptive name), while 002 and 003 live in `ADR-contract-002.md` and `ADR-contract-003.md` (numbered names) |
| Filename casing differs from the identifier | files use `ADR-contract-00N` (lowercase) while the identifier is `ADR-CONTRACT-00N` |
| Proposal filenames carry no number | `ARCH-PROPOSAL-006` and `007` live in descriptively named files |
| `ADR-001` is written in Russian | while the majority of `docs/` records are in English |
| Directory structure is unsettled | the Project Owner has noted that `docs/` will be reorganised later |

### Planned resolution (Owner direction, 2026-12-07)

The Project Owner has confirmed that **the inconsistencies above are to be fixed
when the `docs/` directory structure is reorganised** — not merely moved.

That work must therefore, in a single change:

1. reorganise the directory structure;
2. resolve the inconsistencies listed above;
3. update every path in this register, verifying each against the filesystem
   rather than assuming it;
4. update cross-references in other documents — `docs/bookmarks.md` carries a
   canonical-paths list, and `docs/architecture/component-boundaries.md` links to
   the ownership and task records;
5. record this register's own new path, since other documents will refer to it.

Do not split steps 1 and 2 across separate changes: moving files without fixing
the names would leave the inconsistencies recorded here still open, and fixing
the names separately would move the register twice.

---

## Unresolved reference: `Task NNN`

**Status: unresolved.** Investigated 2026-12-07 at the Owner's direction. The
origin of these numbers is **not established**, and no numbering system has been
reconstructed after the fact.

### What was found

The numbers appear in two places, and in neither is the scheme defined.

| Reference | Where | Form |
|---|---|---|
| `Task 006`, `Task 007` | `docs/architecture/repository-abstraction-ownership.md`, `docs/architecture/repository-abstraction-implementation-task.md` | prose in the documents; they denote the work that introduced `adr_repo_api` |
| `Task 003`, `Task 004`, `task 008`, `Task 008C`, `Task 008D` | commit messages `ccd6cc0`, `9d462ca`, `5e17312`, `2454c1e`, `31f6421` (2026-12-01 to 2026-12-03) | commit subjects only |

### What was checked

- **Repository text.** No document, skill, or configuration file states what
  allocates these numbers or what a task denotes.
- **Git history.** No notes, no tags. The numbers surface only in commit subjects
  and in document prose.
- **External tracker.** The remote `https://github.com/cu6apum/ADR` is public and
  has Issues enabled, but the tracker holds **no content**: zero issues of any
  state, zero milestones, zero pull requests. It is therefore not the source.

### Gaps that rule out a simple sequence

- `001`, `002`, and `005` appear nowhere.
- `008` carries sub-letters `C` and `D`, but `A` and `B` appear nowhere.
- `006` and `007` are described as implementation work, yet no commit subject
  carries those numbers.

The numbering is therefore **incomplete and internally unexplained**, not merely
undocumented.

### Consequence

These numbers are **not** adopted as an ADR identifier family and are **not**
entered in the allocation tables above. They are recorded here so the gap stays
visible and so that no future document treats `Task 006` as a defined reference.

Any future use of this scheme would require the Owner to define it explicitly.

---

## Maintenance rule

- Add a row when a document bearing an identifier is committed. Do not pre-allocate numbers for documents that do not exist.
- Update the "Next free" value in the same change that introduces the document.
- Do not record status here. Status belongs to the document header.
- Do not delete a row when a document is superseded or withdrawn; mark the situation in the superseding document instead.
- Do not convert this register into a task list.
- When a number is confirmed rather than assumed, note the confirmation in the relevant family section, as done for `ARCH-PROPOSAL-007`.
