#include "web/purchase_handlers.hpp"
#include "web/error_mapping.hpp"
#include "web/purchase_json.hpp"

namespace web
{

    auto create_purchase(const crow::request &req,
                         const purchases::PurchaseRepository &repo) -> crow::response
    {
        auto parsed = parse_purchase_json(req.body);
        if (!parsed)
        {
            return crow::response(400, parsed.error());
        }

        auto result = repo.add_purchase(parsed.value());
        if (!result)
        {
            return to_response(result.error(), "Could not create purchase");
        }

        crow::json::wvalue out;
        out["id"] = result.value();

        crow::response res{out};
        res.code = 201;
        return res;
    }

    auto list_purchases(const purchases::PurchaseRepository &repo) -> crow::response
    {
        auto result = repo.list_all();
        if (!result)
        {
            return to_response(result.error(), "Could not load purchases");
        }

        auto items = crow::json::wvalue::list();
        for (const auto &p : result.value())
        {
            crow::json::wvalue item;
            item["id"] = p.id;
            item["dealer"] = p.dealer;
            item["date"] = p.date;
            item["currency"] = p.currency;
            item["shipping_fees"] = p.shipping_fees;
            item["total_paid"] = p.total_paid;
            item["item_count"] = p.item_count;
            item["computed_total"] = p.computed_total;
            items.push_back(std::move(item));
        }

        crow::json::wvalue out;
        out["purchases"] = std::move(items);
        return crow::response{out};
    }

    auto get_purchase(int64_t id,
                      const purchases::PurchaseRepository &repo) -> crow::response
    {

        auto result = repo.find_by_id(id);
        if (!result)
        {
            return to_response(result.error(), "Could not load purchase");
        }

        const auto &detail = result.value();
        const auto &p = detail.purchase;

        auto lines = crow::json::wvalue::list();
        for (const auto &item : detail.items)
        {
            crow::json::wvalue line;
            line["id"] = item.id;
            line["title"] = item.title;
            line["quantity"] = item.quantity;
            line["unit_price"] = item.unit_price;
            line["line_total"] = item.line_total;
            if (item.catalog_entry_id)
            {
                line["catalog_entry_id"] = *item.catalog_entry_id;
            }
            lines.push_back(std::move(line));
        }

        crow::json::wvalue out;
        out["id"] = p.id;
        out["dealer"] = p.dealer;
        out["date"] = p.date;
        out["currency"] = p.currency;
        out["shipping_fees"] = p.shipping_fees,
        out["total_paid"] = p.total_paid;
        out["item_count"] = static_cast<int64_t>(detail.items.size());
        out["items"] = std::move(lines);
        return crow::response{out};
    }
}
