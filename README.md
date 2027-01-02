# coin-app

Personal coin collection manager — catalog data, owned coins, purchases,
value development with snapshots, self-hosted. Single C++26 binary
(Crow + Mustache + libpqxx), PostgreSQL in podman containers, outside-in TDD.

> Rewrite of the legacy coin-app. The legacy project's history lives on the
> `archive` branch; its ADR trail is partially ported (see `docs/adr/README.md`).

## Principles

- **Data sovereignty** — app and data live on my own machines; no cloud required.
- **Composition root** — `main.cpp` wires only; handlers are free functions in
  `web_lib`; one repository per aggregate owns all SQL (ADR-0001).
- **Outside-in TDD** — every feature starts with a failing E2E test
  (real binary + HTTP against a disposable test database); commit only on green.
- **Exact money at the boundary** — monetary values travel as fixed-decimal
  JSON strings (ADR-0013).

## Layout

```
src/
  config/         env-driven configuration (config_lib)
  collections/    collections aggregate (collection_lib)
  catalog/        catalog entries aggregate (catalog_lib)
  coins/          owned coins aggregate (coin_lib)
  purchases/      invoices + line items aggregate (purchase_lib)
  spot_prices/    metal spot samples aggregate (spot_price_lib)
  valuations/     melt valuation + snapshots (valuation_lib)
  web/
    handlers/     JSON API handlers, one file family per aggregate
    json/         pure parsers + shared JSON accessors
    support/      shared HTTP mapping (error_mapping.hpp)
    pages/        HTML page handlers (Mustache renderers)
    api_routes.cpp  one verb: register the JSON API (R7)
  ui/templates/   Mustache templates (absolute dir via CMake, ADR-0014)
  database/migrations/   numbered SQL migrations — schema source of truth
  main.cpp        composition root: configure / assemble / build / serve
tests/
  unit/           pure parser/domain tests (no DB)
  integration/    repository tests vs. test DB
  e2e/            end-to-end: real binary + cpr HTTP, per-aggregate files
  helpers/        db_helpers.hpp (test_db::Context, RAII guards, DomainCleanup),
                  e2e_helpers.hpp (e2e::Context, AppProcess)
  run_with_env.sh   env wrapper for test suites
docs/
  requirements.md   living requirements
  adr/              architecture decision records (+ README mapping to legacy)
config/
  .env.dev / .env.test / .env.prod   (gitignored)
```

## Environments

| Env  | DB port | DB                 | App port | Purpose            |
|------|---------|--------------------|----------|--------------------|
| dev  | 5432    | coin_catalog_dev   | 9000     | development        |
| test | 5433    | coin_catalog_test  | 9001     | disposable, suites |
| prod | 5434    | coin_catalog_prod  | 9080     | real collection    |

Postgres runs as three rootless podman containers via systemd quadlets
(`~/.config/containers/systemd/`). Test data uses the `TEST_` prefix,
strictly uppercase (ADR-0002).

## Building

```
cmake -B build
cmake --build build
```

## Testing

```
ctest --test-dir build --output-on-failure
```

Suites: `unit` (pure parsers + domain functions, no DB), `integration`
(repositories vs. test DB), and `e2e` (subprocess binary via cpr).
The DB-facing suites wrap themselves with `tests/run_with_env.sh`
sourcing `config/.env.test`.

## Database migrations

Migrations are numbered SQL files in `src/database/migrations/`; apply them
in order against each disposable environment via the containers:

```
podman cp src/database/migrations/0N_name.sql coin-postgres-test:/tmp/
```

```
podman exec coin-postgres-test psql -U coinapp -d coin_catalog_test -f /tmp/0N_name.sql
```

(Prod is upgraded manually against `coin-postgres-prod` the same way —
never from a test cycle.)

## API (current surface)

- `GET  /health`
- `GET  /api/collections`                         — list
- `POST /api/collections`                         — create (201/400/409)
- `GET  /api/catalog`                             — list catalog entries
- `GET  /api/coins`                               — list (catalog/collection resolved)
- `POST /api/coins`                               — create coin (XOR identity)
- `GET  /api/purchases`                           — list with rollup
- `POST /api/purchases`                           — invoice intake, per-unit coin materialization
- `GET  /api/purchases/{id}`                      — detail with item lines
- `GET  /api/spot_prices`                         — metal samples
- `POST /api/spot_prices`                         — manual sample entry
- `GET  /api/valuations/collections/{id}`         — melt computation, live
- `POST /api/valuations/snapshots`                — compute + persist all collections
- `GET  /api/valuations/history/collections/{id}` — snapshot timeline

## Pages (HTML, current surface)

- `GET  /collections`   — collections overview
- `GET  /coins`         — coins with resolved catalog title + collection
- `GET  /purchases`     — invoices with rollup totals

Server-side Mustache (ADR-0014); templates in `src/ui/templates/`.

See `docs/requirements.md` for the domain roadmap.

## License

Personal project — no license granted.
