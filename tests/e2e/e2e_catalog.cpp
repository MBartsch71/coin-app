#include <catch2/catch_test_macros.hpp>
#include <cpr/cpr.h>
#include <format>
#include "helpers/e2e_helpers.hpp"


TEST_CASE("E2E: api returns the catalog entries as JSON", "[e2e]")
{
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
