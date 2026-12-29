#include <crow.h>
#include "config/app_config.hpp"
#include "collections/collection_repository.hpp"
#include "catalog/catalog_repository.hpp"
#include "coins/coin_repository.hpp"
#include "purchases/purchase_repository.hpp"
#include "web/collection_handlers.hpp"
#include "web/catalog_handlers.hpp"
#include "web/coin_handlers.hpp"
#include "web/purchase_handlers.hpp"
#include "web/spot_handlers.hpp"
#include "web/valuation_handlers.hpp"

int main()
{
    auto config = config::EnvironmentLoader::load();
    const std::string conn_str = static_cast<std::string>(config);

    collections::CollectionRepository collection_repo{conn_str};
    catalog::CatalogRepository catalog_repo{conn_str};
    coins::CoinRepository coin_repo{conn_str};
    purchases::PurchaseRepository purchase_repo{conn_str};
    spot_prices::SpotPriceRepository spot_repo{conn_str};
    valuations::MeltRepository melt_repo{conn_str};
    valuations::SnapshotRepository snapshot_repo{conn_str};

    crow::SimpleApp app;

    CROW_ROUTE(app, "/health")
    ([]()
     { return "OK"; });

    CROW_ROUTE(app, "/api/collections")
    ([&collection_repo]()
     { return web::list_collections(collection_repo); });

    CROW_ROUTE(app, "/api/collections").methods(crow::HTTPMethod::Post)([&collection_repo](const crow::request &req)
                                                                        { return web::create_collection(req, collection_repo); });

    CROW_ROUTE(app, "/api/catalog")([&catalog_repo]()
                                    { return web::list_catalog(catalog_repo); });

    CROW_ROUTE(app, "/api/coins")([&coin_repo]()
                                  { return web::list_coins(coin_repo); });

    CROW_ROUTE(app, "/api/coins").methods(crow::HTTPMethod::Post)([&coin_repo](const crow::request &req)
                                                                  { return web::create_coin(req, coin_repo); });

    CROW_ROUTE(app, "/api/purchases")([&purchase_repo]()
                                      { return web::list_purchases(purchase_repo); });

    CROW_ROUTE(app, "/api/purchases").methods(crow::HTTPMethod::Post)([&purchase_repo](const crow::request &req)
                                                                      { return web::create_purchase(req, purchase_repo); });

    CROW_ROUTE(app, "/api/purchases/<int>")([&purchase_repo](int id)
                                            { return web::get_purchase(id, purchase_repo); });

    CROW_ROUTE(app, "/api/spot_prices")([&spot_repo]()
                                        { return web::list_spot_prices(spot_repo); });

    CROW_ROUTE(app, "/api/spot_prices").methods(crow::HTTPMethod::Post)([&spot_repo](const crow::request &req)
                                                                        { return web::create_spot_price(req, spot_repo); });

    CROW_ROUTE(app, "/api/valuations/collections/<int>")([&melt_repo](int id)
                                                         { return web::melt_valuation(id, melt_repo); });

    CROW_ROUTE(app, "/api/valuations/snapshots").methods(crow::HTTPMethod::Post)([&collection_repo, &melt_repo, &snapshot_repo](const crow::request &)
                                                                                 { return web::create_snapshots(collection_repo, melt_repo, snapshot_repo); });

    CROW_ROUTE(app, "/api/valuations/history/collections/<int>")([&snapshot_repo](int id)
                                                                 { return web::snapshot_history(id, snapshot_repo); });
    app.port(config.web_port).multithreaded().run();
}