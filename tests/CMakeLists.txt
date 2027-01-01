# --- cpr: HTTP client for E2E test (fetched at configure time) ---
include(FetchContent)
FetchContent_Declare(cpr
    GIT_REPOSITORY https://github.com/libcpr/cpr.git
    GIT_TAG 1.11.0
)
set(CPR_USE_SYSTEM_CURL ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(cpr)

find_package(Catch2 REQUIRED)

add_executable(e2e_tests
    e2e/e2e_health.cpp
    e2e/e2e_collections.cpp
    e2e/e2e_catalog.cpp
    e2e/e2e_coins.cpp
    e2e/e2e_purchases.cpp
    e2e/e2e_spot_prices.cpp
    e2e/e2e_valuations.cpp
    e2e/e2e_pages.cpp
)
target_compile_definitions(e2e_tests PRIVATE
    COINAPP_BINARY="$<TARGET_FILE:coin_app>"
    COINAPP_ENV_WRAPPER="${CMAKE_CURRENT_SOURCE_DIR}/run_with_env.sh"
    COINAPP_TEST_ENV="${CMAKE_SOURCE_DIR}/config/.env.test"
)
target_link_libraries(e2e_tests PRIVATE
    Catch2::Catch2WithMain
    config_lib
    cpr::cpr
    PkgConfig::PQXX
)
target_include_directories(e2e_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
add_dependencies(e2e_tests coin_app)
add_test(NAME e2e
    COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/run_with_env.sh 
            ${CMAKE_SOURCE_DIR}/config/.env.test 
            $<TARGET_FILE:e2e_tests>
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

add_executable(integration_tests
    integration/test_collection_repository.cpp
    integration/test_catalog_repository.cpp
    integration/test_coin_repository.cpp
    integration/test_purchase_repository.cpp
    integration/test_spot_price_repository.cpp
    integration/test_melt_repository.cpp
    integration/test_snapshot_repository.cpp
)
target_link_libraries(integration_tests PRIVATE 
    Catch2::Catch2WithMain
    config_lib
    collection_lib
    catalog_lib
    coin_lib
    purchase_lib
    spot_price_lib
    valuation_lib
    PkgConfig::PQXX
)
target_include_directories(integration_tests PRIVATE ${CMAKE_SOURCE_DIR}/src ${CMAKE_CURRENT_SOURCE_DIR})
add_test(NAME integration
    COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/run_with_env.sh 
            ${CMAKE_SOURCE_DIR}/config/.env.test 
            $<TARGET_FILE:integration_tests>
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

add_executable(unit_tests
    unit/test_coin_form.cpp
    unit/test_purchase_json.cpp
    unit/test_spot_json.cpp
    unit/test_melt.cpp
)
target_link_libraries(unit_tests PRIVATE 
    Catch2::Catch2WithMain
    web_lib
    valuation_lib
)
target_include_directories(unit_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
add_test(NAME unit COMMAND unit_tests)