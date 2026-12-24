#include <catch2/catch_test_macros.hpp>
#include "web/coin_form.hpp"

TEST_CASE("parse_coin_form is forgiving on whitespaces and empty values",
          "[coin_form][unit]") {

    SECTION("parses a full cataloged coin") {
        crow::query_string form{
            "?catalog_entry_id=7&collection_id=3&year=2024&grade=MS70&quantity=5"
        };
        auto r = web::parse_coin_form(form);
        REQUIRE(r.has_value());
        CHECK(r->catalog_entry_id.value()   == 7);
        CHECK(r->collection_id              == 3);
        CHECK(r->year.value()               == 2024);
        CHECK(r->grade.value()              == "MS70");
        CHECK(r->quantity                   == 5);
    }

    SECTION("title_override alone satisfies identity, quantity defaults") {
        crow::query_string form{
            "?title_override=OldTaler&collection_id=3"
        };
        auto r = web::parse_coin_form(form);
        REQUIRE(r.has_value());
        CHECK(r->title_override.value() == "OldTaler");
        CHECK(r->quantity               == 1);
    }

    SECTION("missing identity -> error names the fields") {
        crow::query_string form{
            "?collection_id=3"
        };
        auto r = web::parse_coin_form(form);
        REQUIRE(!r.has_value());
        CHECK(r.error().find("catalog_entry_id") != std::string::npos);
    }

    SECTION("missing collection -> error") {
        crow::query_string form{
            "?catalog_entry_id=7"
        };
        auto r = web::parse_coin_form(form);
        REQUIRE(!r.has_value());
        CHECK(r.error() == "collection_id is required");
    }

    SECTION("non-numeric year is dropped, not fatal") {
        crow::query_string form{
            "?catalog_entry_id=7&collection_id=3&year=abc"
        };
        auto r = web::parse_coin_form(form);
        REQUIRE(r.has_value());
        CHECK(!r->year.has_value());
    }


}