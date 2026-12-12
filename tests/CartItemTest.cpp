#include <gtest/gtest.h>
#include <limits>
#include "CartItem.h"
#include "ShopException.h"

class CartItemTest : public testing::Test
{
protected:
    Product milk{101, "Milk", "Dairy", 8999, "123456"};
    CartItem item{milk, 3};
};

TEST_F(CartItemTest, InitializationConstructor)
{
    EXPECT_EQ(item.getProduct().getId(), 101);
    EXPECT_EQ(item.getProduct().getName(), "Milk");
    EXPECT_EQ(item.getProduct().getPrice(), 8999);
    EXPECT_EQ(item.getQuantity(), 3);
}

TEST_F(CartItemTest, CalculateTotal)
{
    EXPECT_EQ(item.calculateTotal(), 26997);
}

TEST_F(CartItemTest, SetQuantity)
{
    item.setQuantity(5);

    EXPECT_EQ(item.getQuantity(), 5);
    EXPECT_EQ(item.calculateTotal(), 44995);
}

TEST_F(CartItemTest, InvalidConstructor)
{
    EXPECT_THROW(CartItem(milk, 0), ShopException);
    EXPECT_THROW(CartItem(milk, -1), ShopException);
}

TEST_F(CartItemTest, InvalidQuantity)
{
    EXPECT_THROW(item.setQuantity(0), ShopException);
    EXPECT_THROW(item.setQuantity(-5), ShopException);

    EXPECT_EQ(item.getQuantity(), 3);
    EXPECT_EQ(item.calculateTotal(), 26997);
}

TEST_F(CartItemTest, IndependentProduct)
{
    milk.setPrice(5000);
    milk.setName("New Milk");

    EXPECT_EQ(item.getProduct().getPrice(), 8999);
    EXPECT_EQ(item.getProduct().getName(), "Milk");
    EXPECT_EQ(item.calculateTotal(), 26997);
}

TEST_F(CartItemTest, PriceOverflow)
{
    const long long max_price = std::numeric_limits<long long>::max();

    Product expensive(102, "Expensive Product", "Other", max_price, "123457");
    CartItem expensive_item(expensive, 2);

    EXPECT_THROW(expensive_item.calculateTotal(), ShopException);
}

TEST_F(CartItemTest, MaximumValidTotal)
{
    const long long max_price = std::numeric_limits<long long>::max();

    Product expensive(102, "Expensive Product", "Other", max_price, "123457");
    CartItem expensive_item(expensive, 1);

    EXPECT_EQ(expensive_item.calculateTotal(), max_price);
}