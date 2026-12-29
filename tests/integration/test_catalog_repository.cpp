#include <catch2/catch_test_macros.hpp>
#include "config/app_config.hpp"
#include "catalog/catalog_repository.hpp"
#include "helpers/db_helpers.hpp"

#include <string>
#include <algorithm>

TEST_CASE("CatalogRepository lists catalog entries from database",
          "[catalog_repository][integration]") {
        
    auto ctx = test_db::make_context();
    test_db::ScopedCatalogCleanup cleanup{ctx};

    ctx.exec("INSERT INTO catalog_entries "
             "(title, country, primary_metal, fineness, "
             "gross_weight_g, fine_weight_g, diameter_mm, mint )" 
             "VALUES ('TEST_Krügerrand', 'TEST_South Africa', 'Gold' ,"
            "0.9167, 33.93, 31.10, 32.7, 'Rand Refinery')");

    catalog::CatalogRepository repo{ctx.connection_string};
    auto result = repo.list_all();

    REQUIRE(result.has_value());
    const auto& all = result.value();

    auto it = std::ranges::find_if(all, [](const catalog::Catalog& ce) {
        return ce.title == "TEST_Krügerrand";
    });

    REQUIRE(it != all.end());
    CHECK(it->title == "TEST_Krügerrand");
    CHECK(it->country == "TEST_South Africa");
    CHECK(it->primary_metal == "Gold");
}