#ifndef COINAPP_PURCHASES_PURCHASE_REPOSITORY_HPP
#define COINAPP_PURCHASES_PURCHASE_REPOSITORY_HPP

#include "purchases/purchase.hpp"
#include "repository_error.hpp"
#include <expected>
#include <string>

namespace purchases
{

    using repository::RepositoryError;

    class PurchaseRepository
    {
    public:
        explicit PurchaseRepository(std::string connection_string);

        // Unit of work: invoice head + all items + one coin row per unit,
        // inside a single transaction. Any failure rolls back everything
        auto add_purchase(const NewPurchase &invoice) const
            -> std::expected<int64_t, RepositoryError>;

        auto list_all() const
            -> std::expected<std::vector<Purchase>, RepositoryError>;

        // Detail read: invoice + item lines. NotFound when the id is absent
        auto find_by_id(int64_t id) const
            -> std::expected<PurchaseDetail, RepositoryError>;

    private:
        std::string connection_string_;
    };
}

#endif // COINAPP_PURCHASES_PURCHASE_REPOSITORY_HPP