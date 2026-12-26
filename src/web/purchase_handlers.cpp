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

}
