#include "valuations/melt.hpp"
#include <cmath>

namespace valuations
{

    auto melt_cents(double fine_weight_g, double price_per_g) -> int64_t
    {

        // std::llround: halfway cases away from zero (documented: half-up for positive money).
        return std::llround(fine_weight_g * price_per_g * 100.00);
    }

    auto compute_melt_valuation(const std::string &collection_name,
                                const std::vector<CoinMelt> &coins,
                                const std::unordered_map<std::string, double> &latest_spot_per_g)
        -> MeltValuation
    {

        MeltValuation out;
        out.collection_name = collection_name;
        out.coin_count = static_cast<int64_t>(coins.size());

        for (const auto &coin : coins)
        {
            MeltLine line{
                .coin_id = coin.id,
                .title = coin.title,
                .metal = coin.metal,
                .melt_cents = std::nullopt,
            };

            if (coin.fine_weight_g)
            {
                if (const auto spot = latest_spot_per_g.find(coin.metal);
                    spot != latest_spot_per_g.end())
                {
                    line.melt_cents = melt_cents(*coin.fine_weight_g, spot->second);
                }
            }

            if (line.melt_cents)
            {
                out.total_cents += *line.melt_cents;
            }
            out.lines.push_back(std::move(line));
        }
        return out;
    }
}