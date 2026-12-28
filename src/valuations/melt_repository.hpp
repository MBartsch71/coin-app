#ifndef COINAPP_VALUATIONS_MELT_REPOSITORY_HPP
#define COINAPP_VALUATIONS_MELT_REPOSITORY_HPP

#include "valuations/melt.hpp"
#include "repository_error.hpp"
#include <expected>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace valuations
{

    using repository::RepositoryError;

    class MeltRepository
    {
    public:
        explicit MeltRepository(std::string connection_string);

        // All coins of the collection with melt-relevant catalog data.
        // NotFound when the collection id is absent.
        auto collection_coins(int64_t collection_id) const
            -> std::expected<std::pair<std::string, std::vector<CoinMelt>>,
                             RepositoryError>;

        // Latest sample per metal: metal -> price_per_g.
        auto latest_spot_by_metal() const
            -> std::expected<std::vector<std::pair<std::string, double>>,
                             RepositoryError>;

    private:
        std::string connection_string_;
    };

}

#endif // COINAPP_VALUATIONS_MELT_REPOSITORY_HPP
