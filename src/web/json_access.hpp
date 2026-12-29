#ifndef COINAPP_WEB_JSON_ACCESS_HPP
#define COINAPP_WEB_JSON_ACCESS_HPP

#include <crow.h>
#include <optional>
#include <string>

namespace web
{

    inline auto json_string(const crow::json::rvalue &node, const char *key)
        -> std::optional<std::string>
    {
        if (!node.has(key) || node[key].t() == crow::json::type::Null)
        {
            return std::nullopt;
        }
        return std::string{node[key].s()};
    }

    inline auto json_double(const crow::json::rvalue &node, const char *key)
        -> std::optional<double>
    {
        if (!node.has(key) || node[key].t() == crow::json::type::Null)
        {
            return std::nullopt;
        }
        return node[key].d();
    }

    inline auto json_int64(const crow::json::rvalue &node, const char *key)
        -> std::optional<int64_t>
    {
        if (!node.has(key) || node[key].t() == crow::json::type::Null)
        {
            return std::nullopt;
        }
        return static_cast<int64_t>(node[key].i());
    }
}

#endif // COINAPP_WEB_JSON_ACCESS_HPP