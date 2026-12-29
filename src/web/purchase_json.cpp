#include "web/purchase_json.hpp"
#include "web/json_access.hpp"
#include <crow.h>

namespace web
{

    auto parse_purchase_json(std::string_view body)
        -> std::expected<purchases::NewPurchase, std::string>
    {

        auto node = crow::json::load(std::string{body});
        if (!node || node.t() != crow::json::type::Object)
        {
            return std::unexpected{"body must be a JSON object: {...}"};
        }

        purchases::NewPurchase p;

        auto dealer = json_string(node, "dealer");
        auto date = json_string(node, "date");
        auto currency = json_string(node, "currency");

        if (!dealer)
            return std::unexpected{"dealer is required"};
        if (!date)
            return std::unexpected{"date is required (ISO 8601)"};
        if (!currency)
            return std::unexpected{"currency is required"};

        p.dealer = *dealer;
        p.date = *date;
        p.currency = *currency;

        if (auto fees = json_double(node, "shipping_fees"))
        {
            p.shipping_fees = *fees;
        }

        if (auto total = json_double(node, "total_paid"))
        {
            p.total_paid = *total;
        }
        else
        {
            return std::unexpected{"total_paid is required (invoice fact)"};
        }

        if (!node.has("items") || node["items"].t() != crow::json::type::List)
        {
            return std::unexpected{"items must be a JSON array with >= 1 item"};
        }

        for (const auto &item : node["items"])
        {
            purchases::NewPurchaseItem line;
            line.catalog_entry_id = json_int64(item, "catalog_entry_id");
            line.title_override = json_string(item, "title_override");

            if (!line.catalog_entry_id && !line.title_override)
            {
                return std::unexpected{"each item needs catalog_entry_id or title_override"};
            }

            if (auto q = json_int64(item, "quantity"))
            {
                if (*q <= 0)
                {
                    return std::unexpected{"item quantity must be positive"};
                }
                line.quantity = static_cast<int>(*q);
            }

            if (auto price = json_double(item, "unit_price"))
            {
                if (*price < 0.0)
                {
                    return std::unexpected{"item unit_price must not be negative"};
                }
                line.unit_price = *price;
            }
            else
            {
                return std::unexpected{"item unit_price is required"};
            }
            p.items.push_back(std::move(line));
        }

        if (p.items.empty())
        {
            return std::unexpected{"items must contain >= 1 item"};
        }

        return p;
    }
}
