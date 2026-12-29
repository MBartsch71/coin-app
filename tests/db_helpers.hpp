#ifndef COINAPP_TESTS_DB_HELPERS_HPP
#define COINAPP_TESTS_DB_HELPERS_HPP

#include <pqxx/pqxx>
#include "config/app_config.hpp"
#include <string>

namespace test_db
{

    // Database test environment, derived from the env file the wrapper injects.
    class Context
    {
    public:
        const std::string connection_string;

        explicit Context(std::string conn_str) : connection_string{std::move(conn_str)} {}

        // Generic SQL escape hatch (DROP/ INSERT/ SELECT in fixtures)
        void exec(const std::string &sql) const
        {
            pqxx::connection conn{connection_string};
            pqxx::work tx{conn};
            tx.exec(sql);
            tx.commit();
        }

        // Run a SELECT that yields one id-sized scalar (seed id lookups)
        auto query_scalar_int(const std::string &sql) const -> int64_t
        {
            pqxx::connection conn{connection_string};
            pqxx::work tx{conn};
            return tx.exec(sql).one_row()[0].as<int64_t>();
        }

        void clean_collections() const
        {
            exec("DELETE FROM collections WHERE name LIKE 'TEST_%'");
        }

        void clean_catalog_entries() const
        {
            exec("DELETE FROM catalog_entries WHERE title LIKE 'TEST_%'");
        }

        void clean_coins() const
        {
            exec("DELETE FROm coins WHERE id IN("
                 "SELECT c.id FROM coins c "
                 "LEFT JOIN catalog_entries ce ON c.catalog_entry_id = ce.id "
                 "WHERE ce.title LIKE 'TEST_%' OR c.title_override LIKE 'TEST_%')");
        }

        void clean_purchases() const
        {
            exec("DELETE FROM purchase_items WHERE purchase_id IN "
                 "    (SELECT id FROM purchases WHERE dealer LIKE 'TEST_%')");
            exec("DELETE FROM purchases WHERE dealer LIKE 'TEST_%'");
        }

        void clean_spot_prices() const
        {
            exec("DELETE FROM spot_prices WHERE source LIKE 'TEST_%'");
        }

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

    inline auto make_context() -> Context
    {
        return Context{static_cast<std::string>(config::EnvironmentLoader::load())};
    }

    // --- scoped cleanup guards (ADR-0002: clean before and after) ---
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

    // Housekeeping bundle: all domain cleanups in FK-safe order, once.
    //
    // Members construct in declaration order, destruct in reverse:
    //   valuations -> spot_prices -> coins -> purchase_items/purchases
    //   -> catalog_entries -> collections
    // That ordering (children before parents) is the schema contract;
    // it lives here exactly once, not as comments at ~16 test sites.
    class DomainCleanup
    {
    public:
        explicit DomainCleanup(const Context &db)
            : collections_{db}, catalog_{db}, purchases_{db},
              coins_{db}, spot_{db}, valuations_{db} {}

        DomainCleanup(const DomainCleanup &) = delete;
        DomainCleanup &operator=(const DomainCleanup &) = delete;

    private:
        ScopedCollectionsCleanup collections_;
        ScopedCatalogCleanup catalog_;
        ScopedPurchasesCleanup purchases_;
        ScopedCoinsCleanup coins_;
        ScopedSpotPricesCleanup spot_;
        ScopedValuationsCleanup valuations_;
    };

} // namespace test_db

#endif // COINAPP_TESTS_DB_HELPERS_HPP