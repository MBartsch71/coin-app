#include <catch2/catch_test_macros.hpp>
#include "config/app_config.hpp"
#include "coins/coin_repository.hpp"
#include "db_helpers.hpp"
#include <string>
#include <algorithm>

TEST_CASE("CoinRepository lists coins with resolved names",
          "[coin_repository][integration]") {
        
    auto ctx = test_db::make_context();
    
    // Guards destruct in reverse order: coins -> catalog -> collections.
    test_db::ScopedCollectionsCleanup collections_cleanup{ctx};
    test_db::ScopedCatalogCleanup     catalog_cleanup{ctx};
    test_db::ScopedCoinsCleanup       coins_cleanup{ctx};

    ctx.exec("INSERT INTO collections (name, owner) "
             "VALUES ('TEST_Krugerrands', 'TEST_User1')");
    ctx.exec("INSERT INTO catalog_entries (title, country, primary_metal) "
             "VALUES ('TEST_Krügerrand 1oz', 'TEST_SouthAfrica', 'Gold')");
    ctx.exec(
        "INSERT INTO coins (catalog_entry_id, collection_id, year, grade, quantity) "
        "SELECT ce.id, col.id, 2023, 'MS65', 3 "
        "FROM catalog_entries ce, collections col "
        "WHERE ce.title = 'TEST_Krügerrand 1oz' AND col.name = 'TEST_Krugerrands'"
    );

    coins::CoinRepository repo{ctx.connection_string};
    auto result = repo.list_all();

    REQUIRE(result.has_value());
    const auto& all = result.value();

    auto it = std::ranges::find_if(all, [](const coins::Coin& c) {
        return c.title == "TEST_Krügerrand 1oz";
    });
    REQUIRE(it != all.end());
    REQUIRE(it->collection.has_value());
    CHECK(it->collection.value() == "TEST_Krugerrands");
    REQUIRE(it->year.has_value());
    CHECK(it->year.value() == 2023);
    REQUIRE(it->grade.has_value());
    CHECK(it->grade.value() == "MS65");
    CHECK(it->quantity == 3);

}