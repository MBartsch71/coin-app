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