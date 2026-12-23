#include "coins/coin_repository.hpp"
#include <pqxx/pqxx>
#include <iostream>
#include <utility>

namespace coins {

    namespace {
        template <typename T>
        std::optional<T> nullable(const pqxx::row& row, const char* column) {
            if (row[column].is_null()) {
                return std::nullopt;
            }
            return row[column].as<T>();
        }
    } // namespace

    CoinRepository::CoinRepository(std::string connection_string) 
        : connection_string_{std::move(connection_string)} {}

    auto CoinRepository::list_all() const
        -> std::expected<std::vector<Coin>, CoinRepositoryError> {
            try {
                pqxx::connection conn{connection_string_};
                pqxx::work tx{conn};

                auto result = tx.exec(
                    "SELECT c.id, "
                    "       COALESCE(c.title_override, ce.title) as title, "
                    "       col.name AS collection, "
                    "       c.year, c.grade, c.quantity "
                    "FROM coins c "
                    "LEFT JOIN catalog_entries ce ON c.catalog_entry_id = ce.id "
                    "LEFT JOIN collections col ON c.collection_id = col.id "
                    "ORDER BY c.id"
                );

                std::vector<Coin> coins;
                coins.reserve(result.size());

                for (const auto& row : result) {
                    coins.push_back(Coin{
                        .id         = row["id"].as<int64_t>(),
                        .title      = row["title"].c_str(),
                        .collection = nullable<std::string>(row, "collection"),
                        .year       = nullable<int>(row, "year"),
                        .grade      = nullable<std::string>(row, "grade"),
                        .quantity   = row["quantity"].as<int>(),
                    });
                }

                return coins;
            } catch (const pqxx::broken_connection&) {
                return std::unexpected{CoinRepositoryError::ConnectionFailed};
            } catch (const std::exception& e) {
                std::cerr << "list coins failed: " << e.what() << '\n';
                return std::unexpected{CoinRepositoryError::QueryFailed};
            } 
        }

} 