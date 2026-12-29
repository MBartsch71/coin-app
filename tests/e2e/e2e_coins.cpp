#include <catch2/catch_test_macros.hpp>
#include <cpr/cpr.h>
#include <format>
#include "helpers/e2e_helpers.hpp"

TEST_CASE("E2E: api returns the coins with resolved catalog and collection names", "[e2e]") {
    auto ctx = e2e::make_context();

    test_db::DomainCleanup housekeeping{ctx.db};

    ctx.db.exec("INSERT INTO collections (name, owner) "
                "VALUES ('TEST_Krügerrands', 'TEST_User1')");
    ctx.db.exec("INSERT INTO catalog_entries (title, country, primary_metal, fineness) "
                "VALUES ('TEST_Krügerrand 1oz', 'TEST_South Africa', 'Gold', 0.9167)");
    ctx.db.exec("INSERT INTO coins (catalog_entry_id, collection_id, year, grade) "
                "SELECT ce.id, col.id, 2023, 'MS65' "
                "FROM catalog_entries ce, collections col "
                "WHERE ce.title = 'TEST_Krügerrand 1oz' AND col.name = 'TEST_Krügerrands'");

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    auto response = cpr::Get(cpr::Url{ctx.base_url + "/api/coins"});
    REQUIRE(response.status_code == 200);
    CHECK(response.text.find("TEST_Krügerrand 1oz") != std::string::npos);
    CHECK(response.text.find("TEST_Krügerrands") != std::string::npos);
    CHECK(response.text.find("MS65") != std::string::npos);
}

TEST_CASE("E2E: creating a coin via POST", "[e2e]") {
    auto ctx = e2e::make_context();

    test_db::DomainCleanup housekeeping{ctx.db};

    ctx.db.exec("INSERT INTO collections (name, owner) "
                "VALUES ('TEST_Silver', 'TEST_User2')");
    ctx.db.exec("INSERT INTO catalog_entries (title, country, primary_metal) "
                "VALUES ('TEST_Maple Leaf 1oz', 'TEST_Canada', 'Silver')");

    const int64_t collection_id =
        ctx.db.query_scalar_int("SELECT id FROM collections WHERE name = 'TEST_Silver'");
    const int64_t catalog_id = ctx.db.query_scalar_int(
        "SELECT id FROM catalog_entries WHERE title = 'TEST_Maple Leaf 1oz'");

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    // 1. Catalog coin: 201, and visible with resolved names
    auto post = cpr::Post(cpr::Url{ctx.base_url + "/api/coins"},
                          cpr::Payload{{"catalog_entry_id", std::to_string(catalog_id)},
                                       {"collection_id", std::to_string(collection_id)},
                                       {"year", "2024"},
                                       {"grade", "MS70"}});
    CHECK(post.status_code == 201);
    CHECK(post.text.find("\"id\"") != std::string::npos);

    auto list = cpr::Get(cpr::Url{ctx.base_url + "/api/coins"});
    REQUIRE(list.status_code == 200);
    CHECK(list.text.find("TEST_Maple Leaf 1oz") != std::string::npos);
    CHECK(list.text.find("TEST_Silver") != std::string::npos);

    // 2. Free-text coin (no-catalog): also 201
    auto freestyle = cpr::Post(cpr::Url{ctx.base_url + "/api/coins"},
                               cpr::Payload{{"title_override", "TEST_Old Taler"},
                                            {"collection_id", std::to_string(collection_id)}});
    CHECK(freestyle.status_code == 201);

    // 3. Neither catalog nor title_override -> 400
    auto nothing = cpr::Post(cpr::Url{ctx.base_url + "/api/coins"},
                             cpr::Payload{{"collection_id", std::to_string(collection_id)}});
    CHECK(nothing.status_code == 400);

    // 4. Missing collection -> 400
    auto homeless = cpr::Post(cpr::Url{ctx.base_url + "/api/coins"},
                              cpr::Payload{{"catalog_entry_id", std::to_string(catalog_id)}});
    CHECK(homeless.status_code == 400);
}
