# OpenCode HTTP Integration — Local Verification and Minimal Proof of Concept

**Date:** 2026-12-08
**Experiment location:** `/Volumes/Work/ADR/docs/adr-opencode-poc-2026-12-08/` (created 2026-12-08 outside the ADR repository; moved into the repository's `docs/` by Owner decision on 2026-12-08; untracked, not committed)
**Status:** isolated technical experiment. Not an ADR architecture decision. No ADR files were read, modified, or committed.
**Method:** every conclusion below is either *verified* against the installed instance (with the evidence file named) or explicitly marked *inferred*.

---

## 1. Environment and version identification

| Fact | Value | Evidence |
|---|---|---|
| Installed CLI version | `opencode v2.4.5` | `opencode-cli --version` |
| Server-reported version | `2.4.5` | `GET /api/info` (`evidence/` capture in section 3) |
| Desktop app | `ai.opencode.desktop` 2.4.5 (Electron) | process list, `~/Library/Application Support/ai.opencode.desktop/` |
| How the instance runs | managed background service: `opencode-cli serve --service`, PID 7587 | `ps` output; registration file `~/.local/state/opencode/service.json` |
| CLI binary | `~/Library/Application Support/ai.opencode.desktop/cli/2.4.5-arm64/opencode-cli` (235 MB, self-contained) | directory listing |
| HTTP endpoint | `http://127.0.0.1:49374` — loopback only | `lsof`: `TCP 127.0.0.1:49374 (LISTEN)` by PID 7587 |
| Authentication | HTTP Basic, username `opencode`, 43-char password in `~/.local/state/opencode/service.json` (mode 600). All `/api/*` and `/openapi.json` return 401 without it. Password never printed in this report. | verified by unauthenticated probes (401) and authenticated probes (200) |
| Service registration | `service.json`: `{id, version, url, pid, password}` | file read, fields redacted |
| Installed API metadata | `GET /openapi.json` → OpenAPI 3.1, title "opencode HttpApi", **166 paths** | saved as `openapi-2.4.5.json` |
| PTY helper | `opencode-pty 0.6.0-9a39dc481a87f890` daemon | process list |
| TypeScript SDK | **not available** without installation: `node`, `npm`, `bun`, `deno` all absent; the CLI binary is self-contained | `command -v` checks |
| CLI API helper | `opencode api <operationId | method path...>` subcommand makes authenticated requests to the running server (OpenAPI operation IDs accepted) | `opencode-cli api --help` |

**Conclusion:** the installed version does provide a documented HTTP API, and it serves its own authoritative OpenAPI specification at `/openapi.json`. All capability statements in this report are taken from the installed spec and/or live probes of the installed version — not from online documentation.

---

## 2. Capability verification matrix

Classification key: **V** = verified working against the installed version; **P** = present in installed API but not safely exercised; **D** = documented (in ADR research notes, pinned revision `736eee9`) but not found/checked in installed version; **N** = not supported; **?** = unknown.

| Capability | Installed endpoint(s) | Class | Evidence / note |
|---|---|---|---|
| Health / connectivity | `GET /api/info` | **V** | 200; returns version, pid, hostname, urls, tmp path, `capabilities.persistentPty=true` |
| Session creation | `POST /api/session` | **V** | caller-supplied `id` honoured; re-POST with same id returns the session unchanged (`time.created` identical) — idempotent admission verified |
| Prompt submission | `POST /api/session/{id}/prompt` | **V** | caller-supplied message `id`; 200 returns the admitted message with `delivery:"steer"`; response acknowledges queueing, not completion |
| Execution observation | `GET /api/event` (SSE) | **V** | 194 events captured across two concurrent subscriptions; 81 belonging to the PoC session; durable events carry `durable.aggregateID` + `durable.seq`; delta events (`*.delta`, `usage.updated`) are non-durable |
| Result retrieval | `GET /api/session/{id}/message` | **V** | full assistant text retrieved, including `reasoning` and `text` content blocks, `finish`, `model`, `tokens` |
| Message history | same endpoint, params `limit/order/cursor/type` | **V** | 5 messages after first run; 6 after idempotent resend (one extra `idle` marker, no duplicate user message) |
| Session status | `GET /api/session/{id}` | **V** | `time.busy` / `time.idle` timestamps and `outcome` field; observed values: `succeeded`, `interrupted` |
| Wait-for-completion | `POST /api/experimental/session/{id}/wait` | **V** (caveat) | blocks until idle, then returns **204 No Content with no body**; identical response when the session was never running — completion cannot be inferred from this endpoint alone |
| Diff retrieval | `GET /api/session/{id}/diff` | **V** | `{"data":[]}` after the read-only task — confirms no files changed |
| Interruption | `POST /api/session/{id}/interrupt` | **V** (own session only) | idle session → `{"interrupted":false}`; active session → `{"interrupted":true}`, `outcome` becomes `interrupted`, durable `session.step.failed` + `session.execution.interrupted` events, settles in ~2 s. The interrupted assistant message is stored with `finish:"error"` and empty text |
| Permissions | `POST/GET /api/session/{id}/permission`, `GET .../permission/{requestID}`, `POST .../permission/{requestID}/reply` (`decision: once|always|reject`); global `GET /api/permission/request`; `session.create` accepts a `permissions` ruleset (`Permission.Rule`: action/resource/effect) | **P** | mechanism inspected in installed spec; no permission request arose during the read-only task; nothing was granted or denied |
| Event recovery | `GET /api/experimental/session/{id}/log?after=N` | **V** (negative result) | returns only a `log.synced` marker with the current seq — **event payloads are not retained** in the installed configuration; missed events cannot be replayed from this endpoint. SSE itself is documented volatile in the spec |
| Reconciliation after disconnect | message + session endpoints | **V** | full durable transcript and final state retrievable after the fact — this, not event replay, is the recovery path |
| Worktree | `GET/POST/DELETE /api/worktree`, `POST /api/worktree/refresh` | **P** | endpoints present in installed spec; `GET` returned `[]` for the (non-git) PoC project; creation deliberately not exercised per task restrictions |
| ACP surface | `opencode acp` CLI subcommand | **P** | subcommand exists ("Start an Agent Client Protocol server"); not started — it would spawn a private server, outside task restrictions |
| Session/server lifecycle independence | — | **?** | would require a server restart, which is prohibited; inferred from the durable-storage model and the presence of session import/export endpoints, but **not verified** |

---

## 3. Proof-of-concept procedure and results

**Dedicated session (clearly identified):** `ses_adrpoc_1796678470`
Title: "ADR PoC — read-only verification task". Location: the PoC directory itself. Agent: `build`. Model: `omlx/Qwen4-35B-A3B-oQ4e-mtp`. The pre-existing interactive session was never touched, listed-into, or interrupted.

**Prompt message:** `msg_adrpoc_1796678470`, text exactly as specified by the task (read README; report title, purpose, top-level directories; no modifications, builds, tests, or external services).

**Cycle executed:**

1. **Connect** — `GET /api/info` with Basic auth → 200 (section 1).
2. **Create session** — `POST /api/session` with caller-supplied id → 200, session created at the PoC directory (`evidence/create-session-response.json`).
3. **Idempotency check** — re-POST with the same session id → same session returned, `time.created` unchanged (`evidence/recreate-same-id.json`).
4. **Observe** — SSE subscription `GET /api/event` opened before submission (`evidence/events.log`, 194 events; PoC-session subset with durable seq 1–53 in `evidence/events-poc-session.json`).
5. **Submit** — `POST /api/session/{id}/prompt` → 200, message admitted with `delivery:"steer"` (`evidence/prompt-response.json`).
6. **Detect completion** — session `outcome:"succeeded"`, `time.idle` advanced; `POST .../wait` returned 204. Wall time ≈ 6.2 s (busy 1796678498998 → idle 1796678505200).
7. **Retrieve result** — `GET .../message`: 3 assistant steps; final text correctly reports the README title ("ADR–OpenCode HTTP Integration Proof of Concept"), its purpose, and the single top-level directory (`evidence/`). (`evidence/messages-1.json`)
8. **Verify no changes** — `GET .../diff` → `{"data":[]}` (`evidence/diff.json`).
9. **Record identifiers** — session and message IDs in `evidence/session-ids.txt`; event IDs are `evt_*` with durable seq numbers.

**Resource accounting observed:** tokens input 6492, output 374, reasoning 297, cache read 11841; `cost: 0` (field present, value provider-specific).

**Idempotent resend test:** re-POST of the same prompt message id returned the **original** message (same id, same created timestamp), triggered a no-work wake (`session.execution.started` → `session.execution.succeeded`, seq 42–43, no steps), added one `idle` marker message, and did **not** duplicate the user message or re-execute the task. Retry-safe admission verified.

---

## 4. Sanitized request/response examples

All examples are from the installed version; the password is redacted everywhere.

**Create session (idempotent):**

```
POST /api/session
Authorization: Basic <redacted>
Content-Type: application/json

{"id":"ses_adrpoc_1796678470","title":"ADR PoC — read-only verification task",
 "location":{"directory":"/Users/billy/Documents/adr-opencode-poc-2026-12-08"}}

→ 200
{"data":{"id":"ses_adrpoc_1796678470","projectID":"dd9773d2…","cost":0,
 "tokens":{…},"time":{"created":1796678470277,"updated":1796678470277},
 "title":"ADR PoC — read-only verification task",
 "location":{"directory":"/Users/billy/Documents/adr-opencode-poc-2026-12-08"}}}
```

**Submit prompt:**

```
POST /api/session/ses_adrpoc_1796678470/prompt
{"id":"msg_adrpoc_1796678470","text":"Read the project README and report …"}

→ 200
{"data":{"id":"msg_adrpoc_1796678470","sessionID":"ses_adrpoc_1796678470",
 "time":{"created":1796678498996},"type":"user",
 "payload":{"text":"…"},"delivery":"steer"}}
```

**Interrupt (active execution, own session):**

```
POST /api/session/ses_adrpoc_1796678470/interrupt
→ 200
{"interrupted":true}
```

**Session state after completion:**

```
GET /api/session/ses_adrpoc_1796678470
→ {"data":{… "time":{"created":…,"updated":…,"busy":1796678498998,"idle":1796678505200},
   "outcome":"succeeded","tokens":{"input":6492,"output":374,"reasoning":297,…}}}
```

**Session log (recovery attempt):**

```
GET /api/experimental/session/ses_adrpoc_1796678470/log?after=35
→ 200 (text/event-stream)
data: {"type":"log.synced","aggregateID":"ses_adrpoc_1796678470","seq":41}
```

No historical event payloads — only the sync marker. (Matches the ADR research expectation that Bus payload persistence defaults off; now verified against the installed version.)

---

## 5. Event sequence observed (PoC session, durable seq)

```
seq 1  session.inbox.enqueued        (prompt admitted, delivery steer)
seq 2  session.execution.started
seq 3  session.instructions.updated
seq 4  session.inbox.delivered
seq 5–22   step 1: step.started, first-token, reasoning.*, tool.input.started/called/success (3 tools)
seq 23–32  step 2: reasoning + 1 tool call
seq 33–40  step 3: reasoning + final text (text.started/delta/ended)
seq 41 session.execution.succeeded   ← completion signal (durable)
seq 42–43  no-work wake from the idempotent resend (started → succeeded)
seq 44–53  interrupt-test run: inbox.enqueued → execution.started → step.started →
           step.failed → session.execution.interrupted   (outcome: interrupted)
```

Non-durable events interleaved: `session.reasoning.delta`, `session.text.delta`, `session.usage.updated`. Global stream also carries unrelated events (shell/job/provider/model/plugin updates) — an adapter must filter by `data.sessionID`.

---

## 6. Recovery and interruption analysis

**Verified:**

- **Reconnect:** a new SSE subscription works at any time; two concurrent subscriptions both received the full event flow. Multiple observers are safe.
- **Missed-event recovery:** **not available** from the durable log endpoint (payloads not retained by default) and SSE offers no replay parameter in the installed spec (only a `types` filter). The spec documents SSE as volatile.
- **State reconciliation:** after any disconnect, `GET /api/session/{id}` (outcome, busy/idle timestamps, tokens) and `GET /api/session/{id}/message` (full durable transcript with per-part timing) are sufficient to reconstruct what happened. This was demonstrated end-to-end: the transcript was retrieved long after the events had streamed.
- **Completion detection:** reliable signals are the durable `session.execution.succeeded` / `session.execution.interrupted` events, or polling `outcome` + `time.idle`. The `wait` endpoint blocks until idle but returns an empty 204 that does not distinguish "finished" from "never running" — it is a convenience, not a receipt.
- **Interruption:** on an idle session `{"interrupted":false}` (no side effects); on an active session `{"interrupted":true}`, the run settles within ~2 s, `outcome` becomes `interrupted`, and the partial assistant message is stored with `finish:"error"` and empty text. "Interrupt accepted" and "settled" are distinct moments — the adapter must poll state after an interrupt, as the response does not prove cleanup.
- **Permission representation:** requests are per-session objects with an action/resource shape; replies accept `once`, `always`, `reject`; a session can be created with a restrictive ruleset applied on top of the agent's rules. None of this was exercised — the read-only task triggered no permission requests, and nothing was granted.

**Inferred (not verified — would require prohibited actions):**

- Server-side detection of client disconnection (no safe test available).
- Session and server lifecycle independence: sessions are stored durably and import/export endpoints exist, suggesting sessions survive a server restart, but this was **not** tested (restart prohibited).
- Behaviour of permission `ask` flows under unattended conditions.
- ACP transport behaviour (subcommand exists; starting it was out of scope).

---

## 7. Limitations and unresolved questions

1. **No durable event replay.** The only recovery path is message/state polling. An ADR adapter must treat SSE as best-effort observation and design reconciliation around `message` + `session` endpoints. Whether payload retention can be enabled by configuration was not tested (configuration changes are prohibited).
2. **Experimental surface.** `wait`, session `log`, and several other endpoints are explicitly experimental in the installed spec; no compatibility guarantee applies to them.
3. **No API versioning contract observed.** The installed server serves its OpenAPI spec, but nothing in the evidence establishes a stability promise for `/api/*` across versions. An adapter should pin behaviour to v2.4.5 observations and re-verify after any upgrade.
4. **Authentication is local-file based.** Basic-auth password lives in `~/.local/state/opencode/service.json` (mode 600). An ADR adapter must read it securely and never log it; loopback-only binding limits exposure but does not remove the credential-handling duty.
5. **No SDK for a C++ consumer.** Raw HTTP + SSE is the integration path on this machine (the `opencode api` CLI helper exists but is a convenience, not a library).
6. **Workspace isolation is not automatic.** Session concurrency is keyed by session ID; two sessions pointed at one directory are not mutually excluded (consistent with the ADR research on the pinned revision). Worktree endpoints exist but creation was not exercised. Parallel editing assignments need ADR-side worktree discipline.
7. **Unresolved questions:** permission `ask` behaviour under unattended operation; durability of sessions across server restarts; whether event-payload retention can be enabled; ACP fit as an alternative transport; behaviour of the interrupt `resume` query parameter.

---

## 8. ADR integration implications (analysis only — no design, no decisions)

**What ADR would own:**

- Task identity and lifecycle (Task ≠ Session — the installed session model confirms this: sessions carry conversation/execution state, `outcome` reflects *execution* success, not engineering correctness);
- authority and approval decisions (mapping OpenCode permission asks into ADR's policy, with unattended behaviour defined explicitly);
- independent quality control and evidence sufficiency (the durable transcript, tool-call records, and diff are *evidence sources*, not verdicts);
- Owner-facing acceptance;
- the durable mapping ADR-work-identity ↔ OpenCode-session-id (caller-supplied ids make this mapping clean and retry-safe — verified).

**What OpenCode could provide (verified against v2.4.5):**

- isolated session creation with idempotent caller-supplied ids and a directory-scoped location;
- per-session permission rulesets at creation time;
- asynchronous prompt admission with ack semantics and retry-safe message ids;
- progress observation via SSE (filterable, durable seq numbers on lifecycle events);
- durable transcript retrieval (messages with parts, timing, model, tokens, finish reasons);
- diff retrieval per session turn;
- interruption with observable settlement;
- status/outcome/cost accounting.

**Capability gaps that could block or shape the integration:**

1. the absence of durable event replay forces a poll-and-reconcile adapter design (workable, but it must be the design, not an afterthought);
2. reliance on experimental endpoints (`wait`, `log`) must be avoided or isolated behind an anti-corruption layer;
3. no stability guarantee for `/api/*` — version pinning and re-verification discipline is required;
4. parallel work requires ADR-owned worktree orchestration (endpoints exist; policy does not);
5. unattended permission policy is undefined on both sides and must be decided before any autonomy is granted;
6. an OpenCode `outcome:"succeeded"` must never be translated into an ADR Task transition without independent QC — the transport delivers results, it does not verify them.

---

## 9. Final verdict

**Ready with identified limitations** — for an isolated adapter prototype.

The complete control cycle (connect → create → submit → observe → detect completion → retrieve result → retrieve messages → verify diff → interrupt) was verified end-to-end against the installed OpenCode v2.4.5 without disturbing the running instance or any existing session. The limitations in section 7 are real but none is blocking for a prototype; each must be designed around explicitly (poll-based reconciliation, no experimental endpoints in the core path, version pinning, ADR-owned workspace isolation, explicit unattended permission policy).

---

## Final discipline check

- [x] The existing interactive session (`ses_dadc3d839ffeNU4LoedKNSzWip`) was not modified, interrupted, or attached to; it was only read via `GET` and remains present with `outcome:"succeeded"`.
- [x] The ADR repository (`/Volumes/Work/ADR`) is unchanged: `git status -s` shows only the pre-existing `?? docs/opencode/`; HEAD remains `7bf7adf`.
- [x] No configuration or global settings changed: `~/.config/opencode/opencode.json` and `service.json` mtimes predate the experiment (Dec 7, before Dec 8 00:19).
- [x] No packages installed, no processes restarted, no permissions granted or denied, no worktrees created.
- [x] The proof-of-concept session is clearly identified: `ses_adrpoc_1796678470` (plus interrupt-test message `msg_adrpoc_int_*` in `evidence/session-ids.txt`).
- [x] Verified vs inferred is stated for every capability in sections 2 and 6.
- [x] No credentials, keys, or environment-variable values appear in this report or in the evidence files' contents beyond the redacted references above.
