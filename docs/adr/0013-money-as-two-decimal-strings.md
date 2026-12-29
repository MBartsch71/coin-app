# ADR-0013: Money travels as 2-decimal strings at the API boundary

## Status

Accepted — 2026-12-27

## Context

The projection layer maps PostgreSQL `DECIMAL(12,2)` money columns to C++
`double`. Two consequences surfaced during slice 9 (invoice detail):

1. **Presentation collapse.** Crow's JSON writer trims floating-point
   trailing zeros: `38.50` becomes `"38"`. Monetary amounts lose their
   fixed-2-decimal shape (a practitioner's expectation for invoice-style
   display: "38.50 EUR", not "38.5").
2. **Precision risk.** Binary floating point cannot represent common decimal
   prices exactly (19.95 is 19.94999...). Harmless while money is only
   *transported*, genuinely dangerous as soon as **valuation math** sums,
   weighs and rounds money — planned from the first valuation slice (spot
   price x fine weight x count).

Three representations were on the table: keep `double` (transport-typed,
presentation left to clients), minor-unit integers (cents), or 2-decimal
string.

## Decision

**Money is transported as a JSON string formatted to exactly two decimals
at the repository/handler boundary** (e.g. `"38.50"`).

- The database stays `DECIMAL` — exactness at rest is unchanged.
- The repository converts `DECIMAL -> std::string with 2 decimals` when
  materializing read projections (e.g. via `std::format("{:.2f}", ...)` —
  the storage value is authoritative, so formatting reads the exact decimal,
  not a float aproximation).
- Projection structs (Purchase, PurchaseItem, future SpotPrice, Valuation
  projections) carry money as `std::string` for read paths; write paths
  (parse_* functions) convert the incoming JSON **number or string** into
  numeric for passing to `pqxx::params` — form-encoded writes already carry
  strings and need no new handling.
- Computations never happen inside JSON — any slice needing arithmetic
  (valuations) converts the exact-string to an integer of minor units
  (cents) inside the computation domain, never through `double` sums where
  exactness is claimed.

## Consequences

- API consumers see fixed-2-decimal strings everywhere (`"total_paid":
  "94.00"`); the future Mustache UI shows the API values verbatim, ending
  the "38.50 EUR vs 38.5" confusion class at its source.
- Tests pin exact strings (`find("\"38.50\"")`), avoiding serializer-zero
  flakiness like slice 9's `38.00 -> 38` trap.
- Existing projections (Purchase, PurchaseItem) get migrated together with
  the first consumer of the ruling (slice 10, spot prices), not in a big-bang
  refactor — each go projection change is mechanical (double -> string in
  struct + `std::format("{:.2f}")` in repository + updated test pins).
- **Open as of 2026-12-29**: the `Purchase`/`PurchaseItem` read projections
  still transport `double` (slices 7/9 predate this ruling). They migrate to
  fixed-2-decimal strings in the next buyer-touching slice (UI interlude);
  until then the ruling covers projections created from slice 10 onward.
- JSON clients summing values must parse strings — sole accepted cost.

## Alternatives considered

- **Keep `double` in JSON.** Zero migration, but silently wrong for
  valuation math and leaves every display of money to re-derive formatting —
  the exact class of bugs that produced the slice 9 test feedback loop.
- **Minor-unit integers (cents).** Most precise and arithmetic-safe, but
  unintuitive payload shape (`3850` instead of `38.50`), two formats to teach
  the UI (divide by 100 everywhere), and the conversions from/to DECIMAL
  become error-prone in their own right. Overkill for a home-LAN scale app
  whose UI displays but never computes client-side.

## References

- Slice 9 (invoice detail) — shipping/formatting bug trail
- Requirements: valuations / value development (the first math consumer)
- PostgreSQL money columns: catalog/coin/purchase `DECIMAL(12,{2,3,4})`
