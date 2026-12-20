#include <crow.h>
#include "config/app_config.hpp"
#include "collections/collection_repository.hpp"
#include "web/collection_handlers.hpp"

int main() {
    auto config = config::EnvironmentLoader::load();
    collections::CollectionRepository repo{static_cast<std::string>(config)};
    
    crow::SimpleApp app;

    CROW_ROUTE(app, "/health")
    ([]() {
        return "OK";
    });

    CROW_ROUTE(app, "/api/collections")
    ([&repo]() {
        return web::list_collections(repo);
    });

    CROW_ROUTE(app, "/api/collections").methods(crow::HTTPMethod::Post)
    ([&repo](const crow::request& req) {
        return web::create_collection(req, repo);
    });

    app.port(config.web_port).multithreaded().run();
}