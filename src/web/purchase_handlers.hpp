#ifndef COINAPP_WEB_PURCHASE_HANDLERS_HPP
#define COINAPP_WEB_PURCHASE_HANDLERS_HPP

#include "purchases/purchase_repository.hpp"
#include <crow.h>

namespace web
{

    // POST /api/purchases -> 201 + {"id": n}, 400 on contract violation
    auto create_purchase(const crow::request &req,
                         const purchases::PurchaseRepository &repo) -> crow::response;

}

#endif // COINAPP_WEB_PURCHASE_HANDLERS_HPP
