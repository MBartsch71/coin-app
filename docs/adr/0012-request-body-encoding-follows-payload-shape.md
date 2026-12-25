# ADR-0012: Request-body encoding follows the payload's shape

## Status

Accepted — 2026-12-24

## Context

Write endpoints need a body encoding. Until slice 7 every write was a flat
single record (collections, coins) carried as an HTML form body
(`application/x-www-form-urlencoded`). Slice 7 introduced the purchases
endpoint, whose payload is inherently nested: one invoice head plus a list of
1..N line items, each with several fields.

Form encoding cannot express nested or repeated data: a key=value map has no
array notion, so multi-item invoices would require made-up indexing
conventions (`item0.catalog_entry_id`) and a custom re-assembly/validation
parser — hand-rolled JSON, strictly worse.

Meanwhile the write API must stay usable both by the future browser UI and by
machine clients (import scripts, external sync).

## Decision

The body encoding follows the payload's shape:

- **Flat single record** (every field a scalar, one resource per request)
  -> `application/x-www-form-urlencoded`. Examples: `POST /api/collections`,
  `POST /api/coins`. Browsers submit these natively via `<form>` without any
  JavaScript.
- **Nested or repeated data** (a request containing a structure or a list)
  -> `application/json` with `Content-Type: application/json`. Examples:
  `POST /api/purchases`; future bulk catalog imports and valuation snapshots.
- Every handler states its expected encoding; a request with the wrong body
  shape fails its pure parser and returns 400 with a named-message body —
  the same contract-validation pattern as today, regardless of encoding.
- The browser UI adapts to the API, not the reverse: plain `<form>` posts for
  flat endpoints; HTMX/JavaScript submits JSON for the purchases page.

## Consequences

- Parsing stays symmetric and pure at the web layer: `parse_*_form` for
  form-encoded inputs, `parse_*_json` for JSON inputs — both return
  `std::expected<DomainInput, std::string>` and are unit-tested without HTTP.
- The API remains the single canonical write path; the later Mustache/HTMX
  pages call the same endpoints, no duplicated write logic.
- Mixed-format API is intentional and documented here — it is one rule
  (encoding follows shape), not per-endpoint taste.
- Crow's `query_string` covers form bodies; JSON bodies are parsed with
  `crow::json`.

## Alternatives considered

- **All endpoints JSON.** Uniform, but abandons zero-JavaScript forms for the
  many flat writes and forces browser plumbing where the native form
  mechanism is simpler.
- **Form encoding with indexed item fields for purchases.** Avoids a second
  encoding but requires inventing and maintaining a nested-data convention
  inside a flat format; more code, more failure modes, unreadable payloads.
- **One endpoint per item (purchases head, then per-item additions).**
  Flat-encodable, but turns a transactional unit of work (invoice + items +
  materialized coins, one commit) into N requests that can partially fail —
  exactly what the repository transaction exists to prevent.

## References

- Slice 7 (purchases write path, 2026-12)
- ADR-0001 (composition root; pure parser pattern in web_lib)
- ADR-0010 (field contract and error taxonomy: parser errors -> 400)
