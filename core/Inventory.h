#pragma once

#include "Product.h"

#include <string>
#include <vector>

class Database;

class Inventory
{
	Database& database;

public:
    explicit Inventory(Database& database);

    void addProduct(const Product& product, int quantity);
    void updateProduct(const Product& product);
    Product getProduct(int id) const;

    Product findBarcode(const std::string& barcode) const;

    std::vector<Product> searchProducts(const std::string& query, const std::string& category = "") const;

    int getStock(int id) const;
    void setStock(int id, int quantity);

    Database& getDatabase();
};