#include "web/coin_handlers.hpp"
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
    }   // namespace

    auto list_coins(const coins::CoinRepository& repo) -> crow::response {
        auto result = repo.list_all();
        if (!result) {
            return to_response(result.error(), "Could not load coins");
        }

        auto items = crow::json::wvalue::list();
        for (const auto& c : result.value()) {
            crow::json::wvalue item;
            item["id"]          = c.id;
            item["title"]       = c.title;
            item["quantity"]    = c.quantity;
            put_if_present(item, "collection",  c.collection);
            put_if_present(item, "year",        c.year);
            put_if_present(item, "grade",       c.grade);
            items.push_back(std::move(item));
        }

        crow::json::wvalue out;
        out["coins"] = std::move(items);
        return crow::response{out};
    }
}