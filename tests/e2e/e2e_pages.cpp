#include <catch2/catch_test_macros.hpp>
#include "helpers/e2e_helpers.hpp"
#include <cpr/cpr.h>
#include <string>

TEST_CASE("E2E: the collections page lists the collections as HTML", "[e2e]") {
    auto ctx = e2e::make_context();
    test_db::DomainCleanup housekeeping{ctx.db};

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    ctx.db.exec("INSERT INTO collections (name, owner ) VALUES ( 'TEST_Bullion', 'TEST_User1')");

    auto page = cpr::Get(cpr::Url{ctx.base_url + "/collections"});
    REQUIRE(page.status_code == 200);
    CHECK(page.header["Content-Type"].find("text/html") != std::string::npos);
    CHECK(page.text.find("<title>coin-app - Collections</title>") != std::string::npos);
    CHECK(page.text.find("TEST_Bullion") != std::string::npos);
    CHECK(page.text.find("TEST_User1") != std::string::npos);
}