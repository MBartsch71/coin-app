#ifndef COINAPP_TESTS_DB_HELPERS_HPP
#define COINAPP_TESTS_DB_HELPERS_HPP

#include <pqxx/pqxx>
#include "config/app_config.hpp"
#include <string>

namespace test_db
{

    // Database test environment, derived from the env file the wrapper injects.
    struct Context
    {
        std::string connection_string;

        // Run one SQL statement against the test database (seed/ cleanup mechanics)
        void exec(const std::string &sql) const
        {
            pqxx::connection conn{connection_string};
            pqxx::work tx{conn};
            tx.exec(sql);
            tx.commit();
        }

        // Fixtures contract (ADR-0002): remove TEST_-prefixed test data
        // - collections
        void clean_collections() const
        {
            exec("DELETE FROM collections WHERE name LIKE 'TEST_%'");
        }

        // - catalog entries
        void clean_catalog_entries() const
        {
            exec("DELETE FROM catalog_entries WHERE title LIKE 'TEST_%'");
        }

        // - coins (child of catalog/collections)
        void clean_coins() const
        {
            exec("DELETE FROm coins WHERE id IN("
                 "SELECT c.id FROM coins c "
                 "LEFT JOIN catalog_entries ce ON c.catalog_entry_id = ce.id "
                 "WHERE ce.title LIKE 'TEST_%' OR c.title_override LIKE 'TEST_%')");
        }

        // Run a SELECT that yields one id-sized scalar (seed id lookups)
        auto query_scalar_int(const std::string &sql) const -> int64_t
        {
            pqxx::connection conn{connection_string};
            pqxx::work tx{conn};
            return tx.exec(sql).one_row()[0].as<int64_t>();
        }

        // Invoice-level fixture cleanup (coins/items keyed by TEST_ dealer).
        void clean_purchases() const
        {
            exec("DELETE FROM purchase_items WHERE purchase_id IN "
                 "    (SELECT id FROM purchases WHERE dealer LIKE 'TEST_%')");
            exec("DELETE FROM purchases WHERE dealer LIKE 'TEST_%'");
        }

        // Spot-price fixture cleanup (rows tagged via source)
        void clean_spot_prices() const
        {
            exec("DELETE FROM spot_prices WHERE source LIKE 'TEST_%'");
        }

        // Snapshot rows carry no TEST_ tag of their own: delete via joins on
        // TEST-tagged coins and TEST-named collections
        void clean_valuations() const
        {
            exec("DELETE FROM valuations WHERE coin_id IN("
                 "      SELECT c.id FROM coins c "
                 "      LEFT JOIN catalog_entries ce ON c.catalog_entry_id = ce.id "
                 "      WHERE ce.title LIKE 'TEST_%' OR c.title_override LIKE 'TEST_%')");
            exec("DELETE FROM valuations WHERE collection_id IN ("
                 "      SELECT id FROM collections WHERE name LIKE 'TEST_%')");
        }
    };

    // RAII fixture guard: cleans TEST_-prefixed collections on construction
    //  AND destruction - survives REQUIRE aborts and exceptions
    class ScopedCollectionsCleanup
    {
    public:
        explicit ScopedCollectionsCleanup(const Context &db) : db_{db}
        {
            db_.clean_collections();
        }
        ~ScopedCollectionsCleanup() { db_.clean_collections(); }

        ScopedCollectionsCleanup(const ScopedCollectionsCleanup &) = delete;
        ScopedCollectionsCleanup &operator=(const ScopedCollectionsCleanup &) = delete;

    private:
        const Context &db_;
    };

    // Cleans TEST_prefixed catalog entries on destruction
    class ScopedCatalogCleanup
    {
    public:
        explicit ScopedCatalogCleanup(const Context &db) : db_{db}
        {
            db_.clean_catalog_entries();
        }
        ~ScopedCatalogCleanup() { db_.clean_catalog_entries(); }

        ScopedCatalogCleanup(const ScopedCatalogCleanup &) = delete;
        ScopedCatalogCleanup &operator=(const ScopedCatalogCleanup &) = delete;

    private:
        const Context &db_;
    };

    // Cleans TEST_prefixed coins on destruction
    class ScopedCoinsCleanup
    {
    public:
        explicit ScopedCoinsCleanup(const Context &db) : db_{db}
        {
            db_.clean_coins();
        }
        ~ScopedCoinsCleanup() { db_.clean_coins(); }

        ScopedCoinsCleanup(const ScopedCoinsCleanup &) = delete;
        ScopedCoinsCleanup &operator=(const ScopedCoinsCleanup &) = delete;

    private:
        const Context &db_;
    };

    // Cleans TEST_-dealer invoices and their line items on destruction.
    class ScopedPurchasesCleanup
    {
    public:
        explicit ScopedPurchasesCleanup(const Context &db) : db_{db}
        {
            db_.clean_purchases();
        }
        ~ScopedPurchasesCleanup() { db_.clean_purchases(); }

        ScopedPurchasesCleanup(const ScopedPurchasesCleanup &) = delete;
        ScopedPurchasesCleanup &operator=(const ScopedPurchasesCleanup &) = delete;

    private:
        const Context &db_;
    };

    // Cleans TEST_-sourced spot prices on destruction
    class ScopedSpotPricesCleanup
    {
    public:
        explicit ScopedSpotPricesCleanup(const Context &db) : db_{db}
        {
            db_.clean_spot_prices();
        }
        ~ScopedSpotPricesCleanup() { db_.clean_spot_prices(); }

        ScopedSpotPricesCleanup(const ScopedSpotPricesCleanup &) = delete;
        ScopedSpotPricesCleanup &operator=(const ScopedSpotPricesCleanup &) = delete;

    private:
        const Context &db_;
    };

    inline auto make_context() -> Context
    {
        auto config = config::EnvironmentLoader::load();
        return Context{.connection_string = static_cast<std::string>(config)};
    }

    // Cleans TEST_-scoped valuation snapshot rows on destruction
    class ScopedValuationsCleanup
    {
    public:
        explicit ScopedValuationsCleanup(const Context &db) : db_{db}
        {
            db_.clean_valuations();
        }
        ~ScopedValuationsCleanup() { db_.clean_valuations(); }

        ScopedValuationsCleanup(const ScopedValuationsCleanup &) = delete;
        ScopedValuationsCleanup &operator=(const ScopedValuationsCleanup &) = delete;

    private:
        const Context &db_;
    };

} // namespace test_db

#endif // COINAPP_TESTS_DB_HELPERS_HPP