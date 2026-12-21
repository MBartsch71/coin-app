#include "web/catalog_handlers.hpp"

namespace web {

    namespace {

        auto to_response(catalog::CatalogRepositoryError err, const char* query_msg)
            -> crow::response {
                switch (err) {
                    case catalog::CatalogRepositoryError::ConnectionFailed:
                        return crow::response(503, "Database unavailable");
                    case catalog::CatalogRepositoryError::InvalidData:
                        return crow::response(400, "Invalid request data");
                    case catalog::CatalogRepositoryError::Duplicate:
                        return crow::response(409, "Catalog entry already exists");
                    case catalog::CatalogRepositoryError::QueryFailed:
                        return crow::response(500, query_msg);
            }
            return crow::response(500);
        }

        template <typename T>
        void put_if_present(crow::json::wvalue& item, const char* key,
                            const std::optional<T>& value) {
            if (value) {
                item[key] = *value;
            }
        }
    } // namespace

    auto list_catalog(const catalog::CatalogRepository& repo) -> crow::response {
        auto result = repo.list_all();
        if (!result) {
            return to_response(result.error(), "Could not load catalog");
        }

        auto items = crow::json::wvalue::list();
        for (const auto& e : result.value()) {
            crow::json::wvalue item;
            item["id"] = e.id;
            item["title"] = e.title;
            put_if_present(item, "country", e.country); 
            put_if_present(item, "primary_metal", e.primary_metal); 
            put_if_present(item, "fineness", e.fineness); 
            put_if_present(item, "gross_weight_g", e.gross_weight_g); 
            put_if_present(item, "fine_weight_g", e.fine_weight_g); 
            put_if_present(item, "mint", e.mint);
            items.push_back(std::move(item)); 
        }

        crow::json::wvalue out;
        out["catalog"] = std::move(items);
        return crow::response{out};
    }
}