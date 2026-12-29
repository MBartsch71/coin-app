# ADR-0001: Composition-root main and web library from day one

- Status: accepted
- Date: 2026-12-19
- Deciders: Matthias (with Hermes as mentor/reviewer)

## Context

The legacy coin-app started with all route handlers, form parsing, and error mapping inline in `main.cpp` (~260 lines by Phase 3). Extracting them afterwards (legacy ADR-0013) proved the value: unit-testable parsing, one error→HTTP mapping, readable wiring. The rewrite starts fresh — the question is whether to begin with the target architecture or let it evolve again.

## Decision

**The new app starts with the composition-root structure immediately:**

- `main.cpp` only wires: load config once, construct repositories, register routes as one-line delegations.
- Route handlers live as free functions in `src/web/handlers/` (CMake target `web_lib`), each taking its repository by `const&`. The web layer groups by role since the R6 consolidation: `handlers/` (per-aggregate HTTP handlers), `json/` (pure parsers + shared accessors), `support/` (shared HTTP mapping), `pages/` (reserved for the UI slice).
- Domain persistence lives in per-aggregate repositories under `src/<aggregate>/`, each its own CMake library (`collection_lib`, ...). All SQL stays inside repositories; errors cross the boundary as `std::expected` with a per-repository error enum.

No mock/interface ceremony: handlers are tested against the real disposable test database via the integration suite.

## Consequences

### Positive
- No second "big refactor" project; the structure that emerged as the good end-state is the starting state.
- New aggregates follow one recipe: struct + repository + lib + handler + one-line route.
  **Four CMake touchpoints per aggregate** (verified by slices 1 and 4):
  1. `add_library(<agg>_lib ...)` in root `CMakeLists.txt`
  2. `target_link_libraries(<agg>_lib PRIVATE PkgConfig::PQXX)`
  3. test source registered in `tests/CMakeLists.txt` (`integration_tests` sources)
  4. `<agg>_lib` added to the consuming targets (test binary, `web_lib`)
  Missing any produces a characteristic failure: missing include dir -> file-not-found;
  missing test source -> phantom green; missing lib link -> undefined reference.
- The integration suite (real DB) covers handlers without HTTP from day one.

### Negative / Risks
- Slightly more files/CMake targets for tiny features; accepted as the fixed cost of the recipe.
- ~~Per-repository error enums (rather than one shared enum) are a known duplication; revisit if a third repository repeats the pattern exactly.~~ **Resolved 2026-12-23:** the third aggregate (coins) repeated the pattern, so the taxonomy was consolidated into a shared `repository::RepositoryError` (`src/repository_error.hpp`) with a single `web::to_response` (`src/web/error_mapping.hpp`). Repositories alias the shared enum into their own namespace (`using repository::RepositoryError;`), keeping call-site ergonomics.

## Alternatives considered

- Grow organically again and refactor later — rejected: the refactor cost is known and the end-state is known; repeating the detour buys nothing.
- Shared single `web` module for all domains — current choice; split by aggregate only if a domain's handlers diverge substantially.
- One shared error enum across repositories — considered for later; for now each repository owns its taxonomy (symmetry with legacy, `-Wall` exhaustiveness per handler).

## References

- Legacy coin-app ADR-0013 (web layer decomposition) — the lesson this ADR imports
- `docs/requirements.md`
