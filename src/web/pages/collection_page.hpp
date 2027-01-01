#ifndef COINAPP_WEB_PAGES_COLLECTION_PAGE_HPP
#define COINAPP_WEB_PAGES_COLLECTION_PAGE_HPP

#include <crow.h>
#include "collections/collection_repository.hpp"

namespace web {

// The HTML collections overview
auto collections_page(const collections::CollectionRepository &collections) -> crow::response;
} // namespace web

#endif // COINAPP_WEB_PAGES_COLLECTION_PAGE_HPP