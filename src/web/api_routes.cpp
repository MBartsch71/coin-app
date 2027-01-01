#include "web/api_routes.hpp"
#include "web/handlers/catalog_handlers.hpp"
#include "web/handlers/coin_handlers.hpp"
#include "web/handlers/collection_handlers.hpp"
#include "web/handlers/purchase_handlers.hpp"
#include "web/handlers/spot_handlers.hpp"
#include "web/handlers/valuation_handlers.hpp"

namespace web {

void register_api_routes(crow::SimpleApp &app, const Repositories &repos) {

    CROW_ROUTE(app, "/api/collections")
    ([&repos]() { return web::list_collections(repos.collections); });

    CROW_ROUTE(app, "/api/collections")
        .methods(crow::HTTPMethod::Post)([&repos](const crow::request &req) {
            return web::create_collection(req, repos.collections);
        });

    CROW_ROUTE(app, "/api/catalog")([&repos]() { return web::list_catalog(repos.catalog); });

    CROW_ROUTE(app, "/api/coins")([&repos]() { return web::list_coins(repos.coins); });

    CROW_ROUTE(app, "/api/coins")
        .methods(crow::HTTPMethod::Post)(
            [&repos](const crow::request &req) { return web::create_coin(req, repos.coins); });

    CROW_ROUTE(app, "/api/purchases")([&repos]() { return web::list_purchases(repos.purchases); });

    CROW_ROUTE(app, "/api/purchases")
        .methods(crow::HTTPMethod::Post)([&repos](const crow::request &req) {
            return web::create_purchase(req, repos.purchases);
        });

    CROW_ROUTE(app, "/api/purchases/<int>")(
        [&repos](int id) { return web::get_purchase(id, repos.purchases); });

    CROW_ROUTE(app,
               "/api/spot_prices")([&repos]() { return web::list_spot_prices(repos.spot_prices); });

    CROW_ROUTE(app, "/api/spot_prices")
        .methods(crow::HTTPMethod::Post)([&repos](const crow::request &req) {
            return web::create_spot_price(req, repos.spot_prices);
        });

    CROW_ROUTE(app, "/api/valuations/collections/<int>")(
        [&repos](int id) { return web::melt_valuation(id, repos.melts); });

    CROW_ROUTE(app, "/api/valuations/snapshots")
        .methods(crow::HTTPMethod::Post)([&repos](const crow::request &) {
            return web::create_snapshots(repos.collections, repos.melts, repos.snapshots);
        });

    CROW_ROUTE(app, "/api/valuations/history/collections/<int>")(
        [&repos](int id) { return web::snapshot_history(id, repos.snapshots); });
}
} // namespace web