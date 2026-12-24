#ifndef COINAPP_WEB_COIN_FORM_HPP
#define COINAPP_WEB_COIN_FORM_HPP

#include "coins/coin.hpp"
#include <crow.h>
#include <expected>
#include <string>

namespace web {

    // Pure form-encoded body -> domain input mapping
    // The XOR contract errors are human-readable and become the 400 body
    auto parse_coin_form(const crow::query_string& form)
        -> std::expected<coins::NewCoin, std::string>;

}

#endif  // COINAPP_WEB_COIN_FORM_HPP