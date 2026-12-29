#ifndef COINAPP_COLLECTIONS_COLLECTION_HPP
#define COINAPP_COLLECTIONS_COLLECTION_HPP

#include <cstdint>
#include <string>

namespace collections {

struct Collection {
    int64_t id;
    std::string name;
    std::string owner;
};

} // namespace collections

#endif // COINAPP_COLLECTIONS_COLLECTION_HPP
