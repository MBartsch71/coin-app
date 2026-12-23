#ifndef COINAPP_COINS_COIN_REPOSITORY_HPP
#define COINAPP_COINS_COIN_REPOSITORY_HPP

#include "coins/coin.hpp"
#include "repository_error.hpp"
#include <expected>
#include <string>
#include <vector>

namespace coins {
    
    using repository::RepositoryError;

    class CoinRepository {
        public:
            explicit CoinRepository(std::string connection_string);

            auto list_all() const
                -> std::expected<std::vector<Coin>, RepositoryError>;

        private:
            std::string connection_string_;
    };
}

#endif // COINAPP_COINS_COIN_REPOSITORY_HPP