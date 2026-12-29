#ifndef COINAPP_WEB__CATALOG_HANDLERS_HPP
#define COINAPP_WEB_CATALOG_HANDLERS_HPP

#include "catalog/catalog_repository.hpp"
#include <crow.h>

namespace web {

// GET /api/catalog -> JSON {"catalog": [...]} or 500/503
auto list_catalog(const catalog::CatalogRepository &repo) -> crow::response;
} // namespace web

#endif // COINAPP_WEB_CATALOG_HANDLERS