#ifndef COINAPP_WEB_SPOT_HANDLERS_HPP
#define COINAPP_WEB_SPOT_HANDLERS_HPP

#include "spot_prices/spot_price_repository.hpp"
#include <crow.h>

namespace web {

    // GET /api/spot_prices -> JSON {"spot_prices": [...]} or 500/503
    auto list_spot_prices(const spot_prices::SpotPriceRepository& repo) -> crow::response;

    // POST /api/spot_prices -> 201 + {"id": n}, 400 on contract violation
    auto create_spot_price(const crow::request& req,
                           const spot_prices::SpotPriceRepository& repo) -> crow::response;

}

#endif // COINAPP_WEB_SPOT_HANDLERS_HPP
