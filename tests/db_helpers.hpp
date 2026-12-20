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
    };

    inline auto make_context() -> Context {
        auto config = config::EnvironmentLoader::load();
        return Context{ .connection_string = static_cast<std::string>(config) };
    }
} // namespace test_db

#endif // COINAPP_TESTS_DB_HELPERS_HPP