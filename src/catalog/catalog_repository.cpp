#include "catalog/catalog_repository.hpp"
#include <pqxx/pqxx>
#include <iostream>
#include <utility>

namespace catalog {

    namespace {

        // NULL -> nullopt, in one place. row.as<T> does the type conversion.
        template <typename T>
        std::optional<T> nullable(const pqxx::row& row, const char* column) {
            if (row[column].is_null()) {
                return std::nullopt;
            }
            return row[column].as<T>();
        }

    } // namespace

    CatalogRepository::CatalogRepository(std::string connection_string)
        : connection_string_{std::move(connection_string)} {}

    auto CatalogRepository::list_all() const
        -> std::expected<std::vector<Catalog>, CatalogRepositoryError> {
        try {
            pqxx::connection conn{connection_string_};
            pqxx::work tx{conn};

            auto result = tx.exec(
                "SELECT id, title, country, "
                "       primary_metal::text AS primary_metal, "
                "       fineness, gross_weight_g, fine_weight_g, mint "
                "FROM catalog_entries "
                "ORDER BY title"
            );

            std::vector<Catalog> entries;
            entries.reserve(result.size());

            for (const auto& row : result) {
                entries.push_back(Catalog{
                    .id            = row["id"].as<int64_t>(),
                    .title         = row["title"].c_str(),
                    .country       = nullable<std::string>(row, "country"),
                    .primary_metal = nullable<std::string>(row, "primary_metal"),
                    .fineness      = nullable<double>(row, "fineness"),
                    .gross_weight_g = nullable<double>(row, "gross_weight_g"),
                    .fine_weight_g = nullable<double>(row, "fine_weight_g"),
                    .mint          = nullable<std::string>(row, "mint"),
                });
            }

            return entries;
        } catch (const pqxx::broken_connection&) {
            return std::unexpected{CatalogRepositoryError::ConnectionFailed};
        } catch (const std::exception& e) {
            std::cerr << "list catalog entries failed: " << e.what() << '\n';
            return std::unexpected{CatalogRepositoryError::QueryFailed};
        }
    }

}
