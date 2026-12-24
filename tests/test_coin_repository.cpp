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

TEST_CASE("CoinRepository adds coins to the database", "[coin_repository][integration]") {
    auto ctx = test_db::make_context();
    test_db::ScopedCollectionsCleanup   collection_cleanup{ctx};
    test_db::ScopedCatalogCleanup       catalog_cleanup{ctx};
    test_db::ScopedCoinsCleanup         coin_cleanup{ctx};

    ctx.exec("INSERT INTO collections (name, owner) "
             "VALUES ('TEST_Silver', 'TEST_User 2')");
    ctx.exec("INSERT INTO catalog_entries (title, country, primary_metal) "
             "VALUES ('TEST_Maple Leaf 1oz', 'TEST_Canada', 'Silver')");

    const int64_t collection_id = ctx.query_scalar_int(
        "SELECT id FROM collections WHERE name = 'TEST_Silver'");
    const int64_t catalog_id = ctx.query_scalar_int(
        "SELECT id FROM catalog_entries WHERE title = 'TEST_Maple Leaf 1oz'");

    coins::CoinRepository repo{ctx.connection_string};

    SECTION("adds a cataloged coin and list_all resolves it") {
        auto id = repo.add_coin(coins::NewCoin{
            .catalog_entry_id   = catalog_id,
            .collection_id      = collection_id,
            .year               = 2024,
            .grade              = std::string{"MS70"},
            .quantity           = 5,
        });
        REQUIRE(id.has_value());
        CHECK(id.value() > 0);

        auto listed = repo.list_all();
        REQUIRE(listed.has_value());
        auto it = std::ranges::find_if(listed.value(), [&](const coins::Coin& c) {
            return c.id == id.value();
        });
        REQUIRE(it != listed.value().end());
        CHECK(it->title == "TEST_Maple Leaf 1oz");
        REQUIRE(it->collection.has_value());
        CHECK(it->collection.value() == "TEST_Silver");
        CHECK(it->quantity == 5);
    }

    SECTION("adds a free-text coin (title_override)") {
        auto id = repo.add_coin(coins::NewCoin{
            .title_override = std::string{"TEST_Old Taler"},
            .collection_id  = collection_id,
        });
        REQUIRE(id.has_value());

        auto listed = repo.list_all();
        REQUIRE(listed.has_value());
        auto it = std::ranges::find_if(listed.value(), [&](const coins::Coin& c) {
            return c.id == id.value();
        });
        REQUIRE(it != listed.value().end());
        CHECK(it->title == "TEST_Old Taler");
        CHECK(it->quantity == 1);
    }

    SECTION("rejects a coin with neither catalog nor free text") {
        auto r = repo.add_coin(coins::NewCoin{
            .collection_id = collection_id,
        });
        REQUIRE(!r.has_value());
        CHECK(r.error() == repository::RepositoryError::InvalidData);
    }
}