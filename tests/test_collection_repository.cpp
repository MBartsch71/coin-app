#include <catch2/catch_test_macros.hpp>
#include "config/app_config.hpp"
#include "collections/collection_repository.hpp"
#include "db_helpers.hpp"
#include <string>
#include <algorithm>

TEST_CASE("CollectionRepository lists collections from the database", 
          "[collection_repository][integration]") {
    
    auto ctx = test_db::make_context();
    
    ctx.exec("DELETE FROM collections WHERE name LIKE 'TEST_%'");
    ctx.exec("INSERT INTO collections (name, owner) "
             "VALUES ('TEST_Gold', 'TEST_User1')");

    collections::CollectionRepository repo{ctx.connection_string};
    auto result = repo.list_all();

    REQUIRE(result.has_value());
    const auto& all = result.value();

    auto it = std::ranges::find_if(all, [](const collections::Collection& c) {
        return c.name == "TEST_Gold";
    });

    REQUIRE(it != all.end());
    CHECK(it->name == "TEST_Gold");
    CHECK(it->owner == "TEST_User1");

    ctx.exec("DELETE FROM collections WHERE name LIKE 'TEST_%'");
}

TEST_CASE("CollectionRepository adds a collection and validates input",
          "[collection_repository][integration]") {

    auto ctx = test_db::make_context();

    ctx.exec("DELETE FROM collections WHERE name LIKE 'TEST_%'");

    collections::CollectionRepository repo{ctx.connection_string};

    // 1. Happy path: id returned, row readble via list_all
    auto created = repo.add_collection("TEST_Silver", "TEST_User2");
    REQUIRE(created.has_value());
    CHECK(created.value() > 0);

    auto all = repo.list_all();
    REQUIRE(all.has_value());
    auto it = std::ranges::find_if(all.value(), [](const collections::Collection& c) {
        return c.name == "TEST_Silver";
    });

    REQUIRE(it != all->end());
    CHECK(it->owner == "TEST_User2");
    CHECK(it->id == created.value());

    // 2. Contract: empty name or owner rejeted BEFORE th DB (InvalidData)
    auto no_name = repo.add_collection("", "TEST_User2");
    REQUIRE_FALSE(no_name.has_value());
    CHECK(no_name.error() == collections::CollectionRepositoryError::InvalidData);

    auto no_owner = repo.add_collection("TEST_Silver", "");
    REQUIRE_FALSE(no_owner.has_value());
    CHECK(no_owner.error() == collections::CollectionRepositoryError::InvalidData);

    ctx.exec("DELETE FROM collections WHERE name LIKE 'TEST_%'");
}

TEST_CASE("CollectionRepository reports duplicates by SQLSTATE",
          "[collection_repository][integration]") {
    
    auto ctx = test_db::make_context();

    ctx.exec("DELETE FROM collections WHERE name LIKE 'TEST_%'");

    collections::CollectionRepository repo{ctx.connection_string};

    auto first = repo.add_collection("TEST_Decuplo", "TEST_User3");
    REQUIRE(first.has_value());

    auto second = repo.add_collection("TEST_Decuplo", "TEST_User3");
    REQUIRE_FALSE(second.has_value());
    CHECK(second.error() == collections::CollectionRepositoryError::Duplicate);

    // Same name, different owner is NOT a duplicate (unique is on (owner, name))
    auto other_owner = repo.add_collection("TEST_Decuplo", "TEST_OtherOwner");
    CHECK(other_owner.has_value());

    ctx.exec("DELETE FROM collections WHERE name LIKE 'TEST_%'");
}