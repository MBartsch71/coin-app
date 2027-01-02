#include "web/pages/collection_page.hpp"

namespace web {

auto collections_page(const collections::CollectionRepository &collections) -> crow::response {
    auto result = collections.list_all();
    if (!result) {
        return crow::response(500);
    }

    crow::mustache::context data;
    data["page_title"] = "Collections";
    data["collections"] = crow::json::wvalue::list();
    for (std::size_t i = 0; i < result->size(); ++i) {
        data["collections"][i]["name"] = result->at(i).name;
        data["collections"][i]["owner"] = result->at(i).owner;
    }

    crow::response response{crow::mustache::load("collections.html").render(data)};
    response.add_header("Content-Type", "text/html; charset=utf-8");
    return response;
}
} // namespace web