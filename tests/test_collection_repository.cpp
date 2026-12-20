#include <catch2/catch_test_macros.hpp>
#include "config/app_config.hpp"
#include "collections/collection_repository.hpp"
#include "db_helpers.hpp"
#include <string>
#include <algorithm>

TEST_CASE("CollectionRepository lists collections from the database", "[collection_repository][integration]") {
    
    auto ctx = test_db::make_context();
    
    ctx.exec("DELETE FROM collections WHERE name LIKE 'TEST_%'");
    ctx.exec("INSERT INTO collections (name, owner) "
             "VALUES ('TEST_Gold', 'TEST_User1')");

    collections::CollectionRepository repo{ctx.connection_string};
    auto result = repo.list_all();

    REQUIRE(result.has_value());
    const auto& all = result.value();

    auto it = std::ranges::find_if(all, [](const collections::Collection& c) {
        return c.name == "TEST_Gold";
    });

    REQUIRE(it != all.end());
    CHECK(it->name == "TEST_Gold");
    CHECK(it->owner == "TEST_User1");

    ctx.exec("DELETE FROM collections WHERE name LIKE 'TEST_%'");

}