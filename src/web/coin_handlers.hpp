#ifndef COINAPP_WEB_COIN_HANDLERS_HPP
#define COINAPP_WEB_COIN_HANDLERS_HPP

#include "coins/coin_repository.hpp"
#include <crow.h>

namespace web {

    // GET /api/coins -> JSON {"coins": [...]} or 500/503
    auto list_coins(const coins::CoinRepository& repo) -> crow::response;
    
    // POST /api/coins -> 201 + {"id": n}, 400 on contract violation
    auto create_coin(const crow::request& req, const coins::CoinRepository& repo)
        -> crow::response;
}

#endif  // COINAPP_WEB_COIN_HANDLERS_HPP