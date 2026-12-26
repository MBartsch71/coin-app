#ifndef COINAPP_WEB_PURCHASE_HANDLERS_HPP
#define COINAPP_WEB_PURCHASE_HANDLERS_HPP

#include "purchases/purchase_repository.hpp"
#include <crow.h>

namespace web
{

    // POST /api/purchases -> 201 + {"id": n}, 400 on contract violation
    auto create_purchase(const crow::request &req,
                         const purchases::PurchaseRepository &repo) -> crow::response;

    // GET /api/purchases -> JSON {"purchase": [...]} or 500/503
    auto list_purchases(const purchases::PurchaseRepository &repo) -> crow::response;

}

#endif // COINAPP_WEB_PURCHASE_HANDLERS_HPP
