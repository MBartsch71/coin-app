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
                item["melt_value"] = nullptr;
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

    auto create_snapshots(const collections::CollectionRepository &collections,
                          const valuations::MeltRepository &melt,
                          const valuations::SnapshotRepository &snapshots) -> crow::response
    {
        auto cols_r = collections.list_all();
        if (!cols_r)
        {
            return to_response(cols_r.error(), "Could not load collections");
        }
        auto spot_r = melt.latest_spot_by_metal();
        if (!spot_r)
        {
            return to_response(spot_r.error(), "Could not load spot prices");
        }

        std::unordered_map<std::string, double> spot_map;
        for (const auto &[metal, price] : spot_r.value())
        {
            spot_map.emplace(metal, price);
        }

        auto results = crow::json::wvalue::list();
        int64_t rows_written = 0;

        for (const auto &col : cols_r.value())
        {
            auto coins_r = melt.collection_coins(col.id);
            if (!coins_r)
            {
                return to_response(coins_r.error(), "Could not load collection coins");
            }
            auto valuation = valuations::compute_melt_valuation(
                col.name, coins_r.value().second, spot_map);

            // Per-coin rows (skip unspotted lines), then the collection row.
            // Scope: exactly one slot per DB CHECK constraint.
            std::vector<valuations::Snapshot> rows;
            for (const auto &line : valuation.lines)
            {
                if (line.melt_cents)
                {
                    rows.push_back(valuations::Snapshot{
                        .coin_id = line.coin_id,
                        .kind = "melt",
                        .value = cents_to_string(*line.melt_cents),
                        .currency = "USD",
                        .source = "computed:melt"});
                }
            }
            rows.push_back(valuations::Snapshot{
                .collection_id = col.id,
                .kind = "melt",
                .value = cents_to_string(valuation.total_cents),
                .currency = "USD",
                .source = "computed:melt"});

            auto written = snapshots.save_snapshots(rows);
            if (!written)
            {
                return to_response(written.error(), "Could not save snapshots");
            }
            rows_written += written.value();

            crow::json::wvalue item;
            item["collection"] = col.name;
            item["melt_total"] = cents_to_string(valuation.total_cents);
            item["rows_written"] = written.value();
            results.push_back(std::move(item));
        }

        crow::json::wvalue out;
        out["results"] = std::move(results);
        out["rows_written"] = rows_written;

        crow::response res{out};
        res.code = 201;
        return res;
    }

    auto snapshot_history(int64_t collection_id,
                          const valuations::SnapshotRepository &snapshots) -> crow::response
    {
        auto hist_r = snapshots.history_for_collection(collection_id);
        if (!hist_r)
        {
            return to_response(hist_r.error(), "Could not load snapshot history");
        }

        auto items = crow::json::wvalue::list();
        for (const auto &row : hist_r.value())
        {
            crow::json::wvalue item;
            item["id"] = row.id;
            item["kind"] = row.kind;
            item["value"] = row.value;
            item["currency"] = row.currency;
            item["source"] = row.source;
            item["captured_at"] = row.captured_at;
            items.push_back(std::move(item));
        }

        crow::json::wvalue out;
        out["history"] = std::move(items);
        return crow::response{out};
    }

}
