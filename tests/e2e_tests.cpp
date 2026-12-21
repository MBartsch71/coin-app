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
    ctx.db.exec("DELETE FROM collections WHERE name LIKE 'TEST_%'");
    ctx.db.exec("INSERT INTO collections (name, owner) "
                    "VALUES ('TEST_Gold', 'TEST_User1')");
    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    auto response = cpr::Get(cpr::Url{ctx.base_url + "/api/collections"});
    REQUIRE(response.status_code == 200);
    CHECK(response.text.find("TEST_Gold") != std::string::npos);
    CHECK(response.text.find("TEST_User1") != std::string::npos);

    ctx.db.exec("DELETE FROM collections WHERE name LIKE 'TEST_%'");
}

TEST_CASE("E2E: creating a collection via POST", "[e2e]") {
    auto ctx = e2e::make_context();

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

    ctx.db.exec("DELETE FROM collections WHERE name LIKE 'TEST_%'");
}

TEST_CASE("E2E: duplicate collection answers 409 Conflict", "[e2e]") {
    auto ctx = e2e::make_context();

    ctx.db.exec("DELETE FROM collections WHERE name LIKE 'TEST_%'");

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    const cpr::Payload payload{{"name", "TEST_Decuplo"},
                               {"owner", "TEST_User3"}};

    auto first = cpr::Post(cpr::Url{ctx.base_url + "/api/collections"}, payload);
    REQUIRE(first.status_code == 201);

    auto second = cpr::Post(cpr::Url{ctx.base_url + "/api/collections"}, payload);
    REQUIRE(second.status_code == 409);

    ctx.db.exec("DELETE FROM collections WHERE name LIKE 'TEST_%'");
}