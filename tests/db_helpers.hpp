#ifndef COINAPP_TESTS_DB_HELPERS_HPP
#define COINAPP_TESTS_DB_HELPERS_HPP

#include <pqxx/pqxx>
#include "config/app_config.hpp"
#include <string>

namespace test_db {

    // Database test environment, derived from the env file the wrapper injects.
    struct Context {
        std::string connection_string;

        // Run one SQL statement against the test database (seed/ cleanup mechanics)
        void exec(const std::string& sql) const {
            pqxx::connection conn{connection_string};
            pqxx::work tx{conn};
            tx.exec(sql);
            tx.commit();
        }

        // Fixture contract (ADR-0002): remove TEST_-prefixed collections 
        void clean_collections() const {
            exec("DELETE FROM collections WHERE name LIKE 'TEST_%'");
        }

        // Fixture contract (ADR-0002): remove TEST_-prefixed catalog entries
        void clean_catalog_entries() const {
            exec("DELETE FROM catalog_entries WHERE title LIKE 'TEST_%'");
        }
        
    };

    //RAII fixture guard: cleans TEST_-prefixed collections on construction
    // AND destruction - survives REQUIRE aborts and exceptions
    class ScopedCollectionsCleanup {
        public:
            explicit ScopedCollectionsCleanup(const Context& db) : db_{db} {
                db_.clean_collections();
            }
            ~ScopedCollectionsCleanup() { db_.clean_collections(); }

            ScopedCollectionsCleanup(const ScopedCollectionsCleanup&) = delete;
            ScopedCollectionsCleanup& operator=(const ScopedCollectionsCleanup&) = delete;

        private:
            const Context& db_;
    };

    // Cleans TEST_prefixed catalog entries on destruction
    class ScopedCatalogCleanup {
        public:
            explicit ScopedCatalogCleanup(const Context& db) : db_{db} {
                db_.clean_catalog_entries();
            }
            ~ScopedCatalogCleanup() { db_.clean_catalog_entries(); }

            ScopedCatalogCleanup(const ScopedCatalogCleanup&) = delete;
            ScopedCatalogCleanup& operator=(const ScopedCatalogCleanup&) = delete;

        private:
            const Context& db_;
    };

    inline auto make_context() -> Context {
        auto config = config::EnvironmentLoader::load();
        return Context{ .connection_string = static_cast<std::string>(config) };
    }
} // namespace test_db

#endif // COINAPP_TESTS_DB_HELPERS_HPP