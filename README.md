# coin-app

Personal coin collection manager — catalog data, owned coins, purchases, and
value development, self-hosted. Single C++26 binary (Crow + Mustache +
libpqxx), PostgreSQL in podman containers, outside-in TDD.

> Rewrite of the legacy coin-app. The legacy project's history lives on the
> `archive` branch; its ADR trail is partially ported (see `docs/adr/README.md`).

## Principles

- **Data sovereignty** — app and data live on my own machines; no cloud required.
- **Composition root** — `main.cpp` wires only; handlers are free functions in
  `web_lib`; one repository per aggregate owns all SQL (ADR-0001).
- **Outside-in TDD** — every feature starts with a failing E2E test
  (real binary + HTTP against a disposable test database); commit only on green.

## Layout

```
src/
  config/      env-driven configuration (config_lib)
  collections/ collections aggregate (collection_lib)
  catalog/     catalog entries aggregate (catalog_lib)
  web/         HTTP handlers, free functions (web_lib)
  database/migrations/   numbered SQL migrations — schema source of truth
  main.cpp     composition root
tests/
  e2e_tests.cpp            real binary + cpr HTTP, disposable DB
  test_*_repository.cpp    integration vs. real test DB
  db_helpers.hpp           test_db::Context + RAII cleanup guards (ADR-0002)
  e2e_helpers.hpp          e2e::Context + AppProcess
  run_with_env.sh          env wrapper for tests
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

Suites: `integration` (repository vs. test DB) and `e2e` (subprocess binary).
Both wrap themselves with `tests/run_with_env.sh` sourcing `config/.env.test`.

## Database reset (dev/test only)

```
scripts/db_reset.sh dev
scripts/db_reset.sh test
```

Drops the schema and reapplies all migrations. The script cannot target prod
by construction.

## API (current surface)

- `GET  /health`
- `GET  /api/collections` — list collections
- `POST /api/collections` — create (201 / 400 / 409 on duplicate)
- `GET  /api/catalog` — list catalog entries (projection)

See `docs/requirements.md` for the domain roadmap (coins, purchases,
valuation, external price/catalog sync).

## License

Personal project — no license granted.
