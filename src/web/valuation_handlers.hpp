#ifndef COINAPP_WEB_VALUATION_HANDLERS_HPP
#define COINAPP_WEB_VALUATION_HANDLERS_HPP

#include "collections/collection_repository.hpp"
#include "valuations/melt_repository.hpp"
#include "valuations/snapshot_repository.hpp"
#include <crow.h>

namespace web
{

    // GET /api/valuations/collections/<id> -> melt valuation JSON, 404 if absent
    auto melt_valuation(int64_t collection_id,
                        const valuations::MeltRepository &repo) -> crow::response;

    // POST /api/valuations/snapshots -> compute melt for every collection,
    // persist coin + collection rows, 201 with per-collection totals
    auto create_snapshots(const collections::CollectionRepository &collections,
                          const valuations::MeltRepository &melt,
                          const valuations::SnapshotRepository &snapshots) -> crow::response;

    // GET /api/valuations/history/collections/id> -> snapshots latest-first
    auto snapshot_history(int64_t collection_id,
                          const valuations::SnapshotRepository &snapshots) -> crow::response;

}

#endif // COINAPP_WEB_VALUATION_HANDLERS_HPP
