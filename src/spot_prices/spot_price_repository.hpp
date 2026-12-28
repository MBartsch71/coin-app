#ifndef COINAPP_SPOT_PRICES_SPOT_PRICE_REPOSITORY_HPP
#define COINAPP_SPOT_PRICES_SPOT_PRICE_REPOSITORY_HPP

#include "spot_prices/spot_price.hpp"
#include "repository_error.hpp"
#include <expected>
#include <string>
#include <vector>

namespace spot_prices
{

    using repository::RepositoryError;

    class SpotPriceRepository
    {
    public:
        explicit SpotPriceRepository(std::string connection_string);

        auto list_all() const
            -> std::expected<std::vector<SpotPrice>, RepositoryError>;

        // Guarded INSERT; enum-violating metal or empty source -> InvalidData
        auto add_sample(const NewSpotPrice &sample) const
            -> std::expected<int64_t, RepositoryError>;

    private:
        std::string connection_string_;
    };

}

#endif // COINAPP_SPOT_PRICES_SPOT_PRICE_REPOSITORY_HPP