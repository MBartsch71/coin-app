#ifndef COINAPP_WEB_PAGES_PURCHASE_PAGE_HPP
#define COINAPP_WEB_PAGES_PURCHASE_PAGE_HPP

#include <crow.h>
#include "purchases/purchase_repository.hpp"

namespace web {

// The HTML purchase overview: invoices with rollup totals
auto purchases_page(const purchases::PurchaseRepository &purchases) -> crow::response;
} // namespace web

#endif // COINAPP_WEB_PAGES_PURCHASE_PAGE_HPP