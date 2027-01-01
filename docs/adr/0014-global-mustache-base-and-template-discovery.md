# ADR-0014: Templates live behind an absolute, global Mustache base

## Status

Accepted (2027-01-01)

## Context

The first HTML page slice (`GET /collections`, Mustache templates) hit a
diagnoses-stalling bug family: pages rendered empty under the real app while
standalone probes rendered fine. Separate causes stacked:

1. **Crow resets the route-level template base before every request.**
   `mustache::set_base()` configures the *route-level* base; a `TaggedRule`'s
   `handle()` resets that slot to the *global* base on each request
   (crow/routing.h, just before calling any handler). So a base configured at
   registration time with `set_base()` effectively has no effect — the legacy
   coin-app met the same trap (its workaround was route-by-route
   templates_base). The app-level knob is `mustache::set_global_base()`.

2. **Relative template paths break under the e2e suite.** The e2e harness runs
   the app binary from `build/`; a CWD-relative base resolves differently
   depending on who launches the process.

3. **A running zombie serves stale code.** An un-reaped coin_app from manual
   debugging keeps port 9001 and answers with pre-fix behavior, poisoning every
   subsequent verification until killed by exact PID.

The debugging window cost several hours and two false theories (trailing-slash
joining — Crow appends slashes itself; per-TU static ref duplication — inline
function-local statics merge under ODR just fine).

## Decision

- Template base is configured **once**, at page registration, via
  `crow::mustache::set_global_base()` — never `set_base()`.
- The base path comes from CMake as an absolute compile definition
  (`COINAPP_TEMPLATE_DIR="${CMAKE_SOURCE_DIR}/src/ui/templates"`, defined
  `PRIVATE` on `web_lib`); the C++ side defensively appends a trailing slash
  when missing.
- Templates live in `src/ui/templates/`, page handlers under
  `src/web/pages/`, wired by a single `web::register_pages(app, repos)` verb
  from the composition root — parallel to `register_api_routes`.
- Page tests are ordinary e2e cases: `AppProcess` + `wait_until_ready()`
  (forgetting the harness means `status_code == 0`, not 404 — the suite's
  canary symptom for this omission).
- Zombie rule: before any manual verification of a rebuilt binary, kill stale
  `coin_app` processes by exact PID (`pgrep -af "^\./coin_app"`), never
  blanket `pkill -f` — the latter self-matches the invoking shell and can
  silently no-op.

## Consequences

- The UI slice template pipeline has a single configuration point; new page
  slices add templates and handlers without touching machinery.
- The e2e suite exercises real rendering (title + seeded domain data) per page.

## Alternatives considered

- Per-route `custom_templates_base` (legacy's approach) — rejected: N
  registrations, one value; the failure mode invites drift.
- Embedding templates into the binary (qrc-style) — rejected for now: adds a
  generation step for zero benefit at this scale; revisit if deployment ever
  outgrows the dev-folder layout.
