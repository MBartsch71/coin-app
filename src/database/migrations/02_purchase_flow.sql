-- Slice 7: purchases as invoice + line-item structure; coins materialize per unit.
--
-- Rulings (2026-12-23):
--   - one row per physical coin          -> coins.quantity dies
--   - shipping fees live at invoice level only
--   - line totals stored as facts        -> purchase_items.line_total
--   - a coin may exist without a purchase (inheritance, gift)
--     -> coins.purchase_item_id nullable
--   - collection assignment happens later -> coins.collection_id nullable
-- purchase_items: from coin-join row to standalone invoice line
ALTER TABLE purchase_items DROP CONSTRAINT purchase_items_pkey;
ALTER TABLE purchase_items DROP COLUMN coin_id;
ALTER TABLE purchase_items
ADD COLUMN id SERIAL PRIMARY KEY;
ALTER TABLE purchase_items
ADD COLUMN catalog_entry_id INTEGER REFERENCES catalog_entries(id);
ALTER TABLE purchase_items
ADD COLUMN title_override TEXT;
ALTER TABLE purchase_items
    RENAME COLUMN price TO unit_price;
ALTER TABLE purchase_items
ADD COLUMN line_total DECIMAL(12, 2) NOT NULL DEFAULT 0;
ALTER TABLE purchase_items
ALTER COLUMN line_total DROP DEFAULT;
-- coins: per-unit rows; nullable provenance links
ALTER TABLE coins DROP COLUMN quantity;
ALTER TABLE coins
ADD COLUMN purchase_item_id INTEGER REFERENCES purchase_items(id);
ALTER TABLE coins
ALTER COLUMN collection_id DROP NOT NULL;