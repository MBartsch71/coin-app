#include <crow.h>
#include "config/app_config.hpp"

int main() {
    auto config = config::EnvironmentLoader::load();
    crow::SimpleApp app;

    CROW_ROUTE(app, "/health")
    ([]() {
        return "OK";
    });

    app.port(config.web_port).multithreaded().run();
}