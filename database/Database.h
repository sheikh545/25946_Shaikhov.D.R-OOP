#pragma once

#include <string>
#include <QString>
#include <QSqlDatabase>
#include <vector>
#include <QSqlQuery>
#include "Product.h"
#include "PromoCodeDiscount.h"
#include "Receipt.h"

/*!
 * \brief Manages the SQLite database.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Stores products, stock, promo codes and receipts using Qt SQL.
 * Owns a named database connection and uses transactions to save purchases.
 * \note Use and destroy the object in the thread where it was created.
 */

class Database
{
    QString connection_name; ///< Unique name of the database connection.

    /// \brief Returns the open database connection.
    /// \return Database connection.
    /// \throw ShopException If the connection is not open.
    QSqlDatabase connection() const;

    /// \brief Executes an SQL statement.
    /// \param sql SQL statement to execute.
    /// \throw ShopException If the connection is closed or the statement fails.
    void execute(const QString& sql) const;
    /// \brief Prepares an SQL query.
    /// \param query Query to prepare.
    /// \param sql SQL statement with placeholders.
    /// \throw ShopException If preparation fails.
    static void prepare(QSqlQuery& query, const QString& sql);
    /// \brief Executes a prepared query.
    /// \param query Prepared query with bound values.
    /// \throw ShopException If execution fails.
    static void executePrepared(QSqlQuery& query);
    /// \brief Moves the query to the next row.
    /// \param query Query result to read.
    /// \return True if a row is available, otherwise false.
    /// \throw ShopException If reading fails.
    static bool nextRow(QSqlQuery& query);

    /// \brief Creates a product from the current query row.
    /// \param query Query row containing product fields.
    /// \return Product read from the row.
    /// \throw ShopException If the product data is invalid.
    static Product readProduct(const QSqlQuery& query);

    /// \brief Creates a promo code from the current query row.
    /// \param query Query row containing promo code fields.
    /// \return Promo code read from the row.
    /// \throw ShopException If the promo code data is invalid.
    static PromoCodeDiscount readPromoCode(const QSqlQuery& query);

    /// \brief Inserts a receipt and its items into the database.
    /// \details Uses the current transaction. SQLite assigns the receipt ID.
    /// \param cart Purchased items.
    /// \param quote Purchase amounts and discounts in kopecks.
    /// \param payment Successful payment result.
    /// \param date Purchase date and time.
    /// \return Receipt with the generated ID.
    /// \throw ShopException If receipt data is invalid or a database operation fails.
    Receipt insertReceipt(const Cart& cart, const Quote& quote, const PaymentResult& payment, const std::string& date);
    /// \brief Loads the saved items of a receipt.
    /// \param receipt_id Receipt ID.
    /// \return Cart with the original product data and quantities.
    /// \throw ShopException If the saved data is invalid or a database operation fails.
    Cart readReceiptItems(int receipt_id) const;

    /// \brief Decreases stock if enough units are available.
    /// \param id Product ID.
    /// \param quantity Number of units to subtract.
    /// \throw ShopException If the quantity is invalid, stock is insufficient or a database operation fails.
    void decreaseStock(int id, int quantity);

    /// \brief Inserts a product and its stock record.
    /// \details Uses the current transaction.
    /// \param product Product to insert.
    /// \param quantity Initial stock quantity.
    /// \throw ShopException If a database operation fails.
    void insertProduct(const Product& product, int quantity);

public:
    /// \brief Opens a named SQLite connection and enables foreign keys.
    /// \param path Database file path or :memory: for an in-memory database.
    /// \throw ShopException If the path is empty, Qt or the SQLite driver is unavailable, or setup fails.
    explicit Database(const std::string& path);

    /// \brief Removes the database connection.
    ~Database();

    /// \brief Copy construction is disabled.
    Database(const Database&) = delete;
    /// \brief Copy assignment is disabled.
    Database& operator=(const Database&) = delete;

    /// \brief Move construction is disabled.
    Database(Database&&) = delete;
    /// \brief Move assignment is disabled.
    Database& operator=(Database&&) = delete;

    /// \brief Checks whether the database connection is open.
    /// \return True if the connection is open.
    bool isOpen() const;
    /// \brief Creates missing database tables in one transaction.
    /// \throw ShopException If table creation or the transaction fails.
    void initialize();

    /// \brief Adds a product and its initial stock in one transaction.
    /// \param product Product to add.
    /// \param quantity Initial stock quantity.
    /// \throw ShopException If the stock is negative, the ID or barcode already exists, or a database operation fails.
    void addProduct(const Product& product, int quantity);
    /// \brief Updates an existing product without changing its stock.
    /// \param product Product with updated information.
    /// \throw ShopException If the product is not found or a database operation fails.
    void updateProduct(const Product& product);
    /// \brief Finds a product by ID.
    /// \param id Product ID.
    /// \return Product with the given ID.
    /// \throw ShopException If the product is not found or a database operation fails.
    Product getProduct(int id) const;

    /// \brief Finds a product by barcode.
    /// \param barcode Product barcode.
    /// \return Product with the given barcode.
    /// \throw ShopException If the product is not found or a database operation fails.
    Product findBarcode(const std::string& barcode) const;

    /// \brief Searches for products by name and category.
    /// \details Name matching is case-sensitive.
    /// \param query Part of the product name. Empty means any name.
    /// \param category Exact category name. Empty means any category.
    /// \return Matching products ordered by ID.
    /// \throw ShopException If a database operation fails.
    std::vector<Product> searchProducts(const std::string& query, const std::string& category = "") const;

    /// \brief Returns the available stock of a product.
    /// \param id Product ID.
    /// \return Number of units in stock.
    /// \throw ShopException If the stock record is not found or a database operation fails.
    int getStock(int id) const;
    /// \brief Sets the stock of a product.
    /// \param id Product ID.
    /// \param quantity New stock quantity.
    /// \throw ShopException If the quantity is negative, the stock record is not found or a database operation fails.
    void setStock(int id, int quantity);

    /// \brief Adds the default promo codes SHOP100, SHOP500 and SHOP1000.
    /// \details Does not overwrite an existing code.
    /// \throw ShopException If a database operation fails.
    void seedDefaultPromoCodes();
    /// \brief Adds a promo code to the database.
    /// \param promo Promo code to add.
    /// \throw ShopException If a database operation fails, including duplicate IDs or codes.
    void addPromoCode(const PromoCodeDiscount& promo);
    /// \brief Finds a promo code by its exact code.
    /// \param code Promo code to find. Matching is case-sensitive.
    /// \return Matching promo code.
    /// \throw ShopException If the code is not found or a database operation fails.
    PromoCodeDiscount findPromoCode(const std::string& code) const;
    /// \brief Returns all saved promo codes.
    /// \return Promo codes ordered by ID.
    /// \throw ShopException If a database operation fails.
    std::vector<PromoCodeDiscount> getPromoCodes() const;

    /// \brief Loads a receipt with its saved items and prices.
    /// \param id Receipt ID.
    /// \return Receipt with the original purchase data.
    /// \throw ShopException If the receipt is not found, saved data is invalid or a database operation fails.
    Receipt getReceipt(int id) const;
    /// \brief Loads all saved receipts.
    /// \return Receipts ordered by ID.
    /// \throw ShopException If receipt data is invalid or a database operation fails.
    std::vector<Receipt> getReceipts() const;

    /// \brief Saves a completed purchase and decreases stock in one transaction.
    /// \details Starts a BEGIN IMMEDIATE transaction and checks current prices and stock.
    /// Attempts to roll back the transaction if an error occurs.
    /// \param cart Purchased items.
    /// \param quote Purchase amounts and discounts in kopecks.
    /// \param payment Payment result. Payment must be successful.
    /// \param date Purchase date and time.
    /// \return Saved receipt with the generated ID.
    /// \throw ShopException If the cart is empty, payment fails, prices change, stock is insufficient, receipt data is invalid or a database operation fails.
    Receipt commitPurchase(const Cart& cart, const Quote& quote, const PaymentResult& payment, const std::string& date);

    /// \brief Adds the 36 default products and their initial stock once.
    /// \details Uses the seed_history table to avoid resetting existing data.
    /// \throw ShopException If a database operation fails.
    void seedDefaultProducts();
};