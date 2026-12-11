---
name: glossary-translation-sync
display-name: Glossary Translation Sync
description: Keep the Russian reading version of the ADR glossary in sync. Use whenever docs/architecture/adr-glossary.md is modified - mirror the change into docs/architecture/adr-glossary_RU.md in the same task.
user-invocable: true
---

# Glossary Translation Sync

## Rule

`docs/architecture/adr-glossary.md` (English) is the normative document.
`docs/architecture/adr-glossary_RU.md` is its Russian reading version for
readers who are not fluent in English; the Russian file's header states that
the English original is normative.

**Whenever the English glossary is modified, apply the equivalent change to
the Russian file in the same task.** This covers:

- entry additions, removals, or rewording (Class 1 / Class 2 / Class 3);
- status changes: version, document status, pending markers;
- source-reference corrections (section numbers, quotations);
- header changes, section restructuring, maintenance-note updates.

## Translation discipline

1. The two files must never disagree on facts, statuses, or references.
2. Keep identifiers, file paths, section references (e.g. `L2 §2`, `C2 §4.1`),
   and status labels (Approved, Draft for Owner Review, working foundation,
   pending) exactly as in the original; do not translate them.
3. Quotations from source documents must match the cited source exactly:
   quote the English text and, where useful, add the Russian rendering
   alongside.
4. Do not invent content absent from the original; do not drop content from
   the translation.
5. Preserve the three-class structure, entry numbering, and cross-references
   ("see Class 2 #1"); they must stay valid after the change.

## Verification after sync

1. Structural parity: same sections, same entry counts per class, same
   cross-references in both files.
2. Run the mixed-language check on the Russian file:
   `perl ~/.config/opencode/skills/no-mixed-language-words/check.pl docs/architecture/adr-glossary_RU.md`
   — hard must be 0.
3. Report the sync in the task completion report: what changed in each file.

## Limits

- Syncing does not authorise changes to the glossary itself; the change must
  already be within the agreed task scope.
- Do not commit or push either file without explicit Owner authorisation.
