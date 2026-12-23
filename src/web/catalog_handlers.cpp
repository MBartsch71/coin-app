#include "web/catalog_handlers.hpp"
#include "web/error_mapping.hpp"

namespace web {

    namespace {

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