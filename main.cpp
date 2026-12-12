#include <iostream>
#include <exception>
#include <string>
#include <vector>
#include <QCoreApplication>
#include <QDir>

#include "database/Database.h"
#include "core/Inventory.h"
#include "core/Product.h"
#include "checkout/Checkout.h"

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);

    try
    {
        const std::string database_path = QDir::current().absoluteFilePath("shop.db").toStdString();

        Database database(database_path);

        database.initialize();
        database.seedDefaultProducts();
        database.seedDefaultPromoCodes();

        Inventory inventory(database);
        Checkout checkout(inventory);

        std::vector<Product> products = checkout.searchProducts("");

        long long total_stock = 0;

        for (const Product& product : products)
        {
            total_stock += inventory.getStock(product.getId());
        }

        std::cout << "--- Automated Checkout ---\n";
        std::cout << "Database: " << database_path << '\n';
        std::cout << "Products count: " << products.size() << '\n';
        std::cout << "Total stock: " << total_stock << '\n';
        std::cout << "Promo codes count: " << database.getPromoCodes().size() << '\n';
        std::cout << "Receipts count: " << database.getReceipts().size() << '\n';
        std::cout << std::boolalpha;
        std::cout << "Cart is empty: " << checkout.getCart().empty() << '\n';
        std::cout << "Backend initialized successfully\n";
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}