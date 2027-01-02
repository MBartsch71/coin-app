#ifndef COINAPP_WEB_PAGES_COIN_PAGE_HPP
#define COINAPP_WEB_PAGES_COIN_PAGE_HPP

#include <crow.h>
#include "coins/coin_repository.hpp"

namespace web {

// The HTML coins overview: catalog title resolved, collection shown
auto coins_page(const coins::CoinRepository &coins) -> crow::response;
} // namespace web

#endif // COINAPP_WEB_PAGES_COIN_PAGE_HPP