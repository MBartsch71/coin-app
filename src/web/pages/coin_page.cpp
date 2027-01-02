#include "web/pages/coin_page.hpp"

namespace web {

auto coins_page(const coins::CoinRepository &coins) -> crow::response {
    auto result = coins.list_all();
    if (!result) {
        return crow::response(500);
    }

    crow::mustache::context data;
    data["page_title"] = "Coins";
    data["coins"] = crow::json::wvalue::list();
    for (std::size_t i = 0; i < result->size(); ++i) {
        const auto &coin = result->at(i);
        data["coins"][i]["title"] = coin.title;
        if (coin.collection) {
            data["coins"][i]["collection"] = *coin.collection;
        }
        if (coin.year) {
            data["coins"][i]["year"] = std::to_string(*coin.year);
        }
        if (coin.grade) {
            data["coins"][i]["grade"] = *coin.grade;
        }
    }

    crow::response response{crow::mustache::load("coins.html").render(data)};
    response.add_header("Content-Type", "text/html; charset=utf-8");
    return response;
}
} // namespace web