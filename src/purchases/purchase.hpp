#ifndef COINAPP_PURCHASES_PURCHASE_HPP
#define COINAPP_PURCHASES_PURCHASE_HPP

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace purchases
{

    // One invoice line, as parsed from the request body
    //  Identity XOR: catalog_entry_id or title_override, like NewCoin
    struct NewPurchaseItem
    {
        std::optional<int64_t> catalog_entry_id;
        std::optional<std::string> title_override;
        int quantity{1};
        double unit_price{0.0};
    };

    // The write-side invoice. REad projection come with the purchases
    // read slice (YAGNI: what the write needs, nothing more)
    struct NewPurchase
    {
        std::string dealer;
        std::string date;
        std::string currency;
        double shipping_fees{0.0};
        double total_paid{0.0};
        std::vector<NewPurchaseItem> items;
    };

    // List-view projection: one row per invoice, items rolled up.
    // computed_total = sum of stored line totals (fact vs computed gap visible).
    // Money travels as exact strings (ADR-0013).
    struct Purchase
    {
        int64_t id;
        std::string dealer;
        std::string date;
        std::string currency;
        std::string shipping_fees;
        std::string total_paid;
        int64_t item_count{0};
        std::string computed_total;
    };

    // One invoice line in the detail view - title resolved by the COALESCE rule
    struct PurchaseItem
    {
        int64_t id;
        std::string title;
        std::optional<int64_t> catalog_entry_id;
        int quantity{1};
        std::string unit_price;
        std::string line_total;
    };

    // Detail projection: invoice head + ordered item lines
    struct PurchaseDetail
    {
        Purchase purchase;
        std::vector<PurchaseItem> items;
    };
}

#endif // COINAPP_PURCHASES_PURCHASE_HPP