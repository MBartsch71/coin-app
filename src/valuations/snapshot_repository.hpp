#ifndef COINAPP_VALUATIONS_SNAPSHOT_REPOSITORY_HPP
#define COINAPP_VALUATIONS_SNAPSHOT_REPOSITORY_HPP

#include "valuations/snapshot.hpp"
#include "repository_error.hpp"
#include <expected>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace valuations
{

    using repository::RepositoryError;

    class SnapshotRepository
    {
    public:
        explicit SnapshotRepository(std::string connection_string);

        // One transactional unit: all rows for one collection's compute pass.
        auto save_snapshots(const std::vector<Snapshot> &rows) const
            -> std::expected<int64_t, RepositoryError>;

        // Latest-first history of collection-scoped rows.
        // NotFound when the collection id is absent.
        auto history_for_collection(int64_t collection_id) const
            -> std::expected<std::vector<Snapshot>, RepositoryError>;

    private:
        std::string connection_string_;
    };

}

#endif // COINAPP_VALUATIONS_SNAPSHOT_REPOSITORY_HPP
