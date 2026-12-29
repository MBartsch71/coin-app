#ifndef COINAPP_VALUATIONS_SNAPSHOT_HPP
#define COINAPP_VALUATIONS_SNAPSHOT_HPP

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace valuations
{

    // One valuation row. Scope: exactly one of coin_id / collection_id
    // (0 = unset), mirroring the DB CHECK constraint; the write path fills
    // scope ids, the history read fills `id` with the row's own key.
    struct Snapshot
    {
        int64_t id{0};
        int64_t coin_id{0};
        int64_t collection_id{0};
        std::string kind;  // 'melt' today; 'market' later
        std::string value; // exact DECIMAL-as-text ("2643.84")
        std::string currency;
        std::string source; // 'computed:melt'
        std::string captured_at;
    };

}

#endif // COINAPP_VALUATIONS_SNAPSHOT_HPP
