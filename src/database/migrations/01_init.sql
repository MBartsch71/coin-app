-- ======================================================================================
-- coin-app - schema 01_init.sql
-- Domain: catalog (what a coin IS) / collection (what you OWN)
--         ( purchases (how you got it) / valuation (what it's worth)
-- ======================================================================================
-- 1. Create the ENUM for categorization
CREATE TYPE metal_type as ENUM (
    'Gold',
    'Silver',
    'Copper',
    'Platinum',
    'Palladium',
    'Other'
);
CREATE TYPE grade_authority AS ENUM ('self', 'NGC', 'PCGS', 'ANACS', 'ICG', 'Other');
CREATE TYPE valuation_kind AS ENUM ('spot', 'market', 'manual');
-- 2. Collections (ownership grouping e.g. "Father", "Son" ) ------------
CREATE TABLE collections (
    id SERIAL PRIMARY KEY,
    name TEXT NOT NULL,
    owner TEXT NOT NULL,
    notes TEXT,
    created_at TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    UNIQUE (owner, name)
);
-- 3. Storage locations --------------------------------------------------------------
CREATE TABLE storage_locations (
    id SERIAL PRIMARY KEY,
    name TEXT NOT NULL UNIQUE,
    description TEXT,
    created_at TIMESTAMPTZ NOT NULL DEFAULT NOW()
);
-- 4. Catalog entries (the coin TYPE - reference data) -------------------------------
--      Ideally synced from external APIs; user edits win (user_modified)
CREATE TABLE catalog_entries (
    id SERIAL PRIMARY KEY,
    title TEXT NOT NULL,
    country TEXT,
    denomination TEXT,
    denomination_currency CHAR(3),
    primary_metal metal_type,
    fineness DECIMAL(6, 4),
    gross_weight_g DECIMAL(12, 3),
    -- e.g. 0.999
    fine_weight_g DECIMAL(12, 3),
    -- e.g. 0.999
    diameter_mm DECIMAL(10, 2),
    mintage INTEGER,
    mint TEXT,
    -- external identifiers
    numista_id TEXT,
    goldde_slug TEXT,
    jaeger_nr TEXT,
    oscar_id TEXT,
    data_source TEXT,
    user_modified BOOLEAN NOT NULL DEFAULT FALSE,
    last_synced_at TIMESTAMPTZ,
    created_at TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    updated_at TIMESTAMPTZ NOT NULL DEFAULT NOW()
);
CREATE INDEX idx_catalog_entries_title ON catalog_entries(title);
-- 5. Coins (the physical items you own) ----------------------------------------------
CREATE TABLE coins (
    id SERIAL PRIMARY KEY,
    catalog_entry_id INTEGER REFERENCES catalog_entries(id),
    title_override TEXT,
    collection_id INTEGER NOT NULL REFERENCES collections(id),
    storage_location_id INT REFERENCES storage_locations(id),
    year INTEGER,
    mint_mark TEXT,
    grade TEXT,
    grade_authority grade_authority NOT NULL DEFAULT 'self',
    cert_number TEXT,
    quantity INTEGER NOT NULL DEFAULT 1 CHECK (quantity > 0),
    acquisition_date DATE,
    notes TEXT,
    created_at TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    updated_at TIMESTAMPTZ NOT NULL DEFAULT NOW()
);
CREATE INDEX idx_coins_catalog ON coins(catalog_entry_id);
CREATE INDEX idx_coins_collection ON coins(collection_id);
-- 6. Purchases (one event, 1..n items) -------------------------------------------
CREATE TABLE purchases (
    id SERIAL PRIMARY KEY,
    dealer TEXT,
    purchase_date DATE NOT NULL,
    total_price DECIMAL(12, 2) NOT NULL,
    currency CHAR(3),
    shipping_fees DECIMAL(12, 2) NOT NULL DEFAULT 0,
    invoice_number TEXT,
    invoice_file TEXT,
    -- FX rate to base currency at purchase date (filled from exchange rates)
    fx_rate_to_base DECIMAL(18, 8),
    notes TEXT,
    created_at TIMESTAMPTZ NOT NULL DEFAULT NOW()
);
CREATE TABLE purchase_items (
    purchase_id INTEGER NOT NULL REFERENCES purchases(id) ON DELETE CASCADE,
    coin_id INTEGER NOT NULL REFERENCES coins(id),
    quantity INTEGER NOT NULL DEFAULT 1 CHECK (quantity > 0),
    price DECIMAL(12, 2) NOT NULL,
    PRIMARY KEY (purchase_id, coin_id)
);
CREATE UNIQUE INDEX uq_purchase_items_coin ON purchase_items(coin_id);
-- 7. Tags ----------------------------------------------------------------
CREATE TABLE tags (
    id SERIAL PRIMARY KEY,
    name TEXT NOT NULL UNIQUE
);
CREATE TABLE coin_tags (
    coin_id INTEGER NOT NULL REFERENCES coins(id) ON DELETE CASCADE,
    tag_id INTEGER NOT NULL REFERENCES tags(id) ON DELETE CASCADE,
    PRIMARY KEY (coin_id, tag_id)
);
-- 8. Market data (fetched + cahced) ---------------------------------------
CREATE TABLE spot_prices (
    id SERIAL PRIMARY KEY,
    metal metal_type NOT NULL,
    currency CHAR(3) NOT NULL,
    price_per_oz DECIMAL(14, 4) NOT NULL,
    price_per_g DECIMAL(14, 6) NOT NULL,
    source TEXT NOT NULL,
    fetched_at TIMESTAMPTZ NOT NULL DEFAULT NOW()
);
CREATE INDEX idx_spot_latest ON spot_prices(metal, currency, fetched_at DESC);
CREATE TABLE exchange_rates (
    id SERIAL PRIMARY KEY,
    base_ccy CHAR(3) NOT NULL,
    quote_ccy CHAR(3) NOT NULL,
    rate DECIMAL(18, 8) NOT NULL,
    rate_date DATE NOT NULL,
    source TEXT NOT NULL,
    fetched_at TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    UNIQUE (base_ccy, quote_ccy, rate_date)
);
-- 9. Valuations (time series: per coin AND per collection) ------------------------------
CREATE TABLE valuations (
    id SERIAL PRIMARY KEY,
    coin_id INTEGER REFERENCES coins(id) ON DELETE CASCADE,
    collection_id INTEGER REFERENCES collections(id) ON DELETE CASCADE,
    kind valuation_kind NOT NULL,
    value DECIMAL(14, 2) NOT NULL,
    currency CHAR(3) NOT NULL,
    source TEXT,
    captured_at TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    -- exactly one of the two scopes must be set
    CHECK (
        (
            coin_id IS NOT NULL
            AND collection_id IS NULL
        )
        OR (
            coin_id IS NULL
            AND collection_id IS NOT NULL
        )
    )
);
CREATE INDEX idx_valuations_coins ON valuations(coin_id, captured_at DESC);
CREATE INDEX idx_valuations_collection ON valuations(collection_id, captured_at DESC);
-- 10. Photos (files on disk, paths in DB) -------------------------------------------------
CREATE TABLE coin_photos (
    id SERIAL PRIMARY KEY,
    coin_id INTEGER NOT NULL REFERENCES coins(id) ON DELETE CASCADE,
    file_path TEXT NOT NULL,
    caption TEXT,
    sort_order INTEGER NOT NULL DEFAULT 0
);