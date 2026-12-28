#ifndef COINAPP_SPOT_PRICES_SPOT_PRICE_HPP
#define COINAPP_SPOT_PRICES_SPOT_PRICE_HPP

#include <cstdint>
#include <string>

namespace spot_prices
{

    // Read projection: prices travel as exact strings (ADR-0013; 6-decimal
    // scale harmonized in schema 03)
    struct SpotPrice
    {
        int64_t id;
        std::string metal;
        std::string currency;
        std::string price_per_oz;
        std::string price_per_g;
        std::string source;
        std::string fetched_at;
    };

    // Write-side input: ome manually recorded sample (external sync later)
    struct NewSpotPrice
    {
        std::string metal;
        std::string currency;
        double price_per_oz{0.0};
        double price_per_g{0.0};
        std::string source;
    };
}

#endif // COINAPP_SPOT_PRICES_SPOT_PRICE_HPP