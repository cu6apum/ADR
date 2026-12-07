# Implementation Task — M1: Per-Component Include Roots

- **Task ID:** M1 (include-root refactor)
- **Bases on:** Owner decision on OQ-2, recorded in ARCH-PROPOSAL-007 §8.4 and §12 (option M1 accepted).
- **Status:** **Implemented and verified (2026-12-07).** Executed under explicit Owner authorisation. See §9 for the outcome record.
- **Scope:** the CMake include roots of the **existing** targets, the `#include` lines that depend on them, and the two architecture records that describe them. Nothing else.

---

## 0. Guardrails (read first)

- Do **not** create any new CMake target. M1 introduces no component.
- Do **not** move, rename, or delete any file. Physical header layout is unchanged.
- Do **not** change any `target_link_libraries` edge. M1 changes include roots, not dependencies.
- Do **not** change ADR-CONTRACT-001, ADR-CONTRACT-002, ADR-CONTRACT-003, ADR-STD-001, or any Level 1/2/3/4 document.
- Do **not** add include roots to `adr_repo` or `adr_sqlite_repo`. Owner decision: they keep receiving the repository root transitively through `adr_repo_api`. Explicit duplication adds nothing.
- Do **not** attempt adapter-to-adapter header isolation. Explicitly out of scope.
- Do **not** create the `adr_task_management` target or any Task Management code. That is a separate, later task.
- Do **not** touch `docs/opencode/` or `HANDOFF.md`.
- Do **not** commit or push.
- Build **out-of-tree**. Do not create build artefacts inside the repository.

---

## 1. Establish the baseline before changing anything

Capture the starting state so that "unchanged" can be proven later, not asserted.

- `git rev-parse HEAD`, `git status -s`, current branch.
- `CMakeLists.txt` in full. Confirm exactly **two** `target_include_directories` calls exist:
  - `adr_core` — `PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src` (lines 19-21);
  - `adr_repo_api` — `INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src` (lines 31-32).
  No other target declares include directories; `adr`, `adr_tests`, `adr_repo_tests`, and `adr_sqlite_repo_tests` obtain roots through linking.
- Confirm no header is listed as a target source and there is no `file(GLOB)`.
- Enumerate every quoted `#include` under `src/` and `tests/`. Expected: **16** lines — 14 with a `core/` or `repo/` prefix, and 2 including `"repository_contract.hpp"` without a prefix.
- Run a clean out-of-tree configure, build with the strict flag set, and `ctest`. Record: target list, warning count, test counts, and the dependency graph.

**Stop and escalate if the baseline does not match the above.** Do not proceed on a different starting state.

---

## 2. Change the include roots

Only two lines change.

| Target | Before | After |
|---|---|---|
| `adr_core` | `PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src` | `PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/core` |
| `adr_repo_api` | `INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src` | `INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src/repo` |

Unchanged, by explicit decision:

- `adr_repo`, `adr_sqlite_repo` — no include root of their own; they receive `${src}/repo` through `adr_repo_api`, which they link `PUBLIC`.
- `adr`, `adr_tests`, `adr_repo_tests`, `adr_sqlite_repo_tests` — no include root of their own; they receive roots through linking.

---

## 3. Edit the include lines

Prefixes are removed. **No file moves.** Fourteen lines change:

| File | Line | Before | After |
|---|---|---|---|
| `src/core/task.cpp` | 1 | `"core/task.hpp"` | `"task.hpp"` |
| `src/repo/task_repository.hpp` | 3 | `"core/task.hpp"` | `"task.hpp"` |
| `src/repo/in_memory_task_repository.hpp` | 3 | `"repo/task_repository.hpp"` | `"task_repository.hpp"` |
| `src/repo/in_memory_task_repository.cpp` | 1 | `"repo/in_memory_task_repository.hpp"` | `"in_memory_task_repository.hpp"` |
| `src/repo/sqlite_task_repository.hpp` | 3 | `"repo/task_repository.hpp"` | `"task_repository.hpp"` |
| `src/repo/sqlite_task_repository.cpp` | 1 | `"repo/sqlite_task_repository.hpp"` | `"sqlite_task_repository.hpp"` |
| `src/repo/sqlite_task_repository.cpp` | 2 | `"core/task.hpp"` | `"task.hpp"` |
| `src/main.cpp` | 1 | `"core/task.hpp"` | `"task.hpp"` |
| `tests/task_test.cpp` | 6 | `"core/task.hpp"` | `"task.hpp"` |
| `tests/in_memory_repository_test.cpp` | 7 | `"repo/in_memory_task_repository.hpp"` | `"in_memory_task_repository.hpp"` |
| `tests/sqlite_repository_test.cpp` | 9 | `"repo/sqlite_task_repository.hpp"` | `"sqlite_task_repository.hpp"` |
| `tests/sqlite_repository_test.cpp` | 10 | `"core/task.hpp"` | `"task.hpp"` |
| `tests/repository_contract.hpp` | 11 | `"core/task.hpp"` | `"task.hpp"` |
| `tests/repository_contract.hpp` | 12 | `"repo/task_repository.hpp"` | `"task_repository.hpp"` |

**Not changed:** the two lines including `"repository_contract.hpp"` (`tests/in_memory_repository_test.cpp:8`, `tests/sqlite_repository_test.cpp:11`). They resolve through the including file's own directory and are unaffected by include roots.

**Resolution check after editing.** `"task.hpp"` resolves through `adr_core`'s root. `"task_repository.hpp"` and the adapter headers resolve through `adr_repo_api`'s root, which `adr_repo` and `adr_sqlite_repo` receive by linking it `PUBLIC`, and which they re-export to their consumers.

---

## 4. Update `docs/architecture/component-boundaries.md`

This is a protected record; the change is authorised by this task.

1. **The invariant "Include directives and the physical header layout are unchanged" becomes false as a single statement.** Split it into two separate statements; do not simply delete the false half:

   - *Physical header layout remains unchanged.* Headers are not moved.
   - *Include-root configuration and include directives are intentionally changed under M1.* Include paths now correspond to component boundaries.
2. **The section describing the boundary of `adr_repo_api`** states that the include root is `${src}` and that the abstraction header is reachable through it. That is no longer true. Update it to name the per-component roots and state what each target now exposes.
3. **Keep the residual limitation explicit.** The abstraction header and both adapter headers still sit in a single include root, `${src}/repo`, so a target that links `adr_repo_api` can still reach the adapter headers. Record this as **consciously deferred isolation, not an achieved goal**. Do not describe the roots as providing adapter isolation, and do not present the limitation as closed.
4. **Leave the dependency graph and edge semantics untouched.** They do not change.

---

## 5. Update `docs/implementation/implementation-inventory.md`

This is a protected record; the change is authorised by this task.

- **§7 build structure** — record the include roots exposed by each target, **distinguishing directly declared roots from roots received transitively through target dependencies.** Do not create the impression that every target has its own unique directory.

  Actual roots after M1:

  | Target | Directly declared | Received transitively |
  |---|---|---|
  | `adr_core` | `${src}/core` | — |
  | `adr_repo_api` | `${src}/repo` | — |
  | `adr_repo` | none | `${src}/repo` and `${src}/core`, via `adr_repo_api` |
  | `adr_sqlite_repo` | none | `${src}/repo` and `${src}/core`, via `adr_repo_api` |
  | `adr` | none | `${src}/core`, via `adr_core` |
  | `adr_tests` | none | `${src}/core`, via `adr_core` |
  | `adr_repo_tests` | none | `${src}/repo` and `${src}/core`, via `adr_repo` → `adr_repo_api` |
  | `adr_sqlite_repo_tests` | none | `${src}/repo` and `${src}/core`, via `adr_sqlite_repo` → `adr_repo_api` |

  Note that the two adapters **share** `${src}/repo` with `adr_repo_api`; the root is not unique to either adapter.
- **§3 source structure** — the file tables list paths, and paths do not change. **No edit needed here.** Do not touch them.
- **Do not** mark any capability as implemented or change §10 or §11. M1 implements nothing.

---

## 6. Verification

1. **Clean out-of-tree build** with `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`: zero warnings, zero errors, all targets built.
2. **`ctest`: 3/3 suites pass.** Record `adr_tests`, `adr_repo_tests`, and `adr_sqlite_repo_tests` counts and compare against the baseline captured in §1.
3. **Dependency graph invariance.** Run `cmake --graphviz` before and after, and diff. The target set and every edge must be identical. M1 changes include roots only; any change in edges means the task went out of scope.
4. **Negative check, out of tree — the property M1 was decided for.** The property is: **a consumer of Task Management must not receive the repository root through Task Management's PRIVATE dependency.** Since `adr_task_management` does not exist yet, reproduce outside the repository the scratch configuration used during the OQ-2 analysis:

   - `probe_core` — STATIC, exports `src/core`;
   - `probe_repo_api` — INTERFACE, exports `src/repo`, INTERFACE-links `probe_core`;
   - `probe_task_management` — STATIC, exports `src/app`, PUBLIC-links `probe_core`, **PRIVATE**-links `probe_repo_api`;
   - `probe_consumer` — depends on `probe_task_management` and `probe_core`.

   Verify **two** things:

   - `probe_task_management` **can** include `"task_repository.hpp"` — its own translation unit receives the root through the PRIVATE dependency;
   - `probe_consumer` **cannot** include `"task_repository.hpp"` — the PRIVATE dependency does not propagate the root.

   Record both results in the report, including the compiler message for the failing case. Do not add this check to the repository — a permanent test would require new targets, which §0 forbids. Automating this invariant is deferred to a later architectural-verification effort and is **not** part of this task.

   **Supplementary, not a replacement:** a target linking only `adr_core` cannot include `"task_repository.hpp"`. This confirms the same property on the current target set and may be kept in addition to the check above.
5. **Confirm the two unchanged include lines** still resolve, by a successful build of the test targets.
6. **Confirm no file moved:** `git status` must show modifications only, no renames or deletions.

---

## 7. Report and stop

Deliver the focused diff and a short report:

- the two include-root changes and the fourteen include edits;
- baseline versus post-change test counts;
- the graph diff, stated as identical or listing every difference;
- the negative-check compiler message;
- the exact wording used for the revised invariant and the residual gap.

**Stop.** Do not commit or push. Do not begin the Task Management boundary task.

---

## 8. Explicitly out of scope

| Item | Why |
|---|---|
| New CMake targets | M1 introduces no component |
| `adr_task_management` | separate task, after contract approval |
| Task Management boundary recording | separate Level 4 task, after M1 |
| Adapter-to-adapter header isolation | Owner decision: not now |
| Separate include roots for `adr_repo` / `adr_sqlite_repo` | Owner decision: transitive is sufficient |
| Any contract or standard change | ADR-CONTRACT-001 fixes the physical path, and M1 does not move files |
| Any additional encapsulation hardening | not requested |

---

## 9. Implementation Outcome — 2026-12-07

Executed under explicit Owner authorisation. This section records the result; it does not alter the plan above.

### 9.1 What was changed

- **Include roots (2 lines).** `adr_core` → `PUBLIC ${src}/core`; `adr_repo_api` → `INTERFACE ${src}/repo`. No other target declares a root.
- **Comment correction.** The comment above `adr_repo_api` claimed the target re-used `adr_core`'s `${src}` root and changed no include directives. Both statements became false under M1 and were corrected; the claim that the physical header structure is unchanged remains true and was retained.
- **Include lines (14).** All `core/...` and `repo/...` prefixes removed. The two `"repository_contract.hpp"` includes were left unchanged, as they resolve through the including file's own directory.
- **Records updated.** `docs/architecture/component-boundaries.md` (boundary section rewritten, residual limitation recorded, invariant split into two statements) and `docs/implementation/implementation-inventory.md` (new §7.1 include-roots table).
- **No files moved or deleted.** `git status` shows modifications only.

### 9.2 Verification evidence

- Clean out-of-tree configure and build with `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`: **zero errors, zero compiler warnings**. Four linker warnings (`ld: warning: search path '/usr/local/opt/gettext/lib' not found`) are present identically in the baseline and are an environment condition, not a code defect.
- `ctest`: **3/3 suites passed**, matching the baseline.
- **Dependency graph invariance.** `cmake --graphviz` before and after: **9 edges, identical**, including edge types (`adr_repo → adr_repo_api` and `adr_sqlite_repo → adr_repo_api` Public; `adr_repo_api → adr_core` Interface; the remainder Private).
- **Negative check, both sides**, run out of tree on the exact flags from `compile_commands.json`:
  - the component's own translation unit **can** include `task_repository.hpp` (exit 0);
  - its consumer **cannot** (exit 1, `fatal error: 'task_repository.hpp' file not found`).
  - Supplementary, on a real target: `adr`, whose only root is `src/core`, also cannot include it.
- **Documentation checked against the actual configuration**, not against the plan: the include-roots table in §7.1 was verified line by line against the compile flags of every translation unit. No discrepancy.

### 9.3 Residual limitation, recorded not closed

`${src}/repo` still contains the abstraction header **and** both adapter headers, so a target linking `adr_repo_api` can still reach the adapter headers. This is recorded in both documents as **consciously deferred isolation, not an achieved goal**. Adapter-to-adapter header isolation remains open.

### 9.4 Deferred

- Permanent automation of the negative check — deferred to a later architectural-verification effort; adding it would require a new target, which §0 forbids.
- The `adr_task_management` target and the Task Management boundary recording — separate tasks.

---

## Stop

Change include roots and the include lines that depend on them. Update the two records. Verify. Do not commit or push. Do not expand scope.
