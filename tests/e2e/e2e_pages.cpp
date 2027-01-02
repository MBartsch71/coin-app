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

TEST_CASE("E2E: the coins page lists coins with catalog title and collection", "[e2e]") {
    auto ctx = e2e::make_context();
    test_db::DomainCleanup housekeeping{ctx.db};

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    ctx.db.exec("INSERT INTO collections (name, owner ) VALUES ( 'TEST_Bullion', 'TEST_User1');"
                "INSERT INTO catalog_entries (title, country, primary_metal, fine_weight_g) "
                "VALUES ('TEST_Maple Leaf 1oz', 'Canada', 'Gold', 31.1035);"
                "INSERT INTO coins (catalog_entry_id, collection_id, year) "
                "SELECT ce.id, c.id, 2024 "
                "FROM catalog_entries ce, collections c "
                "WHERE ce.title = 'TEST_Maple Leaf 1oz' AND c.name = 'TEST_Bullion'");

    auto page = cpr::Get(cpr::Url{ctx.base_url + "/coins"});
    REQUIRE(page.status_code == 200);
    CHECK(page.header["Content-Type"].find("text/html") != std::string::npos);
    CHECK(page.text.find("<title>coin-app - Coins</title>") != std::string::npos);
    CHECK(page.text.find("TEST_Maple Leaf 1oz") != std::string::npos);
    CHECK(page.text.find("TEST_Bullion") != std::string::npos);
}

TEST_CASE("E2E. the purchase page lists invoices with rollup", "[e2e]") {
    auto ctx = e2e::make_context();
    test_db::DomainCleanup housekeeping{ctx.db};

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    ctx.db.exec("INSERT INTO purchases (dealer, purchase_date, total_price, currency) "
                "VALUES ('TEST_CoinShop', '2024-03-15', 94.00, 'EUR');"
                "INSERT INTO purchase_items (purchase_id, title_override, quantity, unit_price, "
                "line_total) "
                "SELECT id, 'TEST_Krügerrand', 1, 94.00, 94.00 "
                "FROM purchases WHERE dealer = 'TEST_CoinShop'");

    auto page = cpr::Get(cpr::Url{ctx.base_url + "/purchases"});
    REQUIRE(page.status_code == 200);
    CHECK(page.header["Content-Type"].find("text/html") != std::string::npos);
    CHECK(page.text.find("<title>coin-app - Purchases</title>") != std::string::npos);
    CHECK(page.text.find("TEST_CoinShop") != std::string::npos);
    CHECK(page.text.find("94.00") != std::string::npos);
}