#ifndef COINAPP_WEB_REPOSITORIES_HPP
#define COINAPP_WEB_REPOSITORIES_HPP

#include "catalog/catalog_repository.hpp"
#include "coins/coin_repository.hpp"
#include "collections/collection_repository.hpp"
#include "purchases/purchase_repository.hpp"
#include "spot_prices/spot_price_repository.hpp"
#include "valuations/melt_repository.hpp"
#include "valuations/snapshot_repository.hpp"

namespace web {

// What the app is made of: every repository the web layer may reach
// References -> lifetime owned by the composition root (amin.cpp)
struct Repositories {
    catalog::CatalogRepository &catalog;
    coins::CoinRepository &coins;
    collections::CollectionRepository &collections;
    purchases::PurchaseRepository &purchases;
    spot_prices::SpotPriceRepository &spot_prices;
    valuations::MeltRepository &melts;
    valuations::SnapshotRepository &snapshots;
};
} // namespace web

#endif // COINAPP_WEB_REPOSITORIES_HPP