#ifndef COINAPP_COINS_COINS_HPP
#define COINAPP_COINS_COINS_HPP

#include <cstdint>
#include <optional>
#include <string>

namespace coins {

    struct Coin {
        int64_t                     id;
        std::string                 title; //COALESCE (title_override, catalog title)
        std::optional<std::string>  collection; //colection_name
        std::optional<int>          year;
        std::optional<std::string>  grade;
        int                         quantity;
    };
}

#endif // COINAPP_COINS_COINS_HPP