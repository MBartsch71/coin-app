#ifndef COINAPP_WEB_COLLECTION_HANDLERS_HPP
#define COINAPP_WEB_COLLECTION_HANDLERS_HPP

#include "collections/collection_repository.hpp"
#include <crow.h>

namespace web {

    // GET /api/collections -> JSON {"collections": [...]} or 500/503
    auto list_collections(const collections::CollectionRepository& repo)
        -> crow::response;

    auto create_collection(const crow::request& req,
                           const collections::CollectionRepository& repo)
        -> crow::response;

}

#endif // COINAPP_WEB_COLLECTION_HANDLERS_HPP
