#include <catch2/catch_test_macros.hpp>
#include "config/app_config.hpp"
#include "collections/collection_repository.hpp"
#include <pqxx/pqxx>
#include <string>
#include <algorithm>

TEST_CASE("CollectionRepository lists collections from the database", "[collection_repository][integration]") {
    
    auto config = config::EnvironmentLoader::load();
    std::string conn_str = static_cast<std::string>(config);
    
    {
        pqxx::connection conn{conn_str};
        pqxx::work tx{conn};
        tx.exec("DELETE FROM collections WHERE name LIKE 'TEST_%'");
        tx.exec("INSERT INTO collections (name, owner) "
                "VALUES ('TEST_Gold', 'TEST_Matthias')");
        tx.commit();
    }   

    collections::CollectionRepository repo{conn_str};
    auto result = repo.list_all();

    REQUIRE(result.has_value());
    const auto& all = result.value();

    auto it = std::ranges::find_if(all, [](const collections::Collection& c) {
        return c.name == "TEST_Gold";
    });

    REQUIRE(it != all.end());
    CHECK(it->owner == "TEST_Matthias");

    {
        pqxx::connection conn{conn_str};
        pqxx::work tx{conn};
        tx.exec("DELETE FROM collections WHERE name LIKE 'TEST_%'");
        tx.commit();
    }

}