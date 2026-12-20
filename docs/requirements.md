# CoinApp — Features and Requirements

> Living requirements document. Status: actively maintained.
> Last update: 2026-12-19 (clarifications from design sessions merged).
> Schema source of truth: `src/database/migrations/`.

## Purpose

An app to maintain my coin collection: the coins themselves, the purchase
process, and the value development over time — enriched by external coin
data and price services.

**Data sovereignty (architecture driver):** even though gold.de /
edelmetalle.de offers many of these features, the app and all data live in
my own environment. Data stays with me, not in a cloud system; I keep full
freedom to adjust and modify the data and the software.

## Domain entities

### Coin type (catalog entry)
Reference data — ideally pulled from an external API, **overridable by the
user** (user edits win; sync never overwrites `user_modified` rows).

- title
- country
- year
- denomination / face value
- currency of denomination
- metal(s)
- fineness
- gross weight
- fine weight (= pure metal content: fineness × gross weight)
- diameter
- mintage
- mint
- external identifiers: Numista ID, GOLD.DE slug, Jaeger number ("J.456"),
  OSCAR ID (Swiss National Museum archive)

### My coin (collection item)
- link to catalog entry **or free text** (uncataloged coins supported)
- collection (ownership grouping — see below)
- year
- mint mark
- grade (self-assessed or certified)
- certification authority + cert number (NGC / PCGS / ANACS / ICG / other)
- storage location
- acquisition date
- notes
- photos

### Collections
Ownership grouping. Example: some coins belong to my son, some to me.
- collection name
- owner
- items

A coin belongs to exactly **one** collection — no many-to-many intertwining.
Collections are evaluated with the same valuation rules as single coins
(aggregate of their items).

### Purchase
One purchase event holds one or many coins; every coin in the collection
belongs to exactly one purchase.
- dealer
- date
- total price
- currency (**multi-currency required** — purchases happen in different
  countries: CHF, EUR, USD, ...)
- shipping fees
- invoice number
- invoice document as PDF or scan
- items (1..n): amount, per-line price
- FX rate to base currency at purchase date (frozen on the purchase —
  see Decisions)

### Valuation
- current market value per coin
  - metal spot value (computed: fine weight × current spot price)
  - collector/market value from external sources, if found
  - manual estimate (user-entered)
- value snapshots (time series)
  - every coin
  - whole collection(s)
- spot prices
  - for every metal (gold / silver / copper / platinum / palladium / other)
  - per ounce **and** per gram (both stored — sources deliver per-ounce;
    storing grams explicitly avoids re-division drift between sources)
  - currency
  - source + fetch timestamp

## Decisions (ruled)

### D1 — Coin identity granularity
One catalog entry per **type**; the year lives on my coin item.
Example: catalog entry "Krügerrand 1 oz silver", my coin: year 2026.

### D2 — Purchase
- One purchase has one or many items (join table purchase → coins).
- Each coin belongs to exactly one purchase (enforced by unique constraint).
- Multi-currency purchases supported.
- FX rates from a public API with historical rates
  (**frankfurter.app** — ECB rates, free, no key, historical dates).
  The rate used is **frozen onto the purchase** at entry time, so valuation
  history never changes retroactively when rates are refetched.

### D3 — Value development
- Spot value: automatic (fine weight × spot price).
- Market value: from external sources where available (GOLD.DE dealer
  purchase prices, others).
- Valuation kinds: `spot` | `market` | `manual`.
- Valuations are stored as time series for coins **and** collections
  (scope = exactly one of the two, enforced by CHECK constraint).

### D4 — External APIs (priority order)
1. **Metal spot prices** — free international API (e.g. gold-api.com /
   metals.dev) + optionally one with Swiss prices; needed for automatic
   spot valuation.
2. **GOLD.DE** — internal API with my credentials (accepted risk: private
   API, personal use). Source for dealer purchase prices ("Ankaufspreise")
   and catalog slugs.
3. **Numista REST API** — official API, catalog details (types, metals,
   weights, mintage, images).
4. **OSCAR** (oscar.nationalmuseum.ch) — Swiss National Museum coin
   archive, open REST API (JSON-LD); historical Swiss coinage, catalog
   enrichment for Swiss collectibles.
5. Cert verification (NGC/PCGS) — only if graded coins become relevant.

Design consequence: coins/valuations carry a `source` reference and
per-source external identifiers, so new providers slot in without schema
changes.

### D5 — Environments
Three environments, as quadlet podman containers + systemd user services:
- **DEV** (:5432 / app :9000)
- **TEST** (:5433 / app :9001) — disposable; test suites wipe and reseed
- **PROD** (:5434 / app :9080) — real collection; test-gated deployment

Schema is applied per environment from numbered migration files; dev/test
can be reset (drop schema + reapply), prod never.

### D6 — Files (photos, invoice scans)
Stored **on disk** in a reserved app folder (`COINAPP_FILES_DIR` env,
e.g. `~/apps/coin-app/files`); the database holds relative paths only.
Backed up alongside the database dumps.

### D7 — Catalog sync vs. user edits
Catalog entries may be filled from external APIs, but user edits always
win: a `user_modified` flag protects edited rows from sync overwrites.

## Development process

- Outside-in TDD (failing E2E first — real binary + HTTP + disposable test
  DB — then integration at the repository boundary, then unit tests);
  commit only on green. See ADRs in `docs/adr/`.
- Architecture: composition-root `main.cpp`, web handlers as free functions
  in `web_lib`, one repository per aggregate owning all SQL (ADR-0001).
- Test data contract: `TEST_` prefix, strictly uppercase (ADR-0002).
