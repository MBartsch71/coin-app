#ifndef COINAPP_COLLECTIONS_COLLECTION_REPOSITORY_HPP
#define COINAPP_COLLECTIONS_COLLECTION_REPOSITORY_HPP

#include "collections/collection.hpp"
#include <expected>
#include <string>
#include <vector>

namespace collections {

    enum class CollectionRepositoryError {
        ConnectionFailed,
        InvalidData,
        QueryFailed,
        Duplicate
    };

    class CollectionRepository {
        public:
            explicit CollectionRepository(std::string connection_string);

            auto list_all() const
                -> std::expected<std::vector<Collection>, CollectionRepositoryError>;

            auto add_collection(const std::string& name, const std::string& owner) const 
                -> std::expected<int64_t, CollectionRepositoryError>;
            

        private:
            std::string connection_string_;
    };

}

#endif // COINAPP_COLLECTIONS_COLLECTION_REPOSITORY_HPP
