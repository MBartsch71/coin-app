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
        -> std::expected<std::vector<Coin>, RepositoryError> {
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
                return std::unexpected{RepositoryError::ConnectionFailed};
            } catch (const std::exception& e) {
                std::cerr << "list coins failed: " << e.what() << '\n';
                return std::unexpected{RepositoryError::QueryFailed};
            } 
        }
    auto CoinRepository::add_coin(const NewCoin& data) const
        -> std::expected<int64_t, RepositoryError> {
            //XOR contract: exactly one identity source
            if (!data.catalog_entry_id && !data.title_override) {
                return std::unexpected{RepositoryError::InvalidData};
            } 

            try {
                pqxx::connection conn{connection_string_};
                pqxx::work tx{conn};

                auto row = tx.exec(
                    pqxx::zview{
                        "INSERT INTO coins "
                        "  (catalog_entry_id, title_override, collection_id, "
                        "   year, grade, quantity) "
                        "VALUES ($1, $2, $3, $4, $5, $6) RETURNING id"
                    },
                    pqxx::params{
                        data.catalog_entry_id,
                        data.title_override,
                        data.collection_id,
                        data.year,
                        data.grade,
                        data.quantity
                    }
                ).one_row();

                tx.commit();
                return row["id"].as<int64_t>();
            } catch (const pqxx::broken_connection&) {
                return std::unexpected{RepositoryError::ConnectionFailed};
            } catch (const std::exception& e) {
                std::cerr << "add coin failed: " << e.what() << '\n';
                return std::unexpected{RepositoryError::QueryFailed};
            }
        }
} 