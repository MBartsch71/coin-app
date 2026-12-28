#ifndef COINAPP_VALUATIONS_MELT_HPP
#define COINAPP_VALUATIONS_MELT_HPP

#include <string>
#include <optional>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace valuations
{

    // One coin as the valuation read needs it (cross-aggregate projection)
    struct CoinMelt
    {
        int64_t id;
        std::string title;
        std::string metal;
        std::optional<double> fine_weight_g;
    };

    // One met value line; nullopt when the metal has no spot sample
    struct MeltLine
    {
        int64_t coin_id;
        std::string title;
        std::string metal;
        std::optional<int64_t> melt_cents;
    };

    struct MeltValuation
    {
        std::string collection_name;
        int64_t coin_count{0};
        int64_t total_cents{0};
        std::vector<MeltLine> lines;
    };

    // melt = fine_weight_g * price_per_g, rounded half-up to cents (ADR-0013)
    // money arithmetic in integer minor units inside the domain
    auto melt_cents(double fine_weight_g, double price_per_g) -> int64_t;

    // Pure assembly: coins + latest-spot-per-metal map -> view. Coins whose
    // metal is absent from the spot map get null melt line and do NOT
    // contribute to the total (documented ruling)
    auto compute_melt_valuation(const std::string &collection_name,
                                const std::vector<CoinMelt> &coins,
                                const std::unordered_map<std::string, double> &latest_spot_per_g)
        -> MeltValuation;

}

#endif // COINAPP_VALUATIONS_MELT_HPP