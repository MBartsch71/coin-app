#include <catch2/catch_test_macros.hpp>
#include <cpr/cpr.h>
#include <format>
#include "helpers/e2e_helpers.hpp"


TEST_CASE("E2E: health endpoint answers", "[e2e]")
{
    auto ctx = e2e::make_context();

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    auto response = cpr::Get(cpr::Url{ctx.base_url + "/health"});
    REQUIRE(response.status_code == 200);
    CHECK(response.text == "OK");
}
