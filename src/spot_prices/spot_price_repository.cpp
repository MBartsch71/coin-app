#include "spot_prices/spot_price_repository.hpp"
#include <pqxx/pqxx>
#include <iostream>
#include <utility>

namespace spot_prices
{

    SpotPriceRepository::SpotPriceRepository(std::string connection_string)
        : connection_string_{std::move(connection_string)} {}

    auto SpotPriceRepository::list_all() const
        -> std::expected<std::vector<SpotPrice>, RepositoryError>
    {

        try
        {
            pqxx::connection conn{connection_string_};
            pqxx::work tx{conn};

            // ::text casts carry the exact DECIMAL value across the wire
            // (ADR-0013 implementation: no float round-trip)
            auto result = tx.exec(
                "SELECT id, metal::text AS metal, currency, "
                "       price_per_oz::text AS price_per_oz, "
                "       price_per_g::text AS price_per_g, "
                "       source, fetched_at::text AS fetched_at "
                "FROM spot_prices "
                "ORDER BY fetched_at DESC, id DESC");

            std::vector<SpotPrice> samples;
            samples.reserve(result.size());

            for (const auto &row : result)
            {
                samples.push_back(SpotPrice{
                    .id = row["id"].as<int64_t>(),
                    .metal = row["metal"].c_str(),
                    .currency = row["currency"].c_str(),
                    .price_per_oz = row["price_per_oz"].c_str(),
                    .price_per_g = row["price_per_g"].c_str(),
                    .source = row["source"].c_str(),
                    .fetched_at = row["fetched_at"].c_str(),
                });
            }

            return samples;
        }
        catch (const pqxx::broken_connection &)
        {
            return std::unexpected{RepositoryError::ConnectionFailed};
        }
        catch (const std::exception &e)
        {
            std::cerr << "list spot prices failed: " << e.what() << '\n';
            return std::unexpected{RepositoryError::QueryFailed};
        }
    }

    auto SpotPriceRepository::add_sample(const NewSpotPrice &sample) const
        -> std::expected<int64_t, RepositoryError>
    {

        if (sample.metal.empty() || sample.currency.empty() || sample.source.empty())
        {
            return std::unexpected{RepositoryError::InvalidData};
        }

        try
        {
            pqxx::connection conn{connection_string_};
            pqxx::work tx{conn};

            auto row = tx.exec(
                             pqxx::zview{
                                 "INSERT INTO spot_prices "
                                 "       (metal, currency, price_per_oz, price_per_g, source) "
                                 "VALUES ($1::metal_type, $2, $3, $4, $5) RETURNING id"},
                             pqxx::params{
                                 sample.metal,
                                 sample.currency,
                                 sample.price_per_oz,
                                 sample.price_per_g,
                                 sample.source})
                           .one_row();

            tx.commit();
            return row["id"].as<int64_t>();
        }
        catch (const pqxx::broken_connection &)
        {
            return std::unexpected{RepositoryError::ConnectionFailed};
        }
        catch (const pqxx::data_exception &e)
        {
            // metal string outside the enum_Map -> contract violation, not a 500
            std::cerr << "add spot price rejected: " << e.what() << '\n';
            return std::unexpected{RepositoryError::InvalidData};
        }
        catch (const std::exception &e)
        {
            std::cerr << "add spot price failed: " << e.what() << '\n';
            return std::unexpected{RepositoryError::QueryFailed};
        }
    }
}