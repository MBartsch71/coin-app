#include "web/spot_json.hpp"
#include <crow.h>

namespace web
{

    namespace
    {

        auto get_string(const crow::json::rvalue &node, const char *key)
            -> std::optional<std::string>
        {

            if (!node.has(key) || node[key].t() == crow::json::type::Null)
            {
                return std::nullopt;
            }
            return std::string{node[key].s()};
        }

        auto get_double(const crow::json::rvalue &node, const char *key)
            -> std::optional<double>
        {

            if (!node.has(key) || node[key].t() == crow::json::type::Null)
            {
                return std::nullopt;
            }
            return node[key].d();
        }
    } // namespace

    auto parse_spot_json(std::string_view body)
        -> std::expected<spot_prices::NewSpotPrice, std::string>
    {

        auto node = crow::json::load(std::string{body});
        if (!node || node.t() != crow::json::type::Object)
        {
            return std::unexpected{"body must be a JSON object: {...}"};
        }

        auto metal = get_string(node, "metal");
        auto currency = get_string(node, "currency");
        auto source = get_string(node, "source");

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

        if (auto oz = get_double(node, "price_per_oz"))
        {
            if (*oz < 0.0)
                return std::unexpected{"price_per_oz must not be negative"};
            sample.price_per_oz = *oz;
        }
        else
        {
            return std::unexpected{"price_per_oz is required"};
        }

        if (auto g = get_double(node, "price_per_g"))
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