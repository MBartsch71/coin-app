#ifndef COINAPP_CATALOG_CATALOG_REPOSITORY_HPP
#define COINAPP_CATALOG_CATALOG_REPOSITORY_HPP

#include "catalog/catalog.hpp"
#include "repository_error.hpp"
#include <expected>
#include <string>
#include <vector>

namespace catalog {

    using repository::RepositoryError;

    class CatalogRepository {
        public:
            explicit CatalogRepository(std::string connection_string);

            auto list_all() const
                -> std::expected<std::vector<Catalog>, RepositoryError>;

        private:
            std::string connection_string_;
    };
}

#endif // COINAPP_CATALOG_CATALOG_REPOSITORY_HPP