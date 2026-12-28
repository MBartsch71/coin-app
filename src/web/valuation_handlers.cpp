#include "web/valuation_handlers.hpp"
#include "web/error_mapping.hpp"
#include "valuations/melt.hpp"
#include <format>
#include <unordered_map>

namespace web
{

    namespace
    {

        // cents -> "2643.84" (ADR-0013 transport shape).
        auto cents_to_string(int64_t cents) -> std::string
        {
            return std::format("{:.2f}", cents / 100.0);
        }

    } // namespace

    auto melt_valuation(int64_t collection_id,
                        const valuations::MeltRepository &repo) -> crow::response
    {
        auto coins_r = repo.collection_coins(collection_id);
        if (!coins_r)
        {
            return to_response(coins_r.error(), "Could not load collection coins");
        }

        auto spot_r = repo.latest_spot_by_metal();
        if (!spot_r)
        {
            return to_response(spot_r.error(), "Could not load spot prices");
        }

        std::unordered_map<std::string, double> spot_map;
        for (const auto &[metal, price] : spot_r.value())
        {
            spot_map.emplace(metal, price);
        }

        auto valuation = valuations::compute_melt_valuation(
            coins_r.value().first, coins_r.value().second, spot_map);

        auto lines = crow::json::wvalue::list();
        for (const auto &line : valuation.lines)
        {
            crow::json::wvalue item;
            item["coin_id"] = line.coin_id;
            item["title"] = line.title;
            item["metal"] = line.metal;
            if (line.melt_cents)
            {
                item["melt_value"] = cents_to_string(*line.melt_cents);
            }
            else
            {
                item["melt_value"] = nullptr; // unspotted/weightless -> null
            }
            lines.push_back(std::move(item));
        }

        crow::json::wvalue out;
        out["collection"] = valuation.collection_name;
        out["coin_count"] = valuation.coin_count;
        out["melt_total"] = cents_to_string(valuation.total_cents);
        out["items"] = std::move(lines);
        return crow::response{out};
    }

}
