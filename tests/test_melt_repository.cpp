#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "config/app_config.hpp"
#include "repository_error.hpp"
#include "valuations/melt_repository.hpp"
#include "db_helpers.hpp"

TEST_CASE("MeltRepository serves coins with melt data and latest spots per metal",
          "[melt_repository][integration]")
{

    auto ctx = test_db::make_context();

    // Destruction order: coins -> items/purchases -> catalog -> collections; spot free.
    test_db::ScopedCollectionsCleanup collections_cleanup{ctx};
    test_db::ScopedCatalogCleanup catalog_cleanup{ctx};
    test_db::ScopedPurchasesCleanup purchases_cleanup{ctx};
    test_db::ScopedCoinsCleanup coins_cleanup{ctx};
    test_db::ScopedSpotPricesCleanup spot_cleanup{ctx};

    ctx.exec("INSERT INTO collections (name, owner) "
             "VALUES ('TEST_Meltables', 'TEST_User1')");
    ctx.exec("INSERT INTO catalog_entries (title, country, primary_metal, fine_weight_g) "
             "VALUES ('TEST_Krügerrand 1oz', 'TEST_South Africa', 'Gold', 31.104)");
    ctx.exec(
        "INSERT INTO coins (catalog_entry_id, collection_id) "
        "SELECT ce.id, col.id FROM catalog_entries ce, collections col "
        "WHERE ce.title = 'TEST_Krügerrand 1oz' AND col.name = 'TEST_Meltables'");
    const int64_t collection_id = ctx.query_scalar_int(
        "SELECT id FROM collections WHERE name = 'TEST_Meltables'");

    // Older and newer Gold sample: DISTINCT ON must pick the newer.
    ctx.exec("INSERT INTO spot_prices (metal, currency, price_per_oz, price_per_g, source, fetched_at) "
             "VALUES ('Gold', 'USD', 2650.000000, 85.000000, 'TEST_manual', '2027-01-01 00:00:00+00')");
    ctx.exec("INSERT INTO spot_prices (metal, currency, price_per_oz, price_per_g, source, fetched_at) "
             "VALUES ('Gold', 'USD', 2700.000000, 86.500000, 'TEST_manual', '2027-02-01 00:00:00+00')");

    valuations::MeltRepository repo{ctx.connection_string};

    SECTION("collection_coins resolves name, title, metal, fine weight")
    {
        auto r = repo.collection_coins(collection_id);
        REQUIRE(r.has_value());
        CHECK(r->first == "TEST_Meltables");
        REQUIRE(r->second.size() == 1);
        CHECK(r->second[0].title == "TEST_Krügerrand 1oz");
        CHECK(r->second[0].metal == "Gold");
        REQUIRE(r->second[0].fine_weight_g.has_value());
        CHECK(r->second[0].fine_weight_g.value() > 31.0);
    }

    SECTION("unknown collection -> NotFound")
    {
        auto r = repo.collection_coins(9999999);
        REQUIRE(!r.has_value());
        CHECK(r.error() == repository::RepositoryError::NotFound);
    }

    SECTION("latest_spot_by_metal keeps the newest sample per metal")
    {
        auto r = repo.latest_spot_by_metal();
        REQUIRE(r.has_value());
        const auto &rows = r.value();
        auto gold = std::find_if(rows.begin(), rows.end(),
                                 [](const auto &p)
                                 { return p.first == "Gold"; });
        REQUIRE(gold != rows.end());
        CHECK(gold->second == Catch::Approx(86.5));
    }
}
