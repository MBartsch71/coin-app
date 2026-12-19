-- coin-app - full schema reset (dev/test only)!
-- Drops all tables, views and types of the public schema.

DROP SCHEMA public CASCADE;
CREATE SCHEMA public;

GRANT ALL ON SCHEMA public to coinapp;
GRANT ALL ON SCHEMA public to public;