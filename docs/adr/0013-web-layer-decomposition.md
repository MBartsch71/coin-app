# ADR-0013: Web layer decomposition — composition-root main, web_lib handlers and form parser

- Status: accepted
- Date: 2026-10-23
- Deciders: Matthias (with Hermes as mentor/reviewer)

## Context

By the end of Phase 3, `main.cpp` had grown to ~260 lines containing six route handlers with real logic inline: form-field parsing (five lambdas in the POST handler), domain→JSON context mapping, mustache rendering, and four near-identical copies of the repository-error→HTTP switch. Two concrete problems followed:

1. **Untestable logic** — form parsing was only reachable through E2E tests (real binary + HTTP + DB). A typo in a field-key string (`ref_Country`) was only caught by an E2E run, the slowest feedback we have.
2. **Drift and duplication** — the error switch drifted between handlers (different 500 messages, one handler silently swallowing errors), and `EnvironmentLoader::load()` was called per request inside every handler.

## Decision

**`main.cpp` is a composition root.** It loads the configuration once, constructs one `CoinRepository`, registers every route as a one-line delegation, and starts the app. It contains no logic.

**All handler logic lives in `src/web/` (CMake target `web_lib`):**

- `coin_handlers.hpp/.cpp` — one free function per route (`list_coins`, `create_coin`, `search_references_json`, `search_references_partial`), each taking `const CoinRepository&`. Shared helpers: `to_response` (error category → HTTP, one place instead of four switches), `coin_to_wvalue` / `match_to_wvalue` (domain → context mapping), `html_response` (charset header).
- `coin_form_parser.hpp/.cpp` — `parse_new_coin_form(query_string) -> std::expected<NewCoinData, std::string>`: all field extraction, numeric parsing guards, and empty→`nullopt` normalization (ADR-0012). Pure function, unit-testable without HTTP or a database (`crow::query_string` constructs from an encoded string).

Handlers stay concrete (no interface/mock ceremony): they are tested against the real test database via the existing integration/E2E pyramid; the parser gets plain unit tests.

## Consequences

### Positive
- Form parsing is unit-testable; field-key typos fail a millisecond unit test instead of an E2E run.
- The error→HTTP mapping exists exactly once; new routes cannot forget a category (plus -Wall exhaustiveness, ADR-0012).
- Config loads once at startup instead of per request; one repository instance is shared by const reference (each method still opens its own pqxx connection — safe under Crow multithreading).
- `main.cpp` (~75 lines) is readable at a glance; adding a route is registration + one handler function.

### Negative / Risks
- One more CMake library and two more files to navigate.
- Handlers taking `const CoinRepository&` are coupled to the concrete repository — accepted: the test pyramid uses the real DB deliberately, and a repository interface would be ceremony without a second implementation.

## Alternatives considered

- Leave handlers as lambdas in `main.cpp`, extract only the parser — rejected: keeps the duplicated error switches and per-request config loads, and the JSON/partial search handlers remain untestable in isolation.
- Full controller/service class hierarchy with dependency-injected interfaces — rejected as ceremony for a single-binary hobby app; free functions with explicit parameters give the same testability.
- Move handlers into `CoinRepository` or a service layer — rejected: HTTP concerns (status codes, mustache contexts, query strings) do not belong below the web layer.

## References

- [ADR-0012](0012-field-contract-and-error-taxonomy.md) — error taxonomy mapped by `to_response`
- [ADR-0011](0011-post-redirect-get.md) — PRG behavior preserved by `create_coin`
- arc42 §5 (building block view), §6.1 (runtime view)
