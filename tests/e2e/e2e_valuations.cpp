#include <catch2/catch_test_macros.hpp>
#include <cpr/cpr.h>
#include <format>
#include "helpers/e2e_helpers.hpp"

TEST_CASE("e2E: api computes the melt valuation of a collection", "[e2e]") {
    auto ctx = e2e::make_context();

    test_db::DomainCleanup housekeeping{ctx.db};

    // One cataloged Gold coin, fine weight 31.1035 g (= 1 oz Krügerrand)
    // one coin in the TEST_silber collection
    ctx.db.exec("INSERT INTO collections (name, owner) "
                "VALUES ('TEST_Meltables', 'TEST_user1')");
    ctx.db.exec("INSERT INTO catalog_entries (title, country, primary_metal, fine_weight_g) "
                "VALUES ('TEST_Krügerrand 1oz', 'TEST_South Africa', 'Gold', 31.104)");
    ctx.db.exec("INSERT INTO coins (catalog_entry_id, collection_id) "
                "SELECT ce.id, col.id FROM catalog_entries ce, collections col "
                "WHERE ce.title = 'TEST_Krügerrand 1oz' AND col.name = 'TEST_Meltables'");
    const int64_t collection_id =
        ctx.db.query_scalar_int("SELECT id FROM collections WHERE name = 'TEST_Meltables'");

    // Latest GOld spot: 85.00 USD/g -> melt = 31.104 * 85 = 2643.84 USD
    ctx.db.exec("INSERT INTO spot_prices (metal, currency, price_per_oz, price_per_g, source) "
                "VALUES ('Gold', 'USD', 2650.000000, 85.000000, 'TEST_manual')");

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    auto response = cpr::Get(
        cpr::Url{ctx.base_url + "/api/valuations/collections/" + std::to_string(collection_id)});
    CHECK(response.status_code == 200);
    CHECK(response.text.find("TEST_Meltables") != std::string::npos);
    CHECK(response.text.find("\"melt_total\":\"2643.84\"") != std::string::npos);
    CHECK(response.text.find("\"coin_count\":1") != std::string::npos);
}

TEST_CASE("E2E: melt snapshots are computed, persisted, and readable as history", "[e2e]") {
    auto ctx = e2e::make_context();

    test_db::DomainCleanup housekeeping{ctx.db};

    ctx.db.exec("INSERT INTO collections (name, owner) "
                "VALUES ('TEST_Meltables', 'TEST_User1')");
    ctx.db.exec("INSERT INTO catalog_entries (title, country, primary_metal, fine_weight_g) "
                "VALUES ('TEST_Krügerrand 1oz', 'TEST_South Africa', 'Gold', 31.104)");
    ctx.db.exec("INSERT INTO coins (catalog_entry_id, collection_id) "
                "SELECT ce.id, col.id FROM catalog_entries ce, collections col "
                "WHERE ce.title = 'TEST_Krügerrand 1oz' AND col.name = 'TEST_Meltables'");
    const int64_t collection_id =
        ctx.db.query_scalar_int("SELECT id FROM collections WHERE name = 'TEST_Meltables'");

    ctx.db.exec("INSERT INTO spot_prices (metal, currency, price_per_oz, price_per_g, source) "
                "VALUES ('Gold', 'USD', 2650.000000, 85.000000, 'TEST_manual')");

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    // 1. Take the snapshot: 201, with the computed totals for every collection.
    auto post = cpr::Post(cpr::Url{ctx.base_url + "/api/valuations/snapshots"});
    CHECK(post.status_code == 201);
    CHECK(post.text.find("2643.84") != std::string::npos);

    // 2. The snapshot rows are in the DB (principle: tests verify persistence,
    //    not just the HTTP response).
    int64_t collection_rows = ctx.db.query_scalar_int(
        "SELECT count(*) FROM valuations WHERE collection_id = " + std::to_string(collection_id) +
        " AND kind = 'melt'");
    CHECK(collection_rows == 1);
    int64_t coin_rows = ctx.db.query_scalar_int(
        "SELECT count(*) FROM valuations v JOIN coins c ON v.coin_id = c.id "
        "WHERE c.collection_id = " +
        std::to_string(collection_id) + " AND v.kind = 'melt'");
    CHECK(coin_rows == 1);

    // 3. History read: the same value appears in the collection's timeline.
    auto history = cpr::Get(cpr::Url{ctx.base_url + "/api/valuations/history/collections/" +
                                     std::to_string(collection_id)});
    CHECK(history.status_code == 200);
    CHECK(history.text.find("\"value\":\"2643.84\"") != std::string::npos);
    CHECK(history.text.find("\"kind\":\"melt\"") != std::string::npos);
}
