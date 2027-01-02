#include "web/pages/page_routes.hpp"
#include "web/pages/coin_page.hpp"
#include "web/pages/collection_page.hpp"
#include "web/pages/purchase_page.hpp"

// CMAKE supplies the absolute path (source dir).
// The fallback only covers builds that forget to; relative paths break under e2e (binary runs from
// /build)
#ifndef COINAPP_TEMPLATE_DIR
#define COINAPP_TEMPLATE_DIR "templates"
#endif

namespace web {
void register_pages(crow::SimpleApp &app, const Repositories &repos) {
    auto template_base = std::string{COINAPP_TEMPLATE_DIR};
    if (!template_base.ends_with("/")) {
        template_base += "/";
    }
    crow::mustache::set_global_base(template_base);

    CROW_ROUTE(app, "/collections")([&repos]() { return collections_page(repos.collections); });

    CROW_ROUTE(app, "/coins")([&repos]() { return coins_page(repos.coins); });

    CROW_ROUTE(app, "/purchases")([&repos]() { return purchases_page(repos.purchases); });
}
} // namespace web