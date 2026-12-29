#include "web/spot_json.hpp"
#include "web/json_access.hpp"
#include <crow.h>

namespace web
{

    auto parse_spot_json(std::string_view body)
        -> std::expected<spot_prices::NewSpotPrice, std::string>
    {

        auto node = crow::json::load(std::string{body});
        if (!node || node.t() != crow::json::type::Object)
        {
            return std::unexpected{"body must be a JSON object: {...}"};
        }

        auto metal = json_string(node, "metal");
        auto currency = json_string(node, "currency");
        auto source = json_string(node, "source");

        if (!metal)
            return std::unexpected{"metal is required"};
        if (!currency)
            return std::unexpected{"currency is required"};
        if (!source)
            return std::unexpected{"source is required"};

        spot_prices::NewSpotPrice sample;
        sample.metal = *metal;
        sample.currency = *currency;
        sample.source = *source;

        if (auto oz = json_double(node, "price_per_oz"))
        {
            if (*oz < 0.0)
                return std::unexpected{"price_per_oz must not be negative"};
            sample.price_per_oz = *oz;
        }
        else
        {
            return std::unexpected{"price_per_oz is required"};
        }

        if (auto g = json_double(node, "price_per_g"))
        {
            if (*g < 0.0)
                return std::unexpected{"price_per_g must not be negative"};
            sample.price_per_g = *g;
        }
        else
        {
            return std::unexpected{"price_per_g is required"};
        }

        return sample;
    }
}