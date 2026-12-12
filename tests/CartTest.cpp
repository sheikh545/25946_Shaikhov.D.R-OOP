#include <gtest/gtest.h>
#include <limits>
#include "Cart.h"
#include "Inventory.h"
#include "ShopException.h"
#include "Database.h"

class CartTest : public testing::Test
{
protected:
    Cart cart;

    Product milk{101, "Milk", "Dairy", 8999, "123456"};
    Product bread{102, "Bread", "Bakery", 5500, "123457"};
};

TEST_F(CartTest, EmptyCart)
{
    EXPECT_TRUE(cart.empty());
    EXPECT_TRUE(cart.getItems().empty());
    EXPECT_EQ(cart.calculateTotal(), 0);
}

TEST_F(CartTest, AddProduct)
{
    cart.addProduct(milk, 3, 50);

    ASSERT_EQ(cart.getItems().size(), 1u);

    EXPECT_EQ(cart.getItems()[0].getProduct().getId(), 101);
    EXPECT_EQ(cart.getItems()[0].getQuantity(), 3);
    EXPECT_EQ(cart.calculateTotal(), 26997);

    EXPECT_FALSE(cart.empty());
}

TEST_F(CartTest, AddMultipleProducts)
{
    cart.addProduct(milk, 3, 50);
    cart.addProduct(bread, 2, 30);

    ASSERT_EQ(cart.getItems().size(), 2u);

    EXPECT_EQ(cart.calculateTotal(), 37997);
}

TEST_F(CartTest, AddSameProduct)
{
    cart.addProduct(milk, 2, 50);
    cart.addProduct(milk, 3, 50);

    ASSERT_EQ(cart.getItems().size(), 1u);

    EXPECT_EQ(cart.getItems()[0].getQuantity(), 5);
    EXPECT_EQ(cart.calculateTotal(), 44995);
}

TEST_F(CartTest, InvalidQuantity)
{
    EXPECT_THROW(cart.addProduct(milk, 0, 50), ShopException );
    EXPECT_THROW(cart.addProduct(milk, -1, 50),ShopException);

    EXPECT_TRUE(cart.empty());
}

TEST_F(CartTest, InsufficientStock)
{
    EXPECT_THROW(cart.addProduct(milk, 51, 50),ShopException);

    EXPECT_TRUE(cart.empty());
}

TEST_F(CartTest, InsufficientStockForExistingItem)
{
    cart.addProduct(milk, 40, 50);

    EXPECT_THROW(cart.addProduct(milk, 15, 50),ShopException);

    ASSERT_EQ(cart.getItems().size(), 1u);

    EXPECT_EQ(cart.getItems()[0].getQuantity(), 40);
}

TEST_F(CartTest, MaximumAvailableQuantity)
{
    cart.addProduct(milk, 40, 50);
    cart.addProduct(milk, 10, 50);

    ASSERT_EQ(cart.getItems().size(), 1u);

    EXPECT_EQ(cart.getItems()[0].getQuantity(), 50);
}

TEST_F(CartTest, ChangedProductPrice)
{
    cart.addProduct(milk, 2, 50);

    milk.setPrice(10000);

    EXPECT_THROW(cart.addProduct(milk, 1, 50),ShopException);

    ASSERT_EQ(cart.getItems().size(), 1u);

    EXPECT_EQ(cart.getItems()[0].getQuantity(), 2);
    EXPECT_EQ(cart.getItems()[0].getProduct().getPrice(), 8999);

    EXPECT_EQ(cart.calculateTotal(), 17998);
}

TEST_F(CartTest, RemoveProduct)
{
    cart.addProduct(milk, 3, 50);
    cart.addProduct(bread, 2, 30);

    cart.removeProduct(101);

    ASSERT_EQ(cart.getItems().size(), 1u);

    EXPECT_EQ(cart.getItems()[0].getProduct().getId(), 102);
    EXPECT_EQ(cart.calculateTotal(), 11000);

    cart.removeProduct(102);

    EXPECT_TRUE(cart.empty());
}

TEST_F(CartTest, RemoveMissingProduct)
{
    EXPECT_THROW(cart.removeProduct(999),ShopException);
}

TEST_F(CartTest, ChangeQuantity)
{
    cart.addProduct(milk, 3, 50);

    cart.changeQuantity(101, 5, 50);

    ASSERT_EQ(cart.getItems().size(), 1u);

    EXPECT_EQ(cart.getItems()[0].getQuantity(), 5);
    EXPECT_EQ(cart.calculateTotal(), 44995);

    cart.changeQuantity(101, 1, 50);

    EXPECT_EQ(cart.getItems()[0].getQuantity(), 1);
    EXPECT_EQ(cart.calculateTotal(), 8999);
}

TEST_F(CartTest, InvalidQuantityChange)
{
    cart.addProduct(milk, 3, 50);

    EXPECT_THROW(cart.changeQuantity(101, 0, 50),ShopException);
    EXPECT_THROW(cart.changeQuantity(101, -1, 50),ShopException);
    EXPECT_THROW(cart.changeQuantity(101, 51, 50), ShopException);

    ASSERT_EQ(cart.getItems().size(), 1u);

    EXPECT_EQ(cart.getItems()[0].getQuantity(), 3);
}

TEST_F(CartTest, ChangeMissingProduct)
{
    EXPECT_THROW(cart.changeQuantity(999, 5, 50), ShopException);
}

TEST_F(CartTest, ClearCart)
{
    cart.addProduct(milk, 3, 50);
    cart.addProduct(bread, 2, 30);

    cart.clear();

    EXPECT_TRUE(cart.empty());
    EXPECT_TRUE(cart.getItems().empty());
    EXPECT_EQ(cart.calculateTotal(), 0);
}

TEST_F(CartTest, TotalOverflow)
{
    const long long max_price = std::numeric_limits<long long>::max();

    Product expensive(103, "Expensive Product", "Other", max_price, "123458");

    cart.addProduct(expensive, 1, 10);
    cart.addProduct(milk, 1, 50);

    EXPECT_THROW(cart.calculateTotal(), ShopException);
}

TEST_F(CartTest, MaximumValidTotal)
{
    const long long max_price = std::numeric_limits<long long>::max();

    Product expensive(103, "Expensive Product", "Other", max_price - 8999, "123458");

    cart.addProduct(expensive, 1, 10);
    cart.addProduct(milk, 1, 50);

    EXPECT_EQ(cart.calculateTotal(), max_price);
}

TEST_F(CartTest, ItemTotalOverflow)
{
    const long long max_price = std::numeric_limits<long long>::max();

    Product expensive(103, "Expensive Product", "Other", max_price, "123458");

    cart.addProduct(expensive, 2, 10);

    EXPECT_THROW(cart.calculateTotal(), ShopException);
}

TEST_F(CartTest, InventoryIntegration)
{
    Database database(":memory:");

    database.initialize();

    Inventory inventory(database);

    inventory.addProduct(milk, 50);

    cart.addProduct(inventory.getProduct(101), 3, inventory.getStock(101));

    EXPECT_EQ(cart.calculateTotal(), 26997);
    EXPECT_EQ(inventory.getStock(101), 50);

    cart.clear();

    EXPECT_EQ(inventory.getStock(101), 50);
}