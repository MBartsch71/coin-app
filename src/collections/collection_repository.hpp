#ifndef COINAPP_COLLECTIONS_COLLECTION_REPOSITORY_HPP
#define COINAPP_COLLECTIONS_COLLECTION_REPOSITORY_HPP

#include "collections/collection.hpp"
#include "repository_error.hpp"
#include <expected>
#include <string>
#include <vector>

namespace collections {

    using repository::RepositoryError;

    class CollectionRepository {
        public:
            explicit CollectionRepository(std::string connection_string);

            auto list_all() const
                -> std::expected<std::vector<Collection>, RepositoryError>;

            auto add_collection(const std::string& name, const std::string& owner) const 
                -> std::expected<int64_t, RepositoryError>;
            

        private:
            std::string connection_string_;
    };

}

#endif // COINAPP_COLLECTIONS_COLLECTION_REPOSITORY_HPP
