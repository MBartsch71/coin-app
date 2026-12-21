#ifndef COINAPP_CATALOG_CATALOG_REPOSITORY_HPP
#define COINAPP_CATALOG_CATALOG_REPOSITORY_HPP

#include "catalog/catalog.hpp"
#include <expected>
#include <string>
#include <vector>

namespace catalog {

    enum class CatalogRepositoryError {
        ConnectionFailed,
        InvalidData,
        QueryFailed,
        Duplicate
    };

    class CatalogRepository {
        public:
            explicit CatalogRepository(std::string connection_string);

            auto list_all() const
                -> std::expected<std::vector<Catalog>, CatalogRepositoryError>;

        private:
            std::string connection_string_;
    };
}

#endif // COINAPP_CATALOG_CATALOG_REPOSITORY_HPP