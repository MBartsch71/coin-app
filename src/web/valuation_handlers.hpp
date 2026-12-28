#ifndef COINAPP_WEB_VALUATION_HANDLERS_HPP
#define COINAPP_WEB_VALUATION_HANDLERS_HPP

#include "valuations/melt_repository.hpp"
#include <crow.h>

namespace web
{

    // GET /api/valuations/collections/<id> -> melt valuation JSON, 404 if absent
    auto melt_valuation(int64_t collection_id,
                        const valuations::MeltRepository &repo) -> crow::response;

}

#endif // COINAPP_WEB_VALUATION_HANDLERS_HPP
