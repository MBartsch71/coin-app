#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include "config/app_config.hpp"
#include "purchases/purchase.hpp"
#include "purchases/purchase_repository.hpp"
#include "repository_error.hpp"
#include "db_helpers.hpp"

#include <algorithm>
#include <string>

TEST_CASE("PurchaseRepository materializes invoices as coins in one transaction",
          "[purchase_repository][integration]")
{

    auto ctx = test_db::make_context();

    // Declaration order drives destruction (reverse): coins -> items/purchases
    // -> catalog -> collections. FK children always die before their parents.
    test_db::ScopedCollectionsCleanup collections_cleanup{ctx};
    test_db::ScopedCatalogCleanup catalog_cleanup{ctx};
    test_db::ScopedPurchasesCleanup purchases_cleanup{ctx};
    test_db::ScopedCoinsCleanup coins_cleanup{ctx};

    ctx.exec("INSERT INTO catalog_entries (title, country, primary_metal) "
             "VALUES ('TEST_MapleLeaf 1oz', 'TEST_Canada', 'Silver')");
    const int64_t catalog_id = ctx.query_scalar_int(
        "SELECT id FROM catalog_entries WHERE title = 'TEST_MapleLeaf 1oz'");

    purchases::PurchaseRepository repo{ctx.connection_string};

    SECTION("adds invoice + items + one coin row per unit, stored line totals")
    {
        purchases::NewPurchase invoice{
            .dealer = "TEST_CoinShop",
            .date = "2027-01-15",
            .currency = "EUR",
            .shipping_fees = 10.00,
            .total_paid = 94.00,
            .items = {
                purchases::NewPurchaseItem{
                    .catalog_entry_id = catalog_id,
                    .quantity = 2,
                    .unit_price = 42.00,
                },
                purchases::NewPurchaseItem{
                    .title_override = std::string{"TEST_OldTaler"},
                    .quantity = 1,
                    .unit_price = 16.00,
                },
            },
        };

        auto id = repo.add_purchase(invoice);
        REQUIRE(id.has_value());
        CHECK(id.value() > 0);

        int64_t items = ctx.query_scalar_int(
            "SELECT count(*) FROM purchase_items WHERE purchase_id = " +
            std::to_string(id.value()));
        CHECK(items == 2);

        double sum_lines = ctx.query_scalar_int(
            "SELECT coalesce(sum(line_total),0)::bigint FROM purchase_items "
            "WHERE purchase_id = " +
            std::to_string(id.value()));
        CHECK(sum_lines == 100); // 2x42 + 1x16

        int64_t coin_rows = ctx.query_scalar_int(
            "SELECT count(*) FROM coins WHERE purchase_item_id IN "
            "    (SELECT id FROM purchase_items WHERE purchase_id = " +
            std::to_string(id.value()) + ")");
        CHECK(coin_rows == 3);
    }

    SECTION("a bad catalog id rolls back the whole unit of work")
    {
        purchases::NewPurchase invoice{
            .dealer = "TEST_CoinShop",
            .date = "2027-01-15",
            .currency = "EUR",
            .total_paid = 42.00,
            .items = {
                purchases::NewPurchaseItem{
                    .catalog_entry_id = catalog_id,
                    .quantity = 1,
                    .unit_price = 20.00,
                },
                purchases::NewPurchaseItem{
                    .catalog_entry_id = 9999999, // breaks the FK on insert
                    .quantity = 1,
                    .unit_price = 22.00,
                },
            },
        };

        auto r = repo.add_purchase(invoice);
        REQUIRE(!r.has_value());
        CHECK(r.error() == repository::RepositoryError::QueryFailed);

        int64_t purchases_left = ctx.query_scalar_int(
            "SELECT count(*) FROM purchases WHERE dealer LIKE 'TEST_%'");
        CHECK(purchases_left == 0);
        int64_t coins_left = ctx.query_scalar_int(
            "SELECT count(*) FROM coins WHERE catalog_entry_id = " +
            std::to_string(catalog_id));
        CHECK(coins_left == 0);
    }
}

TEST_CASE("PurchaseRepository lists invoices with rolled-up item info",
          "[purchase_repository][integration]")
{

    auto ctx = test_db::make_context();

    // Destruction order: coins -> items/purchases -> catalog -> collections.
    test_db::ScopedCollectionsCleanup collections_cleanup{ctx};
    test_db::ScopedCatalogCleanup catalog_cleanup{ctx};
    test_db::ScopedPurchasesCleanup purchases_cleanup{ctx};
    test_db::ScopedCoinsCleanup coins_cleanup{ctx};

    ctx.exec("INSERT INTO catalog_entries (title, country, primary_metal) "
             "VALUES ('TEST_MapleLeaf 1oz', 'TEST_Canada', 'Silver')");
    const int64_t catalog_id = ctx.query_scalar_int(
        "SELECT id FROM catalog_entries WHERE title = 'TEST_MapleLeaf 1oz'");

    // Invoice with two items (one cataloged, one free-text).
    ctx.exec("INSERT INTO purchases (dealer, purchase_date, total_price, currency, shipping_fees) "
             "VALUES ('TEST_CoinShop', '2027-01-15', 94.00, 'EUR', 10.00)");
    const int64_t purchase_id = ctx.query_scalar_int(
        "SELECT id FROM purchases WHERE dealer = 'TEST_CoinShop'");
    ctx.exec(
        std::format(
            "INSERT INTO purchase_items (purchase_id, catalog_entry_id, quantity, unit_price, line_total) "
            "VALUES ({0}, {1}, 2, 42.00, 84.00), ({0}, NULL, 1, 10.00, 10.00)",
            purchase_id, catalog_id));

    // Bare invoice, no items: must still appear (LEFT JOIN path).
    ctx.exec("INSERT INTO purchases (dealer, purchase_date, total_price, currency) "
             "VALUES ('TEST_SoloShop', '2027-01-20', 5.00, 'CHF')");

    purchases::PurchaseRepository repo{ctx.connection_string};
    auto result = repo.list_all();
    REQUIRE(result.has_value());
    const auto &all = result.value();

    auto stamped = std::ranges::find_if(all, [](const purchases::Purchase &p)
                                        { return p.dealer == "TEST_CoinShop"; });
    REQUIRE(stamped != all.end());
    CHECK(stamped->currency == "EUR");
    CHECK(stamped->item_count == 2);
    CHECK(stamped->computed_total == Catch::Approx(94.00));
    CHECK(stamped->total_paid == Catch::Approx(94.00));
    CHECK(stamped->shipping_fees == Catch::Approx(10.00));

    auto solo = std::ranges::find_if(all, [](const purchases::Purchase &p)
                                     { return p.dealer == "TEST_SoloShop"; });
    REQUIRE(solo != all.end());
    CHECK(solo->item_count == 0);
    CHECK(solo->computed_total == Catch::Approx(0.00));
}
