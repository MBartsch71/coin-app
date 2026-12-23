#include <catch2/catch_test_macros.hpp>
#include <cpr/cpr.h>
#include "e2e_helpers.hpp"

TEST_CASE("E2E: health endpoint answers", "[e2e]") {
    auto ctx = e2e::make_context();

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    auto response = cpr::Get(cpr::Url{ctx.base_url + "/health"});
    REQUIRE(response.status_code == 200);
    CHECK(response.text == "OK");
}

TEST_CASE("E2E: api returns the collections as JSON", "[e2e]") {
    auto ctx = e2e::make_context();

    // Seed: one collection in the disposable test databse
    // clean before and after (fixture contract, ADR-0002)
    test_db::ScopedCollectionsCleanup cleanup{ctx.db};
    
    ctx.db.exec("INSERT INTO collections (name, owner) "
                    "VALUES ('TEST_Gold', 'TEST_User1')");
    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    auto response = cpr::Get(cpr::Url{ctx.base_url + "/api/collections"});
    REQUIRE(response.status_code == 200);
    CHECK(response.text.find("TEST_Gold") != std::string::npos);
    CHECK(response.text.find("TEST_User1") != std::string::npos);
}

TEST_CASE("E2E: creating a collection via POST", "[e2e]") {
    auto ctx = e2e::make_context();
    test_db::ScopedCollectionsCleanup cleanup{ctx.db};

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    // 1. Happy path: create, then visible in the list
    auto post = cpr::Post(
            cpr::Url{ctx.base_url + "/api/collections"},
            cpr::Payload{{"name", "TEST_Silver"},
                         {"owner", "TEST_User2"}}
    );
    CHECK(post.status_code==201);
    CHECK(post.text.find("\"id\"") != std::string::npos);

    auto list = cpr::Get(cpr::Url{ctx.base_url + "/api/collections"});
    REQUIRE(list.status_code == 200);
    CHECK(list.text.find("TEST_Silver") != std::string::npos);

    // 2. Contract violation: missing owner -> 400
    auto bad = cpr::Post(
        cpr::Url{ctx.base_url + "/api/collections"},
        cpr::Payload{{"name", "TEST_Incomplete"}}
    );
    CHECK(bad.status_code == 400);
}

TEST_CASE("E2E: duplicate collection answers 409 Conflict", "[e2e]") {
    auto ctx = e2e::make_context();
    test_db::ScopedCollectionsCleanup cleanup{ctx.db};

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    const cpr::Payload payload{{"name", "TEST_Decuplo"},
                               {"owner", "TEST_User3"}};

    auto first = cpr::Post(cpr::Url{ctx.base_url + "/api/collections"}, payload);
    REQUIRE(first.status_code == 201);

    auto second = cpr::Post(cpr::Url{ctx.base_url + "/api/collections"}, payload);
    REQUIRE(second.status_code == 409);
}

TEST_CASE("E2E: api returns the catalog entries as JSON", "[e2e]") {
    auto ctx = e2e::make_context();
    test_db::ScopedCatalogCleanup cleanup{ctx.db};

    ctx.db.exec("INSERT INTO catalog_entries "
                "(title, country, primary_metal, fineness, "
                "gross_weight_g, fine_weight_g, diameter_mm, mint) "
                "VALUES ('TEST_Krügerrand', 'TEST_South Africa', 'Gold', 0.9167, "
                " 33.93, 31.10, 32.7, 'Rand Refinery')");
    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    auto response = cpr::Get(cpr::Url{ctx.base_url + "/api/catalog"});
    REQUIRE(response.status_code == 200);
    CHECK(response.text.find("Krügerrand") != std::string::npos);
    CHECK(response.text.find("Gold") != std::string::npos);
}

TEST_CASE("E2E: api returns the coins with resolved catalog and collection names", "[e2e]") {
    auto ctx = e2e::make_context();

    // Declaration order matters: guards destruct inr everse -
    // coins first, then catalog entries, then collections (FK children before parents)
    test_db::ScopedCollectionsCleanup collections_cleanup{ctx.db};
    test_db::ScopedCatalogCleanup catalog_cleanup{ctx.db};
    test_db::ScopedCoinsCleanup coins_cleanup{ctx.db};
    ctx.db.exec("INSERT INTO collections (name, owner) "
                "VALUES ('TEST_Krügerrands', 'TEST_User1')");
    ctx.db.exec("INSERT INTO catalog_entries (title, country, primary_metal, fineness) "
                "VALUES ('TEST_Krügerrand 1oz', 'TEST_South Africa', 'Gold', 0.9167)");
    ctx.db.exec(
        "INSERT INTO coins (catalog_entry_id, collection_id, year, grade, quantity) "
        "SELECT ce.id, col.id, 2023, 'MS65', 3 "
        "FROM catalog_entries ce, collections col "
        "WHERE ce.title = 'TEST_Krügerrand 1oz' AND col.name = 'TEST_Krügerrands'" 
    );

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    auto response = cpr::Get(cpr::Url{ctx.base_url + "/api/coins"});
    REQUIRE(response.status_code == 200);
    CHECK(response.text.find("TEST_Krügerrand 1oz") != std::string::npos);
    CHECK(response.text.find("TEST_Krügerrands")    != std::string::npos);
    CHECK(response.text.find("MS65")                != std::string::npos);
}