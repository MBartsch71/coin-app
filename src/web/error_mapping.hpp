#ifndef COINAPP_WEB_ERROR_MAPPING_HPP
#define COINAPP_WEB_ERROR_MAPPING_HPP

#include "repository_error.hpp"
#include <crow.h>

namespace web
{

    // The single repository-error -> HTTP mapping for all handlers
    // query_msg differantiates the 500 text per operation
    inline auto to_response(repository::RepositoryError err, const char *query_msg)
        -> crow::response
    {
        switch (err)
        {
        case repository::RepositoryError::ConnectionFailed:
            return crow::response(503, "Database unavailable");
        case repository::RepositoryError::InvalidData:
            return crow::response(400, "Invalid request data");
        case repository::RepositoryError::Duplicate:
            return crow::response(409, "Resource already exists");
        case repository::RepositoryError::QueryFailed:
            return crow::response(500, query_msg);
        case repository::RepositoryError::NotFound:
            return crow::response(404, "Resource not found");
        }
        return crow::response(500);
    }
}

#endif // COINAPP_WEB_ERROR_MAPPING_HPP