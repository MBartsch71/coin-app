#ifndef COINAPP_WEB_SPOT_JSON_HPP
#define COINAPP_WEB_SPOT_JSON_HPP

#include "spot_prices/spot_price.hpp"
#include <expected>
#include <string>
#include <string_view>

namespace web {

// Pure JSON body -> domain input mapping (ADR-0012)
auto parse_spot_json(std::string_view body)
    -> std::expected<spot_prices::NewSpotPrice, std::string>;
} // namespace web

#endif // COINAPP_WEB_SPOT_JSON_HPP