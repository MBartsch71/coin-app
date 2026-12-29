#include <catch2/catch_test_macros.hpp>
#include "config/app_config.hpp"
#include "repository_error.hpp"
#include "valuations/snapshot_repository.hpp"
#include "db_helpers.hpp"

TEST_CASE("SnapshotRepository persists and serves snapshot history",
          "[snapshot_repository][integration]")
{

    auto ctx = test_db::make_context();

    // Destruction order: coins/purchases/catalog/collections parents first.
    test_db::ScopedCollectionsCleanup collections_cleanup{ctx};
    test_db::ScopedCatalogCleanup catalog_cleanup{ctx};
    test_db::ScopedPurchasesCleanup purchases_cleanup{ctx};
    test_db::ScopedCoinsCleanup coins_cleanup{ctx};
    test_db::ScopedValuationsCleanup valuations_cleanup{ctx};

    ctx.exec("INSERT INTO collections (name, owner) "
             "VALUES ('TEST_Meltables', 'TEST_User1')");
    const int64_t collection_id = ctx.query_scalar_int(
        "SELECT id FROM collections WHERE name = 'TEST_Meltables'");

    valuations::SnapshotRepository repo{ctx.connection_string};

    SECTION("save then read back, latest first")
    {
        auto written = repo.save_snapshots({
            valuations::Snapshot{
                .collection_id = collection_id, .kind = "melt", .value = "2643.84", .currency = "USD", .source = "computed:melt", .captured_at = ""},
        });
        REQUIRE(written.has_value());
        CHECK(written.value() == 1);

        auto hist = repo.history_for_collection(collection_id);
        REQUIRE(hist.has_value());
        REQUIRE(hist.value().size() == 1);
        CHECK(hist.value()[0].kind == "melt");
        CHECK(hist.value()[0].value.find("2643.84") != std::string::npos);
    }

    SECTION("unknown collection -> NotFound")
    {
        auto r = repo.history_for_collection(9999999);
        REQUIRE(!r.has_value());
        CHECK(r.error() == repository::RepositoryError::NotFound);
    }
}
