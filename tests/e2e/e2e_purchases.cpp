#include <catch2/catch_test_macros.hpp>
#include <cpr/cpr.h>
#include <format>
#include "helpers/e2e_helpers.hpp"

TEST_CASE("E2E: creating a purchase materializes coins", "[e2e]") {
    auto ctx = e2e::make_context();

    test_db::DomainCleanup housekeeping{ctx.db};

    ctx.db.exec("INSERT INTO catalog_entries (title, country, primary_metal) "
                "VALUES ('TEST_Maple Leaf 1oz', 'TEST_Canada', 'Silver')");
    const int64_t catalog_id = ctx.db.query_scalar_int(
        "SELECT id FROM catalog_entries WHERE title = 'TEST_Maple Leaf 1oz'");

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    auto response = cpr::Post(cpr::Url{ctx.base_url + "/api/purchases"},
                              cpr::Body{std::format(R"({{
            "dealer": "TEST_CoinShop", "date": "2027-01-15",
            "currency": "EUR", "shipping_fees": 10.00, "total_paid": 94.00,
            "items": [
                {{ "catalog_entry_id": {0}, "quantity": 2, "unit_price": 42.00 }},
                {{ "title_override": "TEST_Old Taler", "quantity": 1, "unit_price": 16.00 }}
            ]
            }})",
                                                    catalog_id)},
                              cpr::Header{{"Content-Type", "application/json"}});
    CHECK(response.status_code == 201);

    auto list = cpr::Get(cpr::Url{ctx.base_url + "/api/coins"});
    REQUIRE(list.status_code == 200);
    CHECK(list.text.find("TEST_Maple Leaf 1oz") != std::string::npos);
    CHECK(list.text.find("TEST_Old Taler") != std::string::npos);
}

TEST_CASE("E2E: api returns one invoice line with its lines", "[e2e]") {
    auto ctx = e2e::make_context();

    test_db::DomainCleanup housekeeping{ctx.db};

    ctx.db.exec("INSERT INTO catalog_entries (title, country, primary_metal) "
                "VALUES ('TEST_Krügerrand 1oz', 'TEST_South Africa', 'Gold')");
    const int64_t catalog_id = ctx.db.query_scalar_int(
        "SELECT id FROM catalog_entries WHERE title = 'TEST_Krügerrand 1oz'");

    ctx.db.exec(
        "INSERT INTO purchases (dealer, purchase_date, total_price, currency, shipping_fees) "
        "VALUES ('TEST_Auktionshaus', '2027-02-01', 200.00, 'CHF', 8.00)");
    const int64_t purchase_id =
        ctx.db.query_scalar_int("SELECT id FROM purchases WHERE dealer = 'TEST_Auktionshaus'");

    ctx.db.exec(std::format("INSERT INTO purchase_items (purchase_id, catalog_entry_id, quantity, "
                            "unit_price, line_total) "
                            "VALUES ({0}, {1}, 2, 81.00, 162), ({0}, NULL, 1, 38.50, 38.50)",
                            purchase_id, catalog_id));

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    // 1. Known id -> 200 with full detail
    auto detail =
        cpr::Get(cpr::Url{ctx.base_url + "/api/purchases/" + std::to_string(purchase_id)});
    CHECK(detail.status_code == 200);
    CHECK(detail.text.find("TEST_Auktionshaus") != std::string::npos);
    CHECK(detail.text.find("TEST_Krügerrand 1oz") != std::string::npos);
    CHECK(detail.text.find("\"item_count\":2") != std::string::npos);
    CHECK(detail.text.find("\"line_total\":\"38.50\"") != std::string::npos);

    // 2. Unknown id -> 404
    auto missing = cpr::Get(cpr::Url{ctx.base_url + "/api/purchases/99999999"});
    CHECK(missing.status_code == 404);
}
