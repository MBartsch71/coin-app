#include <catch2/catch_test_macros.hpp>
#include "web/spot_json.hpp"

TEST_CASE("parse_spot_json enforces the manual-entry contract", "[spot_json][unit]")
{

    SECTION("parses a complete sample")
    {
        auto r = web::parse_spot_json(R"({"metal": "Gold", "currency": "USD",
            "price_per_oz": 2650.0, "price_per_g": 85.0, "source": "TEST_manual"})");
        REQUIRE(r.has_value());
        CHECK(r->metal == "Gold");
        CHECK(r->source == "TEST_manual");
        CHECK(r->price_per_oz == 2650.0);
    }

    SECTION("missing metal -> error names the field")
    {
        auto r = web::parse_spot_json(R"({"currency": "USD", "price_per_oz": 1.0,
            "price_per_g": 0.03, "source": "TEST_manual"})");
        REQUIRE(!r.has_value());
        CHECK(r.error() == "metal is required");
    }

    SECTION("non-object body -> error")
    {
        auto r = web::parse_spot_json(R"([1, 2])");
        REQUIRE(!r.has_value());
        CHECK(r.error().find("JSON object") != std::string::npos);
    }

    SECTION("negative price -> error")
    {
        auto r = web::parse_spot_json(R"({"metal": "Gold", "currency": "USD",
            "price_per_oz": -1.0, "price_per_g": 0.03, "source": "TEST_manual"})");
        REQUIRE(!r.has_value());
        CHECK(r.error() == "price_per_oz must not be negative");
    }
}
