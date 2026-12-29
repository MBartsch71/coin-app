#include <catch2/catch_test_macros.hpp>
#include <cpr/cpr.h>
#include <format>
#include "helpers/e2e_helpers.hpp"

TEST_CASE("E2E: api serves and records spot prices per metal", "[e2e]") {
    auto ctx = e2e::make_context();

    test_db::ScopedSpotPricesCleanup spot_cleanup{ctx.db};

    ctx.db.exec("INSERT INTO spot_prices (metal, currency, price_per_oz, price_per_g, source) "
                "VALUES ('Gold', 'USD', 2650.000000, 85.000000, 'TEST_manual')");
    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    // 1. Read path: the seeded row comes back
    auto list = cpr::Get(cpr::Url{ctx.base_url + "/api/spot_prices"});
    CHECK(list.status_code == 200);
    CHECK(list.text.find("TEST_manual") != std::string::npos);
    CHECK(list.text.find("\"Gold\"") != std::string::npos);
    CHECK(list.text.find("85.000000") != std::string::npos);

    // 2. Write path: manual entry, JSON shape like purchases (ADR-0012)
    auto post = cpr::Post(cpr::Url{ctx.base_url + "/api/spot_prices"},
                          cpr::Body{R"({"metal": "Silver", "currency": "USD", 
                      "price_per_oz": 31.000000, "price_per_g": 0.996607,
                      "source": "TEST_manual"})"},
                          cpr::Header{{"Content-Type", "application/json"}});
    CHECK(post.status_code == 201);
    CHECK(post.text.find("\"id\"") != std::string::npos);

    // 3. The newly recorded row is readable immediately
    auto after = cpr::Get(cpr::Url{ctx.base_url + "/api/spot_prices"});
    REQUIRE(after.status_code == 200);
    CHECK(after.text.find("\"Silver\"") != std::string::npos);
    CHECK(after.text.find("0.996607") != std::string::npos);
}
