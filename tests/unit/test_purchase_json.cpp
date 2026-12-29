#include <catch2/catch_test_macros.hpp>
#include "web/purchase_json.hpp"

TEST_CASE("parse_purchase_json enforces the invoice contract", "[purchase_json][unit]")
{

    SECTION("parses a full invoice with cataloged and a free-text item")
    {
        auto r = web::parse_purchase_json(R"({
            "dealer": "TEST_CoinShop", "date": "2027-01-15",
            "currency": "EUR", "shipping_fees": 10.00, "total_paid": 94.00,
            "items": [
                { "catalog_entry_id": 7, "quantity": 2, "unit_price": 42.00},
                { "title_override": "Old Taler", "quantity": 1, "unit_price": 16.00 }
            ]    
        })");
        REQUIRE(r.has_value());
        CHECK(r->dealer == "TEST_CoinShop");
        CHECK(r->currency == "EUR");
        CHECK(r->total_paid == 94.00);
        REQUIRE(r->items.size() == 2);
        CHECK(r->items[0].catalog_entry_id.value() == 7);
        CHECK(r->items[0].quantity == 2);
        CHECK(r->items[1].title_override == "Old Taler");
    }

    SECTION("quantity defaults to 1")
    {
        auto r = web::parse_purchase_json(R"({
            "dealer": "D", "date": "2027-01-15", "currency": "EUR",
            "total_paid": 42.00,
            "items": [ { "catalog_entry_id": 7, "unit_price": 42.00 } ]    
        })");
        REQUIRE(r.has_value());
        CHECK(r->items[0].quantity == 1);
    }

    SECTION("item without identity -> error")
    {
        auto r = web::parse_purchase_json(R"({
            "dealer": "D", "date": "2027-01-15", "currency": "EUR",
            "total_paid": 42.00,
            "items": [ { "quantity": 1, "unit_price": 42.00 } ]    
        })");
        REQUIRE(!r.has_value());
        CHECK(r.error().find("catalog_entry_id") != std::string::npos);
    }

    SECTION("non-object body -> error")
    {
        auto r = web::parse_purchase_json("[1,2]");
        REQUIRE(!r.has_value());
        CHECK(r.error().find("JSON object") != std::string::npos);
    }

    SECTION("empty items array -> error")
    {
        auto r = web::parse_purchase_json(R"({
            "dealer": "D", "date": "2027-01-15", "currency": "EUR",
            "total_paid": 0.00, "items": []    
        })");
        REQUIRE(!r.has_value());
        CHECK(r.error().find("items") != std::string::npos);
    }
}