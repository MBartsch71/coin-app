#include <catch2/catch_test_macros.hpp>
#include "config/app_config.hpp"
#include "spot_prices/spot_price.hpp"
#include "spot_prices/spot_price_repository.hpp"
#include "repository_error.hpp"
#include "helpers/db_helpers.hpp"
#include <algorithm>
#include <string>

TEST_CASE("SpotPriceRepository serves and records spot samples",
          "[spot_price_repository][integration]")
{

    auto ctx = test_db::make_context();
    test_db::ScopedSpotPricesCleanup spot_cleanup{ctx};

    spot_prices::SpotPriceRepository repo{ctx.connection_string};

    SECTION("seeds come back with exact price strings")
    {
        ctx.exec("INSERT INTO spot_prices (metal, currency, price_per_oz, price_per_g, source) "
                 "VALUES ('Gold', 'USD', 2650.000000, 85.000000, 'TEST_manual')");

        auto result = repo.list_all();
        REQUIRE(result.has_value());
        const auto &all = result.value();

        auto it = std::ranges::find_if(all, [](const spot_prices::SpotPrice &s)
                                       { return s.source == "TEST_manual"; });
        REQUIRE(it != all.end());
        CHECK(it->metal == "Gold");
        // exact DECIMAL-as-text round trip (leading zero of per-g is normal)
        CHECK(it->price_per_oz.find("2650.000000") != std::string::npos);
        CHECK(it->price_per_g.find("85.000000") != std::string::npos);
    }

    SECTION("add_sample records a row visible to list_all")
    {
        auto id = repo.add_sample(spot_prices::NewSpotPrice{
            .metal = "Silver",
            .currency = "USD",
            .price_per_oz = 31.000000,
            .price_per_g = 0.996607,
            .source = "TEST_manual",
        });
        REQUIRE(id.has_value());
        CHECK(id.value() > 0);

        auto listed = repo.list_all();
        REQUIRE(listed.has_value());
        auto it = std::ranges::find_if(listed.value(), [&](const spot_prices::SpotPrice &s)
                                       { return s.id == id.value(); });
        REQUIRE(it != listed.value().end());
        CHECK(it->metal == "Silver");
    }

    SECTION("unknown metal is a contract violation -> InvalidData (400-class)")
    {
        auto r = repo.add_sample(spot_prices::NewSpotPrice{
            .metal = "TEST_Unobtainium",
            .currency = "USD",
            .price_per_oz = 1.0,
            .price_per_g = 0.03,
            .source = "TEST_manual",
        });
        REQUIRE(!r.has_value());
        CHECK(r.error() == repository::RepositoryError::InvalidData);
    }
}
