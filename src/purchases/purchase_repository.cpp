#include "purchases/purchase_repository.hpp"
#include <pqxx/pqxx>
#include <iostream>
#include <utility>

namespace purchases
{
    namespace
    {

        // Invoice head by id; NotFound when the id is absent
        auto select_purchase(pqxx::work &tx, int64_t id)
            -> std::expected<Purchase, RepositoryError>
        {
            auto rows = tx.exec(
                pqxx::zview{
                    "SELECT id, dealer, purchase_date::text AS date, currency, "
                    "       shipping_fees, total_price "
                    "FROM purchases WHERE id = $1"},
                pqxx::params{id});

            if (rows.empty())
            {
                return std::unexpected{RepositoryError::NotFound};
            }

            const auto &row = rows.front();
            return Purchase{
                .id = row["id"].as<int64_t>(),
                .dealer = row["dealer"].c_str(),
                .date = row["date"].c_str(),
                .currency = row["currency"].c_str(),
                .shipping_fees = row["shipping_fees"].as<double>(),
                .total_paid = row["total_price"].as<double>(),
            };
        }

    } // namespace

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

    auto PurchaseRepository::list_all() const
        -> std::expected<std::vector<Purchase>, RepositoryError>
    {

        try
        {
            pqxx::connection conn{connection_string_};
            pqxx::work tx{conn};

            // Rollup in one query: LEFT JOIN so invoices without items still
            // appear; count(pi.id) (not count(*)) counts actual item rows
            auto result = tx.exec(
                "SELECT p.id, p.dealer, p.purchase_date::text AS date, p.currency, "
                "       p.shipping_fees, p.total_price, "
                "       count(pi.id) as item_count, "
                "       COALESCE(sum(pi.line_total), 0) AS computed_total "
                "FROM purchases p "
                "LEFT JOIN purchase_items pi ON pi.purchase_id = p.id "
                "GROUP BY p.id, p.dealer, p.purchase_date, p.currency, "
                "         p.shipping_fees, p.total_price "
                "ORDER BY p.purchase_date DESC, p.id DESC");

            std::vector<Purchase> purchases;
            purchases.reserve(result.size());

            for (const auto &row : result)
            {
                purchases.push_back(Purchase{
                    .id = row["id"].as<int64_t>(),
                    .dealer = row["dealer"].c_str(),
                    .date = row["date"].c_str(),
                    .currency = row["currency"].c_str(),
                    .shipping_fees = row["shipping_fees"].as<double>(),
                    .total_paid = row["total_price"].as<double>(),
                    .item_count = row["item_count"].as<int64_t>(),
                    .computed_total = row["computed_total"].as<double>(),
                });
            }
            return purchases;
        }
        catch (const pqxx::broken_connection &)
        {
            return std::unexpected{RepositoryError::ConnectionFailed};
        }
        catch (const std::exception &e)
        {
            std::cerr << "list purchases failed: " << e.what() << '\n';
            return std::unexpected{RepositoryError::QueryFailed};
        }
    }

    auto PurchaseRepository::find_by_id(int64_t id) const
        -> std::expected<PurchaseDetail, RepositoryError>
    {

        try
        {
            pqxx::connection conn{connection_string_};
            pqxx::work tx{conn};

            auto head = select_purchase(tx, id);
            if (!head)
            {
                return std::unexpected{head.error()};
            }

            auto items = tx.exec(
                pqxx::zview{
                    "SELECT pi.id, "
                    "       COALESCE(pi.title_override, ce.title) AS title, "
                    "       pi.catalog_entry_id, pi.quantity, "
                    "       pi.unit_price, pi.line_total "
                    "FROM purchase_items pi "
                    "LEFT JOIN catalog_entries ce ON pi.catalog_entry_id = ce.id "
                    "WHERE pi.purchase_id = $1 "
                    "ORDER BY pi.id"},
                pqxx::params{id});

            PurchaseDetail detail;
            detail.purchase = std::move(*head);
            detail.items.reserve(items.size());

            for (const auto &row : items)
            {
                detail.items.push_back(PurchaseItem{
                    .id = row["id"].as<int64_t>(),
                    .title = row["title"].c_str(),
                    .catalog_entry_id = row["catalog_entry_id"].is_null()
                                            ? std::nullopt
                                            : std::optional<int64_t>{
                                                  row["catalog_entry_id"].as<int64_t>()},
                    .quantity = row["quantity"].as<int>(),
                    .unit_price = row["unit_price"].as<double>(),
                    .line_total = row["line_total"].as<double>(),
                });
            }
            return detail;
        }
        catch (const pqxx::broken_connection &)
        {
            return std::unexpected{RepositoryError::ConnectionFailed};
        }
        catch (const std::exception &e)
        {
            std::cerr << "find purchase failed: " << e.what() << '\n';
            return std::unexpected{RepositoryError::QueryFailed};
        }
    }

}
