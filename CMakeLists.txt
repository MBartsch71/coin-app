cmake_minimum_required(VERSION 3.25)

project(coin_app VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Crow REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(ZLIB REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(PQXX REQUIRED IMPORTED_TARGET libpqxx)

add_library(config_lib STATIC src/config/app_config.cpp)

target_include_directories(config_lib PUBLIC src)
target_link_libraries(config_lib PRIVATE
    OpenSSL::SSL 
    OpenSSL::Crypto 
    ZLIB::ZLIB 
    PkgConfig::PQXX
)

add_library(collection_lib STATIC
    src/collections/collection_repository.cpp
)

add_library(catalog_lib STATIC
    src/catalog/catalog_repository.cpp 
)

add_library(coin_lib STATIC 
    src/coins/coin_repository.cpp
)

add_library(web_lib STATIC
    src/web/handlers/collection_handlers.cpp
    src/web/handlers/catalog_handlers.cpp
    src/web/handlers/coin_handlers.cpp
    src/web/json/coin_form.cpp
    src/web/json/purchase_json.cpp
    src/web/handlers/purchase_handlers.cpp
    src/web/handlers/spot_handlers.cpp 
    src/web/json/spot_json.cpp 
    src/web/handlers/valuation_handlers.cpp
    src/web/api_routes.cpp
    src/web/pages/page_routes.cpp
    src/web/pages/collection_page.cpp
    src/web/pages/coin_page.cpp
    src/web/pages/purchase_page.cpp
)
target_compile_definitions(web_lib PRIVATE 
    COINAPP_TEMPLATE_DIR="${CMAKE_SOURCE_DIR}/src/ui/templates"
)

target_include_directories(collection_lib PUBLIC src)
target_link_libraries(collection_lib PRIVATE
    PkgConfig::PQXX
)

target_include_directories(catalog_lib PUBLIC src)
target_link_libraries(catalog_lib PRIVATE
    PkgConfig::PQXX
)

target_include_directories(coin_lib PUBLIC src)
target_link_libraries(coin_lib PRIVATE
    PkgConfig::PQXX
)

add_library( purchase_lib STATIC 
    src/purchases/purchase_repository.cpp
)

target_include_directories(purchase_lib PUBLIC src)
target_link_libraries(purchase_lib PRIVATE 
    PkgConfig::PQXX
)

add_library( spot_price_lib STATIC 
    src/spot_prices/spot_price_repository.cpp
)
target_include_directories(spot_price_lib PUBLIC src)
target_link_libraries(spot_price_lib PRIVATE 
    PkgConfig::PQXX
)

add_library(valuation_lib STATIC 
    src/valuations/melt.cpp 
    src/valuations/melt_repository.cpp 
    src/valuations/snapshot_repository.cpp
)
target_include_directories(valuation_lib PUBLIC src)
target_link_libraries(valuation_lib PRIVATE 
    PkgConfig::PQXX
)

target_include_directories(web_lib PUBLIC src)
target_link_libraries(web_lib PRIVATE
    Crow::Crow
    collection_lib
    catalog_lib
    coin_lib
    purchase_lib
    spot_price_lib
    valuation_lib
)
add_executable(coin_app src/main.cpp)

target_link_libraries(coin_app PRIVATE
    Crow::Crow
    config_lib
    catalog_lib
    coin_lib
    purchase_lib
    spot_price_lib
    web_lib
    valuation_lib
)

target_compile_features(coin_app PRIVATE cxx_std_26)

target_compile_options(coin_app PRIVATE
    -Wall 
    -Wextra 
    -Wpedantic
)

enable_testing()
add_subdirectory(tests)