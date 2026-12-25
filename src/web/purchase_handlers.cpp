#include "web/purchase_handlers.hpp"
#include "web/error_mapping.hpp"
#include "web/purchase_json.hpp"

namespace web
{

    auto create_purchase(const crow::request &req,
                         const purchases::PurchaseRepository &repo) -> crow::response
    {
        auto parsed = parse_purchase_json(req.body);
        if (!parsed)
        {
            return crow::response(400, parsed.error());
        }

        auto result = repo.add_purchase(parsed.value());
        if (!result)
        {
            return to_response(result.error(), "Could not create purchase");
        }

        crow::json::wvalue out;
        out["id"] = result.value();

        crow::response res{out};
        res.code = 201;
        return res;
    }

}
