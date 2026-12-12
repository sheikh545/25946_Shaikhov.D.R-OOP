#include <gtest/gtest.h>
#include "Inventory.h"
#include "ShopException.h"

#include "Database.h"

class InventoryTest : public testing::Test
{
protected:
    Database database{ ":memory:" };
    Inventory inventory{database};

    Product milk{101, "Milk", "Dairy", 8999, "123456"};
    Product bread{102, "Bread", "Bakery", 5500, "123457"};
    Product chocolate{103, "Chocolate Milk", "Dairy", 12000, "123458"};

    void SetUp() override
    {
        database.initialize();
        inventory.addProduct(milk, 50);
        inventory.addProduct(bread, 30);
        inventory.addProduct(chocolate, 20);
    }
};

TEST_F(InventoryTest, GetProduct)
{
    Product product = inventory.getProduct(101);

    EXPECT_EQ(product.getId(), 101);
    EXPECT_EQ(product.getName(), "Milk");
    EXPECT_EQ(product.getPrice(), 8999);
}

TEST_F(InventoryTest, AddProduct)
{
    Product coffee(104, "Coffee", "Drinks", 34900, "123459");

    inventory.addProduct(coffee, 15);

    EXPECT_EQ(inventory.getProduct(104).getName(), "Coffee");
    EXPECT_EQ(inventory.getStock(104), 15);
}

TEST_F(InventoryTest, DuplicateId)
{
    Product product(101, "Coffee", "Drinks", 10000, "999999");

    EXPECT_THROW(inventory.addProduct(product, 10),ShopException);

    EXPECT_EQ(inventory.getProduct(101).getName(), "Milk");
    EXPECT_EQ(inventory.getStock(101), 50);
}

TEST_F(InventoryTest, DuplicateBarcode)
{
    Product product(104, "Coffee", "Drinks", 10000, "123456");

    EXPECT_THROW(inventory.addProduct(product, 10), ShopException);
    EXPECT_THROW(inventory.getProduct(104), ShopException);
}

TEST_F(InventoryTest, InvalidStockOnAddition)
{
    Product coffee(104, "Coffee", "Drinks", 34900, "123459");

    EXPECT_THROW(inventory.addProduct(coffee, -10), ShopException);
    EXPECT_THROW(inventory.getProduct(104), ShopException);
}

TEST_F(InventoryTest, GetAndSetStock)
{
    EXPECT_EQ(inventory.getStock(101), 50);

    inventory.setStock(101, 100);

    EXPECT_EQ(inventory.getStock(101), 100);

    inventory.setStock(101, 0);

    EXPECT_EQ(inventory.getStock(101), 0);
}

TEST_F(InventoryTest, ZeroStockOnAddition)
{
    Product coffee(104, "Coffee", "Drinks", 34900, "123459");

    inventory.addProduct(coffee, 0);

    EXPECT_EQ(inventory.getStock(104), 0);
}

TEST_F(InventoryTest, InvalidStock)
{
    EXPECT_THROW( inventory.setStock(101, -5), ShopException);

    EXPECT_EQ(inventory.getStock(101), 50);
}

TEST_F(InventoryTest, ProductNotFound)
{
    EXPECT_THROW(inventory.getProduct(999), ShopException);
    EXPECT_THROW(inventory.getStock(999), ShopException);
    EXPECT_THROW(inventory.setStock(999, 10), ShopException);

    Product product(999, "Coffee", "Drinks", 10000, "999999");

    EXPECT_THROW(inventory.updateProduct(product), ShopException);
}

TEST_F(InventoryTest, UpdateProduct)
{
    milk.setName("New Milk");
    milk.setCategory("Drinks");
    milk.setPrice(10000);
    milk.setBarcode("999999");

    inventory.updateProduct(milk);

    Product updated = inventory.getProduct(101);

    EXPECT_EQ(updated.getName(), "New Milk");
    EXPECT_EQ(updated.getCategory(), "Drinks");
    EXPECT_EQ(updated.getPrice(), 10000);
    EXPECT_EQ(updated.getBarcode(), "999999");
    EXPECT_EQ(inventory.getStock(101), 50);

    EXPECT_THROW(inventory.findBarcode("123456"),ShopException);
}

TEST_F(InventoryTest, UpdateWithSameBarcode)
{
    milk.setPrice(10000);

    EXPECT_NO_THROW(inventory.updateProduct(milk));

    EXPECT_EQ(inventory.getProduct(101).getPrice(), 10000);
}

TEST_F(InventoryTest, UpdateWithDuplicateBarcode)
{
    milk.setBarcode("123457");

    EXPECT_THROW( inventory.updateProduct(milk),ShopException);

    EXPECT_EQ(inventory.getProduct(101).getBarcode(),"123456");
}

TEST_F(InventoryTest, FindBarcode)
{
    Product product = inventory.findBarcode("123457");

    EXPECT_EQ(product.getId(), 102);
    EXPECT_EQ(product.getName(), "Bread");
}

TEST_F(InventoryTest, BarcodeNotFound)
{
    EXPECT_THROW(inventory.findBarcode("999999"),ShopException);
}

TEST_F(InventoryTest, SearchName)
{
    std::vector<Product> result = inventory.searchProducts("Milk");

    ASSERT_EQ(result.size(), 2u);

    EXPECT_EQ(result[0].getId(), 101);
    EXPECT_EQ(result[1].getId(), 103);
}

TEST_F(InventoryTest, SearchCategory)
{
    std::vector<Product> result = inventory.searchProducts("", "Bakery");

    ASSERT_EQ(result.size(), 1u);

    EXPECT_EQ(result[0].getId(), 102);
}

TEST_F(InventoryTest, SearchNameAndCategory)
{
    std::vector<Product> result = inventory.searchProducts("Milk", "Dairy");

    EXPECT_EQ(result.size(), 2u);

    result = inventory.searchProducts("Milk", "Bakery");

    EXPECT_TRUE(result.empty());
}

TEST_F(InventoryTest, SearchAllProducts)
{
    std::vector<Product> result = inventory.searchProducts("");

    EXPECT_EQ(result.size(), 3u);
}

TEST_F(InventoryTest, SearchNotFound)
{
    EXPECT_TRUE(inventory.searchProducts("Unknown").empty());
    EXPECT_TRUE(inventory.searchProducts("", "Unknown").empty());
}

TEST_F(InventoryTest, CaseSensitiveSearch)
{
    EXPECT_TRUE(inventory.searchProducts("milk").empty());
}

TEST_F(InventoryTest, IndependentProductCopy)
{
    Product product = inventory.getProduct(101);

    product.setPrice(10000);

    EXPECT_EQ(product.getPrice(), 10000);
    EXPECT_EQ(inventory.getProduct(101).getPrice(), 8999);
}

TEST(InventoryIntegrationTest, DatabaseSynchronization)
{
    Database database(":memory:");

    database.initialize();

    Inventory inventory(database);

    Product milk(101, "Milk", "Dairy", 8999, "123456");

    inventory.addProduct(milk, 50);

    EXPECT_EQ(database.getStock(101), 50);
    EXPECT_EQ(database.getProduct(101).getName(), "Milk");

    inventory.setStock(101, 38);

    EXPECT_EQ(database.getStock(101), 38);

    database.setStock(101, 20);

    EXPECT_EQ(inventory.getStock(101), 20);

    milk.setPrice(15000);

    database.updateProduct(milk);

    EXPECT_EQ(inventory.getProduct(101).getPrice(), 15000);
}

TEST(InventoryIntegrationTest, SharedDatabase)
{
    Database database(":memory:");

    database.initialize();

    Inventory first(database);
    Inventory second(database);

    Product milk(101, "Milk", "Dairy", 8999, "123456");

    first.addProduct(milk, 50);

    EXPECT_EQ(second.getStock(101), 50);

    second.setStock(101, 35);

    EXPECT_EQ(first.getStock(101), 35);

    milk.setPrice(12000);

    first.updateProduct(milk);

    EXPECT_EQ(second.getProduct(101).getPrice(), 12000);

    EXPECT_EQ(second.searchProducts("").size(), 1u);
}