#include "collections/collection_repository.hpp"
#include <pqxx/pqxx>
#include <iostream>
#include <utility>

namespace collections {

    CollectionRepository::CollectionRepository(std::string connection_string)
        : connection_string_{std::move(connection_string)} {}

    auto CollectionRepository::list_all() const
        -> std::expected<std::vector<Collection>, CollectionRepositoryError> {
        try {
            pqxx::connection conn{connection_string_};
            pqxx::work tx{conn};

            auto result = tx.exec(
                "SELECT id, name, owner "
                "FROM collections "
                "ORDER BY name"
            );

            std::vector<Collection> collections;
            collections.reserve(result.size());

            for (const auto& row : result) {
                collections.push_back(Collection{
                    .id    = row["id"].as<int64_t>(),
                    .name  = row["name"].c_str(),
                    .owner = row["owner"].c_str(),
                });
            }

            return collections;
        } catch (const pqxx::broken_connection&) {
            return std::unexpected{CollectionRepositoryError::ConnectionFailed};
        } catch (const std::exception& e) {
            std::cerr << "list collections failed: " << e.what() << '\n';
            return std::unexpected{CollectionRepositoryError::QueryFailed};
        }
    }

    auto CollectionRepository::add_collection(const std::string& name,
                                              const std::string& owner) const
        -> std::expected<int64_t, CollectionRepositoryError> {

            if (name.empty() || owner.empty()) {
                return std::unexpected{CollectionRepositoryError::InvalidData};
            }

            try {
                pqxx::connection conn{connection_string_};
                pqxx::work tx{conn};

                auto row = tx.exec(
                    pqxx::zview{
                        "INSERT INTO collections (name, owner) "
                        "VALUES ($1, $2) RETURNING id"
                    },
                    pqxx::params{name, owner}
                ).one_row();
                
                tx.commit();
                return row["id"].as<int64_t>();
            } catch (const pqxx::broken_connection&) {
                return std::unexpected{CollectionRepositoryError::ConnectionFailed};
            } catch (const pqxx::unique_violation&) {
                return std::unexpected{CollectionRepositoryError::Duplicate};    
            } catch (const std::exception& e) {
                std::cerr << "add collection failed: " << e.what() << '\n';
                return std::unexpected{CollectionRepositoryError::QueryFailed};
            }
        }

}
