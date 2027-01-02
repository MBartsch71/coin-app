#include "web/pages/purchase_page.hpp"

namespace web {

auto purchases_page(const purchases::PurchaseRepository &purchases) -> crow::response {
    auto result = purchases.list_all();
    if (!result) {
        return crow::response(500);
    }

    crow::mustache::context data;
    data["page_title"] = "Purchases";
    data["purchases"] = crow::json::wvalue::list();
    for (std::size_t i = 0; i < result->size(); ++i) {
        const auto &invoice = result->at(i);
        data["purchases"][i]["dealer"] = invoice.dealer;
        data["purchases"][i]["purchase"] = invoice.date;
        data["purchases"][i]["currency"] = invoice.currency;
        data["purchases"][i]["item_count"] = static_cast<int64_t>(invoice.item_count);
        // money rides as fixed-decimal strings (ADR-0013) - no formatting here
        data["purchases"][i]["computed_total"] = invoice.computed_total;
    }

    crow::response response{crow::mustache::load("purchases.html").render(data)};
    response.add_header("Content-Type", "text/html; charset=utf-8");
    return response;
}

} // namespace web