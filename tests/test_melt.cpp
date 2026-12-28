#include <catch2/catch_test_macros.hpp>
#include "valuations/melt.hpp"

using valuations::CoinMelt;
using valuations::compute_melt_valuation;
using valuations::melt_cents;

TEST_CASE("melt_cents computes cents with half-up rounding", "[melt][unit]")
{

    CHECK(melt_cents(31.104, 85.0) == 264384); // 31.104*85 = 2643.84
    CHECK(melt_cents(1.0, 0.005) == 1);        // 1.005 -> half-up 1.01
    CHECK(melt_cents(31.104, 0.0) == 0);
}

TEST_CASE("compute_melt_valuation assembles lines and skips unspotted metals",
          "[melt][unit]")
{

    std::vector<CoinMelt> coins{
        CoinMelt{1, "Krug", "Gold", 31.104},
        CoinMelt{2, "Maple", "Silver", 31.104},
        CoinMelt{3, "FreeText", {}, std::nullopt}, // no metal at all
    };
    std::unordered_map<std::string, double> spot{
        {"Gold", 85.0},
        {"Silver", 1.0},
    };

    auto v = compute_melt_valuation("Meltables", coins, spot);

    CHECK(v.collection_name == "Meltables");
    CHECK(v.coin_count == 3);
    REQUIRE(v.lines.size() == 3);
    CHECK(v.lines[0].melt_cents.value() == 264384);
    CHECK(v.lines[1].melt_cents.value() == 3110); // 31.104 g Silver * 1.00
    CHECK(!v.lines[2].melt_cents.has_value());    // no metal -> null line
    CHECK(v.total_cents == 264384 + 3110);
}

TEST_CASE("unspotted metal yields null line, absent from the total", "[melt][unit]")
{

    std::vector<CoinMelt> coins{
        CoinMelt{1, "PlatinumBar", "Platinum", 10.0},
    };

    auto v = compute_melt_valuation("X", coins, {});

    REQUIRE(v.lines.size() == 1);
    CHECK(!v.lines[0].melt_cents.has_value());
    CHECK(v.total_cents == 0);
}
