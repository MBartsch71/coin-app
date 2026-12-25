#include "purchases/purchase_repository.hpp"
#include <pqxx/pqxx>
#include <iostream>
#include <utility>

namespace purchases
{

    PurchaseRepository::PurchaseRepository(std::string connection_string)
        : connection_string_{std::move(connection_string)} {}

    auto PurchaseRepository::add_purchase(const NewPurchase &invoice) const
        -> std::expected<int64_t, RepositoryError>
    {

        // Contract guard: no empty invoices, no identity-less items reach the DB
        if (invoice.items.empty())
        {
            return std::unexpected{RepositoryError::InvalidData};
        }

        for (const auto &item : invoice.items)
        {
            if (!item.catalog_entry_id && !item.title_override)
            {
                return std::unexpected{RepositoryError::InvalidData};
            }
            if (item.quantity <= 0)
            {
                return std::unexpected{RepositoryError::InvalidData};
            }
        }

        try
        {
            pqxx::connection conn{connection_string_};
            pqxx::work tx{conn};

            auto purchase_row = tx.exec(
                                      pqxx::zview{
                                          "INSERT INTO purchases "
                                          "   (dealer, purchase_date, total_price, currency, shipping_fees) "
                                          "VALUES ($1, $2, $3, $4, $5) RETURNING id"},
                                      pqxx::params{
                                          invoice.dealer,
                                          invoice.date,
                                          invoice.total_paid,
                                          invoice.currency,
                                          invoice.shipping_fees})
                                    .one_row();
            const int64_t purchase_id = purchase_row["id"].as<int64_t>();

            for (const auto &item : invoice.items)
            {
                // Stored line total: units x unit price (invoice level ruling)
                const double line_total = item.quantity * item.unit_price;

                auto item_row = tx.exec(
                                      pqxx::zview{
                                          "INSERT INTO purchase_items "
                                          "   (purchase_id, catalog_entry_id, title_override, "
                                          "    quantity, unit_price, line_total) "
                                          "VALUES($1, $2, $3, $4, $5, $6) RETURNING id"},
                                      pqxx::params{
                                          purchase_id,
                                          item.catalog_entry_id,
                                          item.title_override,
                                          item.quantity,
                                          item.unit_price,
                                          line_total})
                                    .one_row();
                const int64_t item_id = item_row["id"].as<int64_t>();

                // One coin row per physical unit (schema-02 ruling)
                for (int i = 0; i < item.quantity; ++i)
                {
                    tx.exec(
                        pqxx::zview{
                            "INSERT INTO coins "
                            "   (catalog_entry_id, title_override, purchase_item_id, "
                            "    acquisition_date) "
                            "VALUES ($1, $2, $3, $4)"},
                        pqxx::params{
                            item.catalog_entry_id,
                            item.title_override,
                            item_id,
                            invoice.date});
                }
            }
            tx.commit();
            return purchase_id;
        }
        catch (const pqxx::broken_connection &)
        {
            return std::unexpected{RepositoryError::ConnectionFailed};
        }
        catch (const std::exception &e)
        {
            // Work aborted without commit -> automatic rollback
            std::cerr << "add purchase failed: " << e.what() << '\n';
            return std::unexpected{RepositoryError::QueryFailed};
        }
    }
}
