#include "valuations/melt_repository.hpp"
#include <pqxx/pqxx>
#include <iostream>
#include <utility>

namespace valuations
{

    MeltRepository::MeltRepository(std::string connection_string)
        : connection_string_{std::move(connection_string)} {}

    auto MeltRepository::collection_coins(int64_t collection_id) const
        -> std::expected<std::pair<std::string, std::vector<CoinMelt>>, RepositoryError>
    {
        try
        {
            pqxx::connection conn{connection_string_};
            pqxx::work tx{conn};

            auto head = tx.exec(
                pqxx::zview{"SELECT name FROM collections WHERE id = $1"},
                pqxx::params{collection_id});
            if (head.empty())
            {
                return std::unexpected{RepositoryError::NotFound};
            }
            const std::string name = head.front()["name"].c_str();

            auto rows = tx.exec(
                pqxx::zview{
                    "SELECT c.id, COALESCE(c.title_override, ce.title) AS title, "
                    "       ce.primary_metal::text AS metal, ce.fine_weight_g "
                    "FROM coins c "
                    "LEFT JOIN catalog_entries ce ON c.catalog_entry_id = ce.id "
                    "WHERE c.collection_id = $1 "
                    "ORDER BY c.id"},
                pqxx::params{collection_id});

            std::vector<CoinMelt> coins;
            coins.reserve(rows.size());
            for (const auto &row : rows)
            {
                coins.push_back(CoinMelt{
                    .id = row["id"].as<int64_t>(),
                    .title = row["title"].c_str(),
                    .metal = row["metal"].is_null()
                                 ? std::string{}
                                 : std::string{row["metal"].c_str()},
                    .fine_weight_g = row["fine_weight_g"].is_null()
                                         ? std::nullopt
                                         : std::optional<double>{row["fine_weight_g"].as<double>()},
                });
            }

            return std::make_pair(std::move(name), std::move(coins));
        }
        catch (const pqxx::broken_connection &)
        {
            return std::unexpected{RepositoryError::ConnectionFailed};
        }
        catch (const std::exception &e)
        {
            std::cerr << "collection coins failed: " << e.what() << '\n';
            return std::unexpected{RepositoryError::QueryFailed};
        }
    }

    auto MeltRepository::latest_spot_by_metal() const
        -> std::expected<std::vector<std::pair<std::string, double>>, RepositoryError>
    {
        try
        {
            pqxx::connection conn{connection_string_};
            pqxx::work tx{conn};

            // DISTINCT ON: one row per metal, the newest sample wins.
            auto rows = tx.exec(
                "SELECT DISTINCT ON (metal) "
                "       metal::text AS metal, price_per_g "
                "FROM spot_prices "
                "ORDER BY metal, fetched_at DESC");

            std::vector<std::pair<std::string, double>> out;
            out.reserve(rows.size());
            for (const auto &row : rows)
            {
                out.emplace_back(row["metal"].c_str(),
                                 row["price_per_g"].as<double>());
            }
            return out;
        }
        catch (const pqxx::broken_connection &)
        {
            return std::unexpected{RepositoryError::ConnectionFailed};
        }
        catch (const std::exception &e)
        {
            std::cerr << "latest spot failed: " << e.what() << '\n';
            return std::unexpected{RepositoryError::QueryFailed};
        }
    }

}
