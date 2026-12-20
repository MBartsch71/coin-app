#include "web/collection_handlers.hpp"

#include <optional>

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

    namespace {

        // Empty string and absent are the same thing (ADR-0012 pattern)
        auto get_nonempty(const crow::query_string& form, const char* key)
            -> std::optional<std::string> {
                if (const char* v = form.get(key); v != nullptr && *v != '\0') {
                    return std::string{v};
                }
                return std::nullopt;
            }
    } // namespace

    auto create_collection(const crow::request& req,
                           const collections::CollectionRepository& repo)
        -> crow::response {
            
            auto form = req.get_body_params();
            auto name = get_nonempty(form, "name");
            auto owner = get_nonempty(form, "owner");

            if (!name || !owner) {
                return crow::response(400, "name and owner are required");
            }

            auto result = repo.add_collection(*name, *owner);
            if (!result) {
                switch (result.error()) {
                    case collections::CollectionRepositoryError::ConnectionFailed:
                        return crow::response(503, "Database unavailable");
                    case collections::CollectionRepositoryError::InvalidData:
                        return crow::response(400, "Invalid collection data");
                    case collections::CollectionRepositoryError::QueryFailed:
                        return crow::response(500, "Could not create collection");
                }
                return crow::response(500);
            }

            crow::json::wvalue out;
            out["id"] = result.value();

            crow::response res{out};
            res.code = 201;
            return res;
        }
}
