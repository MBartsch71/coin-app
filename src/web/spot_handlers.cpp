#include "web/spot_handlers.hpp"
#include "web/error_mapping.hpp"
#include "web/spot_json.hpp"

namespace web
{

    auto list_spot_prices(const spot_prices::SpotPriceRepository &repo) -> crow::response
    {
        auto result = repo.list_all();
        if (!result)
        {
            return to_response(result.error(), "Could not load spot prices");
        }

        auto items = crow::json::wvalue::list();
        for (const auto &s : result.value())
        {
            crow::json::wvalue item;
            item["id"] = s.id;
            item["metal"] = s.metal;
            item["currency"] = s.currency;
            item["price_per_oz"] = s.price_per_oz;
            item["price_per_g"] = s.price_per_g;
            item["source"] = s.source;
            item["fetched_at"] = s.fetched_at;
            items.push_back(std::move(item));
        }

        crow::json::wvalue out;
        out["spot_prices"] = std::move(items);
        return crow::response{out};
    }

    auto create_spot_price(const crow::request &req,
                           const spot_prices::SpotPriceRepository &repo) -> crow::response
    {
        auto parsed = parse_spot_json(req.body);
        if (!parsed)
        {
            return crow::response(400, parsed.error());
        }

        auto result = repo.add_sample(parsed.value());
        if (!result)
        {
            return to_response(result.error(), "Could not record spot price");
        }

        crow::json::wvalue out;
        out["id"] = result.value();

        crow::response res{out};
        res.code = 201;
        return res;
    }

}
