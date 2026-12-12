#include <gtest/gtest.h>
#include <limits>
#include "LoyaltyCardDiscount.h"
#include "ShopException.h"

class LoyaltyCardDiscountTest : public testing::Test
{
protected:
    Cart cart;

    Product milk{101, "Milk", "Dairy", 8999, "123456"};
    Product bread{102, "Bread", "Bakery", 5500, "123457"};

    LoyaltyCardDiscount discount{5, "Loyalty card"};
};

TEST_F(LoyaltyCardDiscountTest, EmptyCart)
{
    EXPECT_EQ(discount.calculate(cart), 0);
}

TEST_F(LoyaltyCardDiscountTest, CalculateDiscount)
{
    cart.addProduct(milk, 10, 50);
    cart.addProduct(bread, 2, 30);

    EXPECT_EQ(cart.calculateTotal(), 100990);
    EXPECT_EQ(discount.calculate(cart), 5049);
    EXPECT_EQ(cart.calculateTotal() - discount.calculate(cart), 95941);
}

TEST_F(LoyaltyCardDiscountTest, Rounding)
{
    Product product(103, "Product", "Other", 1, "123458");

    cart.addProduct(product, 19, 50);

    EXPECT_EQ(discount.calculate(cart), 0);

    cart.changeQuantity(103, 20, 50);

    EXPECT_EQ(discount.calculate(cart), 1);

    cart.changeQuantity(103, 21, 50);

    EXPECT_EQ(discount.calculate(cart), 1);
}

TEST_F(LoyaltyCardDiscountTest, MaximumSafeCalculation)
{
    const long long max_price = std::numeric_limits<long long>::max();
    Product expensive(103, "Expensive Product", "Other", max_price, "123458");

    cart.addProduct(expensive, 1, 50);

    EXPECT_EQ(discount.calculate(cart), max_price / 20);
}

TEST_F(LoyaltyCardDiscountTest, CartTotalOverflow)
{
    const long long max_price = std::numeric_limits<long long>::max();

    Product expensive(103, "Expensive Product", "Other", max_price, "123458");
    cart.addProduct(expensive, 2, 50);

    EXPECT_THROW(discount.calculate(cart), ShopException);
}

TEST_F(LoyaltyCardDiscountTest, CartStateUnchanged)
{
    cart.addProduct(milk, 10, 50);
    cart.addProduct(bread, 2, 30);

    EXPECT_EQ(discount.calculate(cart), 5049);

    ASSERT_EQ(cart.getItems().size(), 2u);

    EXPECT_EQ(cart.getItems()[0].getQuantity(), 10);
    EXPECT_EQ(cart.getItems()[0].getProduct().getPrice(), 8999);

    EXPECT_EQ(cart.getItems()[1].getQuantity(), 2);
    EXPECT_EQ(cart.getItems()[1].getProduct().getPrice(), 5500);

    EXPECT_EQ(cart.calculateTotal(), 100990);
}