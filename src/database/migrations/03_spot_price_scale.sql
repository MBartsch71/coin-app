-- Slice 10: unify spot price scale - both columns DECIMAL(14,6)
-- Widening only (14,4 -> 14,6): ecisting values gain trailing zeros, no los
-- Alongside ADR-0013: boundary formatting uses one rule for spot prices ({:.6f})
ALTER TABLE spot_prices
ALTER COLUMN price_per_oz TYPE DECIMAL(14, 6);