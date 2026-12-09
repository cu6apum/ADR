# ADR–OpenCode HTTP Integration Proof of Concept

**Purpose:** verify whether the installed OpenCode instance (v2.4.5, managed
service on 127.0.0.1) can serve as a programmatically controlled execution
environment for the ADR project through its HTTP API: accept an external
read-only task, execute it, expose progress through events, and return its
result — without disturbing any running instance or session.

**Status:** isolated technical experiment, dated 2026-12-08. Not an ADR
architecture decision. No ADR repository files are read, modified, or referenced
by this experiment.

**Contents:**

- `README.md` — this file.
- `openapi-2.4.5.json` — the OpenAPI 3.1 specification served by the installed
  server at `GET /openapi.json`; the authoritative description of the installed
  API surface (166 paths).
- `evidence/` — artifacts of the verification runs: captured event streams,
  request/response samples (sanitized), command outputs.

All experiments use a dedicated session with a caller-supplied ID and never
touch any pre-existing session.
