#ifndef COINAPP_REPOSITORY_ERROR_HPP
#define COINAPP_REPOSITORY_ERROR_HPP

namespace repository
{

    // One error taxonomy for every repository boundary (ADR-0005)
    // Categories map to HTTP 503/500/400/409 at the web layer
    enum class RepositoryError
    {
        ConnectionFailed, // database unavailable             -> 503
        QueryFailed,      // database rejected the operation  -> 500
        InvalidData,      // caller violated the contract     -> 400
        Duplicate,        // uniqueness constraint violated   -> 409
        NotFound,         // referenced entity does not exist -> 404
    };
}

#endif // COINAPP_REPOSITORY_ERROR_HPP