#ifndef COINAPP_WEB_API_ROUTES_HPP
#define COINAPP_WEB_API_ROUTES_HPP

#include "web/repositories.hpp"
#include <crow.h>

namespace web {
// The JSON API: every /api/* route, wired against the repositories
void register_api_routes(crow::SimpleApp &app, const Repositories &repos);

} // namespace web

#endif // COINAPP_WEB_API_ROUTES_HPP