#include "web/coin_form.hpp"

namespace web {

    namespace {

        auto get_string(const crow::query_string& form, const char* key)
            -> std::optional<std::string> {
                if (const char* v = form.get(key); v != nullptr && *v != '\0') {
                    return std::string{v};
                }
                return std::nullopt;
            }
        
        auto get_int64(const crow::query_string& form, const char* key)
            -> std::optional<int64_t> {
                auto v = get_string(form, key);
                if (!v) {
                    return std::nullopt;
                }
                try {
                    return std::stoll(*v);
                } catch (const std::exception&) {
                    return std::nullopt;
                }
            }
    }   // namespace

    auto parse_coin_form(const crow::query_string& form)
        -> std::expected<coins::NewCoin, std::string> {

            auto catalog_id = get_int64(form, "catalog_entry_id");
            auto title      = get_string(form, "title_override");
            auto collection = get_int64(form, "collection_id");

            if (!catalog_id && !title) {
                return std::unexpected{"catalog_entry_id or title is required"};
            }

            if (!collection) {
                return std::unexpected{"collection_id is required"};
            }

            coins::NewCoin data;
            data.catalog_entry_id   = catalog_id;
            data.title_override     = title;
            data.collection_id      = *collection;
            data.year               = get_int64(form, "year")
                                        .transform([](int64_t y) { return static_cast<int>(y); });
            data.grade              = get_string(form, "grade");
            if (auto q = get_int64(form, "quantity")) {
                data.quantity = static_cast<int>(*q);
            }

            return data;
        }
}