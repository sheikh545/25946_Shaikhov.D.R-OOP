#include <gtest/gtest.h>
#include <limits>
#include "QuantityDiscount.h"
#include "ShopException.h"

class QuantityDiscountTest : public testing::Test
{
protected:
    Cart cart;

    Product milk{101, "Milk", "Dairy", 8999, "123456"};
    Product bread{102, "Bread", "Bakery", 5500, "123457"};

    QuantityDiscount discount{1, "Quantity discount"};
};

TEST_F(QuantityDiscountTest, EmptyCart)
{
    EXPECT_EQ(discount.calculate(cart), 0);
}

TEST_F(QuantityDiscountTest, BelowAndAtThreshold)
{
    cart.addProduct(milk, 1, 50);

    EXPECT_EQ(discount.calculate(cart), 0);

    cart.changeQuantity(101, 9, 50);

    EXPECT_EQ(discount.calculate(cart), 0);

    cart.changeQuantity(101, 10, 50);

    EXPECT_EQ(discount.calculate(cart), 0);
}

TEST_F(QuantityDiscountTest, AboveThreshold)
{
    cart.addProduct(milk, 11, 50);

    EXPECT_EQ(discount.calculate(cart), 14848);

    cart.changeQuantity(101, 20, 50);

    EXPECT_EQ(discount.calculate(cart), 26997);
}

TEST_F(QuantityDiscountTest, MultipleDiscountedProducts)
{
    cart.addProduct(milk, 11, 50);
    cart.addProduct(bread, 12, 30);

    EXPECT_EQ(discount.calculate(cart), 24748);
}

TEST_F(QuantityDiscountTest, DifferentProductsNotCombined)
{
    cart.addProduct(milk, 6, 50);
    cart.addProduct(bread, 6, 30);

    EXPECT_EQ(discount.calculate(cart), 0);
}

TEST_F(QuantityDiscountTest, RoundingPerItem)
{
    Product first(103, "First", "Other", 1, "123458");
    Product second(104, "Second", "Other", 1, "123459");

    cart.addProduct(first, 11, 50);
    cart.addProduct(second, 11, 50);

    EXPECT_EQ(cart.calculateTotal(), 22);
    EXPECT_EQ(discount.calculate(cart), 2);
}

TEST_F(QuantityDiscountTest, MaximumSafeCalculation)
{
    const long long max_price = std::numeric_limits<long long>::max();

    Product expensive(103, "Expensive Product", "Other", max_price / 11, "123458");

    cart.addProduct(expensive, 11, 50);

    long long total = cart.calculateTotal();
    long long expected = (total / 20) * 3 + (total % 20) * 3 / 20;

    EXPECT_EQ(discount.calculate(cart), expected);
}

TEST_F(QuantityDiscountTest, CartTotalOverflow)
{
    const long long max_price = std::numeric_limits<long long>::max();

    Product expensive(103, "Expensive Product", "Other", max_price, "123458");

    cart.addProduct(expensive, 1, 50);
    cart.addProduct(milk, 1, 50);

    EXPECT_THROW(discount.calculate(cart), ShopException);
}

TEST_F(QuantityDiscountTest, ItemTotalOverflow)
{
    const long long max_price = std::numeric_limits<long long>::max();

    Product expensive(103, "Expensive Product", "Other", max_price, "123458");

    cart.addProduct(expensive, 11, 50);

    EXPECT_THROW(discount.calculate(cart), ShopException);
}

TEST_F(QuantityDiscountTest, CartStateUnchanged)
{
    cart.addProduct(milk, 11, 50);
    cart.addProduct(bread, 2, 30);

    EXPECT_EQ(discount.calculate(cart), 14848);

    ASSERT_EQ(cart.getItems().size(), 2u);

    EXPECT_EQ(cart.getItems()[0].getQuantity(), 11);
    EXPECT_EQ(cart.getItems()[0].getProduct().getPrice(), 8999);

    EXPECT_EQ(cart.getItems()[1].getQuantity(), 2);
    EXPECT_EQ(cart.getItems()[1].getProduct().getPrice(), 5500);

    EXPECT_EQ(cart.calculateTotal(), 109989);
}