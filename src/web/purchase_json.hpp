#ifndef COINAPP_WEB_PURCHASE_JSON_HPP
#define COINAPP_WEB_PURCHASE_JSON_HPP

#include "purchases/purchase.hpp"
#include <expected>
#include <string>
#include <string_view>

namespace web {

// Pure JSON body -> domain input mapping (ADR-0012)
//  COntract vialoation come back as human-readable strings -> 400 body
auto parse_purchase_json(std::string_view body)
    -> std::expected<purchases::NewPurchase, std::string>;
} // namespace web

#endif // COINAPP_WEB_PURCAHSE_JSON_HPP