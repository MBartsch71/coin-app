#ifndef COINAPP_CATALOG_CATALOG_HPP
#define COINAPP_CATALOG_CATALOG_HPP

#include <cstdint>
#include <optional>
#include <string>

namespace catalog {

    // Read projection of a catalog_entries row.
    // Not the schema in C++ clothing - only what the read path uses (ADR-0001)
    struct Catalog {
        int64_t                     id;
        std::string                 title;
        std::optional<std::string>  country;
        std::optional<std::string>  primary_metal;
        std::optional<double>       fineness;
        std::optional<double>       gross_weight_g;
        std::optional<double>       fine_weight_g;
        std::optional<std::string>  mint;
    };
}

#endif //COINAPP_CATALOG_CATALOG_HPP