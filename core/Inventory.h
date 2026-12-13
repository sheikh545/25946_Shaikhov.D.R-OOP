#pragma once

#include "Product.h"

#include <string>
#include <vector>


class Database;

/*!
 * \brief Manages products and stock through the database.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Uses the database to manage products and available stock.
 */
class Inventory
{
	Database& database; ///< Reference to the database.

public:
    /// \brief Creates an inventory linked to a database.
    /// \param database Database to use.
    explicit Inventory(Database& database);

    /// \brief Adds a product and its initial stock.
    /// \param product Product to add.
    /// \param quantity Initial stock quantity.
    /// \throw ShopException If the stock is negative or a database operation fails.
    void addProduct(const Product& product, int quantity);
    /// \brief Updates the information of an existing product.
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
    /// \param query Part of the product name. An empty string matches any name.
    /// \param category Category filter. An empty string matches any category.
    /// \return Matching products ordered by ID.
    /// \throw ShopException If a database operation fails.
    std::vector<Product> searchProducts(const std::string& query, const std::string& category = "") const;

    /// \brief Returns the available stock of a product.
    /// \param id Product ID.
    /// \return Number of units in stock.
    /// \throw ShopException If the product is not found or a database operation fails.
    int getStock(int id) const;
    /// \brief Sets the stock of a product.
    /// \param id Product ID.
    /// \param quantity New stock quantity.
    /// \throw ShopException If the quantity is negative, the product is not found or a database operation fails.
    void setStock(int id, int quantity);

    /// \brief Returns the database used by the inventory.
    /// \return Reference to the database.
    Database& getDatabase();
};