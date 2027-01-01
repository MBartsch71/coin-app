#include <crow.h>
#include "config/app_config.hpp"
#include "web/api_routes.hpp"
#include "web/pages/page_routes.hpp"

int main() {
    // configure
    auto config = config::EnvironmentLoader::load();
    const std::string conn_str = static_cast<std::string>(config);

    // assemble
    collections::CollectionRepository collection_repo{conn_str};
    catalog::CatalogRepository catalog_repo{conn_str};
    coins::CoinRepository coin_repo{conn_str};
    purchases::PurchaseRepository purchase_repo{conn_str};
    spot_prices::SpotPriceRepository spot_repo{conn_str};
    valuations::MeltRepository melt_repo{conn_str};
    valuations::SnapshotRepository snapshot_repo{conn_str};

    web::Repositories repositories{catalog_repo, coin_repo, collection_repo, purchase_repo,
                                   spot_repo,    melt_repo, snapshot_repo};

    crow::SimpleApp app;

    // liveness: the process answersm no dependencies
    CROW_ROUTE(app, "/health")
    ([]() { return "OK"; });

    // build the API
    web::register_api_routes(app, repositories);

    // build the UI
    web::register_pages(app, repositories);

    // serve
    app.port(config.web_port).multithreaded().run();
}