#include "valuations/snapshot_repository.hpp"
#include <pqxx/pqxx>
#include <iostream>
#include <utility>

namespace valuations
{

    SnapshotRepository::SnapshotRepository(std::string connection_string)
        : connection_string_{std::move(connection_string)} {}

    auto SnapshotRepository::save_snapshots(const std::vector<Snapshot> &rows) const
        -> std::expected<int64_t, RepositoryError>
    {
        try
        {
            pqxx::connection conn{connection_string_};
            pqxx::work tx{conn};

            int64_t written = 0;
            for (const auto &row : rows)
            {
                tx.exec(
                    pqxx::zview{
                        "INSERT INTO valuations "
                        "    (coin_id, collection_id, kind, value, currency, source) "
                        "VALUES ($1, $2, $3::valuation_kind, $4, $5, $6)"},
                    pqxx::params{
                        row.coin_id == 0
                            ? std::nullopt
                            : std::optional<int64_t>{row.coin_id},
                        row.collection_id == 0
                            ? std::nullopt
                            : std::optional<int64_t>{row.collection_id},
                        row.kind,
                        row.value,
                        row.currency,
                        row.source});
                ++written;
            }

            tx.commit();
            return written;
        }
        catch (const pqxx::broken_connection &)
        {
            return std::unexpected{RepositoryError::ConnectionFailed};
        }
        catch (const std::exception &e)
        {
            std::cerr << "save snapshots failed: " << e.what() << '\n';
            return std::unexpected{RepositoryError::QueryFailed};
        }
    }

    auto SnapshotRepository::history_for_collection(int64_t collection_id) const
        -> std::expected<std::vector<Snapshot>, RepositoryError>
    {
        try
        {
            pqxx::connection conn{connection_string_};
            pqxx::work tx{conn};

            auto head = tx.exec(
                pqxx::zview{"SELECT id FROM collections WHERE id = $1"},
                pqxx::params{collection_id});
            if (head.empty())
            {
                return std::unexpected{RepositoryError::NotFound};
            }

            auto rows = tx.exec(
                pqxx::zview{
                    "SELECT id, kind::text AS kind, value::text AS value, "
                    "       currency, source, captured_at::text AS captured_at "
                    "FROM valuations "
                    "WHERE collection_id = $1 "
                    "ORDER BY captured_at DESC, id DESC"},
                pqxx::params{collection_id});

            std::vector<Snapshot> out;
            out.reserve(rows.size());
            for (const auto &row : rows)
            {
                out.push_back(Snapshot{
                    .id = row["id"].as<int64_t>(),
                    .coin_id = 0,
                    .collection_id = collection_id,
                    .kind = row["kind"].c_str(),
                    .value = row["value"].c_str(),
                    .currency = row["currency"].c_str(),
                    .source = row["source"].is_null()
                                  ? std::string{}
                                  : std::string{row["source"].c_str()},
                    .captured_at = row["captured_at"].c_str(),
                });
            }
            return out;
        }
        catch (const pqxx::broken_connection &)
        {
            return std::unexpected{RepositoryError::ConnectionFailed};
        }
        catch (const std::exception &e)
        {
            std::cerr << "snapshot history failed: " << e.what() << '\n';
            return std::unexpected{RepositoryError::QueryFailed};
        }
    }

}
