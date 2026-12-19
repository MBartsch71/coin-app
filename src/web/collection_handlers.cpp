#include "web/collection_handlers.hpp"

namespace web {

    auto list_collections(const collections::CollectionRepository& repo)
        -> crow::response {
        auto result = repo.list_all();
        if (!result) {
            switch (result.error()) {
                case collections::CollectionRepositoryError::ConnectionFailed:
                    return crow::response(503, "Database unavailable");
                case collections::CollectionRepositoryError::QueryFailed:
                    return crow::response(500, "Could not load collections");
                case collections::CollectionRepositoryError::InvalidData:
                    return crow::response(400, "Invalid request data");
            }
            return crow::response(500);
        }

        auto items = crow::json::wvalue::list();
        for (const auto& c : result.value()) {
            crow::json::wvalue item;
            item["id"]    = c.id;
            item["name"]  = c.name;
            item["owner"] = c.owner;
            items.push_back(std::move(item));
        }

        crow::json::wvalue out;
        out["collections"] = std::move(items);
        return crow::response{out};
    }

}
