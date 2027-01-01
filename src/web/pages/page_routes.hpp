#ifndef COINAPP_WEB_PAGES_PAGE_ROUTES_HPP
#define COINAPP_WEB_PAGES_PAGE_ROUTES_HPP

#include <crow.h>
#include "web/repositories.hpp"

namespace web {

// The browser-facing HTML surface: every page route, wired ahgainst the repositories
void register_pages(crow::SimpleApp &app, const Repositories &repos);
} // namespace web

#endif // COINAPP_WEB_PAGES_PAGE_ROUTES_HPP