#include <catch2/catch_test_macros.hpp>
#include <cpr/cpr.h>
#include <format>
#include "e2e_helpers.hpp"

TEST_CASE("E2E: health endpoint answers", "[e2e]")
{
    auto ctx = e2e::make_context();

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    auto response = cpr::Get(cpr::Url{ctx.base_url + "/health"});
    REQUIRE(response.status_code == 200);
    CHECK(response.text == "OK");
}

TEST_CASE("E2E: api returns the collections as JSON", "[e2e]")
{
    auto ctx = e2e::make_context();

    // Seed: one collection in the disposable test databse
    // clean before and after (fixture contract, ADR-0002)
    test_db::ScopedCollectionsCleanup cleanup{ctx.db};

    ctx.db.exec("INSERT INTO collections (name, owner) "
                "VALUES ('TEST_Gold', 'TEST_User1')");
    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    auto response = cpr::Get(cpr::Url{ctx.base_url + "/api/collections"});
    REQUIRE(response.status_code == 200);
    CHECK(response.text.find("TEST_Gold") != std::string::npos);
    CHECK(response.text.find("TEST_User1") != std::string::npos);
}

TEST_CASE("E2E: creating a collection via POST", "[e2e]")
{
    auto ctx = e2e::make_context();
    test_db::ScopedCollectionsCleanup cleanup{ctx.db};

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    // 1. Happy path: create, then visible in the list
    auto post = cpr::Post(
        cpr::Url{ctx.base_url + "/api/collections"},
        cpr::Payload{{"name", "TEST_Silver"},
                     {"owner", "TEST_User2"}});
    CHECK(post.status_code == 201);
    CHECK(post.text.find("\"id\"") != std::string::npos);

    auto list = cpr::Get(cpr::Url{ctx.base_url + "/api/collections"});
    REQUIRE(list.status_code == 200);
    CHECK(list.text.find("TEST_Silver") != std::string::npos);

    // 2. Contract violation: missing owner -> 400
    auto bad = cpr::Post(
        cpr::Url{ctx.base_url + "/api/collections"},
        cpr::Payload{{"name", "TEST_Incomplete"}});
    CHECK(bad.status_code == 400);
}

TEST_CASE("E2E: duplicate collection answers 409 Conflict", "[e2e]")
{
    auto ctx = e2e::make_context();
    test_db::ScopedCollectionsCleanup cleanup{ctx.db};

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    const cpr::Payload payload{{"name", "TEST_Decuplo"},
                               {"owner", "TEST_User3"}};

    auto first = cpr::Post(cpr::Url{ctx.base_url + "/api/collections"}, payload);
    REQUIRE(first.status_code == 201);

    auto second = cpr::Post(cpr::Url{ctx.base_url + "/api/collections"}, payload);
    REQUIRE(second.status_code == 409);
}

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

TEST_CASE("E2E: api returns the coins with resolved catalog and collection names", "[e2e]")
{
    auto ctx = e2e::make_context();

    // Declaration order matters: guards destruct inr everse -
    // coins first, then catalog entries, then collections (FK children before parents)
    test_db::ScopedCollectionsCleanup collections_cleanup{ctx.db};
    test_db::ScopedCatalogCleanup catalog_cleanup{ctx.db};
    test_db::ScopedCoinsCleanup coins_cleanup{ctx.db};
    ctx.db.exec("INSERT INTO collections (name, owner) "
                "VALUES ('TEST_Krügerrands', 'TEST_User1')");
    ctx.db.exec("INSERT INTO catalog_entries (title, country, primary_metal, fineness) "
                "VALUES ('TEST_Krügerrand 1oz', 'TEST_South Africa', 'Gold', 0.9167)");
    ctx.db.exec(
        "INSERT INTO coins (catalog_entry_id, collection_id, year, grade) "
        "SELECT ce.id, col.id, 2023, 'MS65' "
        "FROM catalog_entries ce, collections col "
        "WHERE ce.title = 'TEST_Krügerrand 1oz' AND col.name = 'TEST_Krügerrands'");

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    auto response = cpr::Get(cpr::Url{ctx.base_url + "/api/coins"});
    REQUIRE(response.status_code == 200);
    CHECK(response.text.find("TEST_Krügerrand 1oz") != std::string::npos);
    CHECK(response.text.find("TEST_Krügerrands") != std::string::npos);
    CHECK(response.text.find("MS65") != std::string::npos);
}

TEST_CASE("E2E: creating a coin via POST", "[e2e]")
{
    auto ctx = e2e::make_context();

    test_db::ScopedCollectionsCleanup collections_cleanup{ctx.db};
    test_db::ScopedCatalogCleanup catalog_cleanup{ctx.db};
    test_db::ScopedCoinsCleanup coins_cleanup{ctx.db};

    ctx.db.exec("INSERT INTO collections (name, owner) "
                "VALUES ('TEST_Silver', 'TEST_User2')");
    ctx.db.exec("INSERT INTO catalog_entries (title, country, primary_metal) "
                "VALUES ('TEST_Maple Leaf 1oz', 'TEST_Canada', 'Silver')");

    const int64_t collection_id = ctx.db.query_scalar_int(
        "SELECT id FROM collections WHERE name = 'TEST_Silver'");
    const int64_t catalog_id = ctx.db.query_scalar_int(
        "SELECT id FROM catalog_entries WHERE title = 'TEST_Maple Leaf 1oz'");

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    // 1. Catalog coin: 201, and visible with resolved names
    auto post = cpr::Post(
        cpr::Url{ctx.base_url + "/api/coins"},
        cpr::Payload{{"catalog_entry_id", std::to_string(catalog_id)},
                     {"collection_id", std::to_string(collection_id)},
                     {"year", "2024"},
                     {"grade", "MS70"}});
    CHECK(post.status_code == 201);
    CHECK(post.text.find("\"id\"") != std::string::npos);

    auto list = cpr::Get(cpr::Url{ctx.base_url + "/api/coins"});
    REQUIRE(list.status_code == 200);
    CHECK(list.text.find("TEST_Maple Leaf 1oz") != std::string::npos);
    CHECK(list.text.find("TEST_Silver") != std::string::npos);

    // 2. Free-text coin (no-catalog): also 201
    auto freestyle = cpr::Post(
        cpr::Url{ctx.base_url + "/api/coins"},
        cpr::Payload{{"title_override", "TEST_Old Taler"},
                     {"collection_id", std::to_string(collection_id)}});
    CHECK(freestyle.status_code == 201);

    // 3. Neither catalog nor title_override -> 400
    auto nothing = cpr::Post(
        cpr::Url{ctx.base_url + "/api/coins"},
        cpr::Payload{{"collection_id", std::to_string(collection_id)}});
    CHECK(nothing.status_code == 400);

    // 4. Missing collection -> 400
    auto homeless = cpr::Post(
        cpr::Url{ctx.base_url + "/api/coins"},
        cpr::Payload{{"catalog_entry_id", std::to_string(catalog_id)}});
    CHECK(homeless.status_code == 400);
}

TEST_CASE("E2E: creating a purchase materializes coins", "[e2e]")
{
    auto ctx = e2e::make_context();

    test_db::ScopedCollectionsCleanup collections_cleanup{ctx.db};
    test_db::ScopedCatalogCleanup catalog_cleanup{ctx.db};
    test_db::ScopedPurchasesCleanup purchases_cleanup{ctx.db};
    test_db::ScopedCoinsCleanup coins_cleanup{ctx.db};

    ctx.db.exec("INSERT INTO catalog_entries (title, country, primary_metal) "
                "VALUES ('TEST_Maple Leaf 1oz', 'TEST_Canada', 'Silver')");
    const int64_t catalog_id = ctx.db.query_scalar_int(
        "SELECT id FROM catalog_entries WHERE title = 'TEST_Maple Leaf 1oz'");

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    auto response = cpr::Post(
        cpr::Url{ctx.base_url + "/api/purchases"},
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

TEST_CASE("E2E: api returns one invoice line with its lines", "[e2e]")
{
    auto ctx = e2e::make_context();

    // coins -> item/purchases -> catalog -> collections
    test_db::ScopedCollectionsCleanup collections_cleanup{ctx.db};
    test_db::ScopedCatalogCleanup catalog_cleanup{ctx.db};
    test_db::ScopedPurchasesCleanup purchases_cleanup{ctx.db};
    test_db::ScopedCoinsCleanup coins_cleanup{ctx.db};

    ctx.db.exec("INSERT INTO catalog_entries (title, country, primary_metal) "
                "VALUES ('TEST_Krügerrand 1oz', 'TEST_South Africa', 'Gold')");
    const int64_t catalog_id = ctx.db.query_scalar_int(
        "SELECT id FROM catalog_entries WHERE title = 'TEST_Krügerrand 1oz'");

    ctx.db.exec("INSERT INTO purchases (dealer, purchase_date, total_price, currency, shipping_fees) "
                "VALUES ('TEST_Auktionshaus', '2027-02-01', 200.00, 'CHF', 8.00)");
    const int64_t purchase_id = ctx.db.query_scalar_int(
        "SELECT id FROM purchases WHERE dealer = 'TEST_Auktionshaus'");

    ctx.db.exec(
        std::format(
            "INSERT INTO purchase_items (purchase_id, catalog_entry_id, quantity, unit_price, line_total) "
            "VALUES ({0}, {1}, 2, 81.00, 162), ({0}, NULL, 1, 38.50, 38.50)",
            purchase_id, catalog_id));

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    // 1. Known id -> 200 with full detail
    auto detail = cpr::Get(cpr::Url{
        ctx.base_url + "/api/purchases/" + std::to_string(purchase_id)});
    CHECK(detail.status_code == 200);
    CHECK(detail.text.find("TEST_Auktionshaus") != std::string::npos);
    CHECK(detail.text.find("TEST_Krügerrand 1oz") != std::string::npos);
    CHECK(detail.text.find("\"item_count\":2") != std::string::npos);
    CHECK(detail.text.find("\"line_total\":\"38.50\"") != std::string::npos);

    // 2. Unknown id -> 404
    auto missing = cpr::Get(cpr::Url{ctx.base_url + "/api/purchases/99999999"});
    CHECK(missing.status_code == 404);
}

TEST_CASE("E2E: api serves and records spot prices per metal", "[e2e]")
{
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
    auto post = cpr::Post(
        cpr::Url{ctx.base_url + "/api/spot_prices"},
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

TEST_CASE("e2E: api computes the melt valuation of a collection", "[e2e]")
{
    auto ctx = e2e::make_context();

    // Desctruction order: coins -> items/purchases -> catalog -> collections;
    // spot prices are independent
    test_db::ScopedCollectionsCleanup collections_cleanup{ctx.db};
    test_db::ScopedCatalogCleanup catalog_cleanup{ctx.db};
    test_db::ScopedPurchasesCleanup purchases_cleanup{ctx.db};
    test_db::ScopedCoinsCleanup coins_cleanup{ctx.db};
    test_db::ScopedSpotPricesCleanup spot_cleanup{ctx.db};

    // One cataloged Gold coin, fine weight 31.1035 g (= 1 oz Krügerrand)
    // one coin in the TEST_silber collection
    ctx.db.exec("INSERT INTO collections (name, owner) "
                "VALUES ('TEST_Meltables', 'TEST_user1')");
    ctx.db.exec("INSERT INTO catalog_entries (title, country, primary_metal, fine_weight_g) "
                "VALUES ('TEST_Krügerrand 1oz', 'TEST_South Africa', 'Gold', 31.104)");
    ctx.db.exec(
        "INSERT INTO coins (catalog_entry_id, collection_id) "
        "SELECT ce.id, col.id FROM catalog_entries ce, collections col "
        "WHERE ce.title = 'TEST_Krügerrand 1oz' AND col.name = 'TEST_Meltables'");
    const int64_t collection_id = ctx.db.query_scalar_int(
        "SELECT id FROM collections WHERE name = 'TEST_Meltables'");

    // Latest GOld spot: 85.00 USD/g -> melt = 31.104 * 85 = 2643.84 USD
    ctx.db.exec("INSERT INTO spot_prices (metal, currency, price_per_oz, price_per_g, source) "
                "VALUES ('Gold', 'USD', 2650.000000, 85.000000, 'TEST_manual')");

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    auto response = cpr::Get(cpr::Url{
        ctx.base_url + "/api/valuations/collections/" +
        std::to_string(collection_id)});
    CHECK(response.status_code == 200);
    CHECK(response.text.find("TEST_Meltables") != std::string::npos);
    CHECK(response.text.find("\"melt_total\":\"2643.84\"") != std::string::npos);
    CHECK(response.text.find("\"coin_count\":1") != std::string::npos);
}

TEST_CASE("E2E: melt snapshots are computed, persisted, and readable as history", "[e2e]")
{
    auto ctx = e2e::make_context();

    // Destruction order matters: valuations reference coins AND collections;
    // declare the guard AFTER coins so its rows die first.
    test_db::ScopedCollectionsCleanup collections_cleanup{ctx.db};
    test_db::ScopedCatalogCleanup catalog_cleanup{ctx.db};
    test_db::ScopedPurchasesCleanup purchases_cleanup{ctx.db};
    test_db::ScopedCoinsCleanup coins_cleanup{ctx.db};
    test_db::ScopedSpotPricesCleanup spot_cleanup{ctx.db};
    test_db::ScopedValuationsCleanup valuations_cleanup{ctx.db};

    ctx.db.exec("INSERT INTO collections (name, owner) "
                "VALUES ('TEST_Meltables', 'TEST_User1')");
    ctx.db.exec("INSERT INTO catalog_entries (title, country, primary_metal, fine_weight_g) "
                "VALUES ('TEST_Krügerrand 1oz', 'TEST_South Africa', 'Gold', 31.104)");
    ctx.db.exec(
        "INSERT INTO coins (catalog_entry_id, collection_id) "
        "SELECT ce.id, col.id FROM catalog_entries ce, collections col "
        "WHERE ce.title = 'TEST_Krügerrand 1oz' AND col.name = 'TEST_Meltables'");
    const int64_t collection_id = ctx.db.query_scalar_int(
        "SELECT id FROM collections WHERE name = 'TEST_Meltables'");

    ctx.db.exec("INSERT INTO spot_prices (metal, currency, price_per_oz, price_per_g, source) "
                "VALUES ('Gold', 'USD', 2650.000000, 85.000000, 'TEST_manual')");

    e2e::AppProcess app;
    REQUIRE(ctx.wait_until_ready());

    // 1. Take the snapshot: 201, with the computed totals for every collection.
    auto post = cpr::Post(cpr::Url{ctx.base_url + "/api/valuations/snapshots"});
    CHECK(post.status_code == 201);
    CHECK(post.text.find("2643.84") != std::string::npos);

    // 2. The snapshot rows are in the DB (principle: tests verify persistence,
    //    not just the HTTP response).
    int64_t collection_rows = ctx.db.query_scalar_int(
        "SELECT count(*) FROM valuations WHERE collection_id = " +
        std::to_string(collection_id) + " AND kind = 'melt'");
    CHECK(collection_rows == 1);
    int64_t coin_rows = ctx.db.query_scalar_int(
        "SELECT count(*) FROM valuations v JOIN coins c ON v.coin_id = c.id "
        "WHERE c.collection_id = " +
        std::to_string(collection_id) +
        " AND v.kind = 'melt'");
    CHECK(coin_rows == 1);

    // 3. History read: the same value appears in the collection's timeline.
    auto history = cpr::Get(cpr::Url{
        ctx.base_url + "/api/valuations/history/collections/" +
        std::to_string(collection_id)});
    CHECK(history.status_code == 200);
    CHECK(history.text.find("\"value\":\"2643.84\"") != std::string::npos);
    CHECK(history.text.find("\"kind\":\"melt\"") != std::string::npos);
}
