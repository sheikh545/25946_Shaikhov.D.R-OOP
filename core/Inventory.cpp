#include "Inventory.h"
#include "Database.h"

Inventory::Inventory(Database& database) : database(database) {}

void Inventory::addProduct(const Product& product, int quantity)
{
    database.addProduct(product, quantity);
}

void Inventory::updateProduct(const Product& product)
{
    database.updateProduct(product);
}

Product Inventory::getProduct(int id) const
{
    return database.getProduct(id);
}

Product Inventory::findBarcode(const std::string& barcode) const
{
    return database.findBarcode(barcode);
}

std::vector<Product> Inventory::searchProducts(const std::string& query, const std::string& category) const
{
    return database.searchProducts(query, category);
}

int Inventory::getStock(int id) const
{
    return database.getStock(id);
}

void Inventory::setStock(int id, int quantity)
{
    database.setStock(id, quantity);
}

Database& Inventory::getDatabase()
{
    return database;
}