#include <gtest/gtest.h>
#include <limits>
#include "PromoCodeDiscount.h"
#include "ShopException.h"

class PromoCodeDiscountTest : public testing::Test
{
protected:
    Cart cart;

    Product milk{101, "Milk", "Dairy", 8999, "123456"};
    Product bread{102, "Bread", "Bakery", 5500, "123457"};

    PromoCodeDiscount promo100 {2, "Promo 100", "SHOP100", 10000};
    PromoCodeDiscount promo500 { 3, "Promo 500", "SHOP500", 50000};
    PromoCodeDiscount promo1000{ 4, "Promo 1000", "SHOP1000", 100000};
};

TEST_F(PromoCodeDiscountTest, InitializationConstructor)
{
    EXPECT_EQ(promo100.getId(), 2);
    EXPECT_EQ(promo100.getName(), "Promo 100");
    EXPECT_EQ(promo100.getCode(), "SHOP100");
    EXPECT_EQ(promo100.getAmount(), 10000);

    EXPECT_EQ(promo500.getCode(), "SHOP500");
    EXPECT_EQ(promo500.getAmount(), 50000);

    EXPECT_EQ(promo1000.getCode(), "SHOP1000");
    EXPECT_EQ(promo1000.getAmount(), 100000);
}

TEST_F(PromoCodeDiscountTest, InvalidCode)
{
    EXPECT_THROW(PromoCodeDiscount(2, "Promo 100", "", 10000), ShopException);
}

TEST_F(PromoCodeDiscountTest, InvalidAmount)
{
    EXPECT_THROW(PromoCodeDiscount(2, "Promo", "TEST", 0),ShopException);
    EXPECT_THROW(PromoCodeDiscount(2, "Promo", "TEST", -100),ShopException);
    EXPECT_THROW(PromoCodeDiscount(2, "Promo", "TEST", 20000),ShopException);
    EXPECT_THROW(PromoCodeDiscount(2, "Promo", "TEST", 100001),ShopException);
}

TEST_F(PromoCodeDiscountTest, EmptyCart)
{
    EXPECT_EQ(promo100.calculate(cart), 0);
    EXPECT_EQ(promo500.calculate(cart), 0);
    EXPECT_EQ(promo1000.calculate(cart), 0);
}

TEST_F(PromoCodeDiscountTest, FullPromoAmount)
{
    cart.addProduct(milk, 50, 50);
    cart.addProduct(bread, 2, 30);

    EXPECT_EQ(cart.calculateTotal(), 460950);

    EXPECT_EQ(promo100.calculate(cart), 10000);
    EXPECT_EQ(promo500.calculate(cart), 50000);
    EXPECT_EQ(promo1000.calculate(cart), 100000);
}

TEST_F(PromoCodeDiscountTest, MaximumDiscountLimit)
{
    cart.addProduct(milk, 10, 50);
    cart.addProduct(bread, 2, 30);

    EXPECT_EQ(cart.calculateTotal(), 100990);

    EXPECT_EQ(promo100.calculate(cart), 10000);
    EXPECT_EQ(promo500.calculate(cart), 25247);
    EXPECT_EQ(promo1000.calculate(cart), 25247);

    cart.clear();

    cart.addProduct(bread, 2, 30);

    EXPECT_EQ(promo100.calculate(cart), 2750);
    EXPECT_EQ(promo500.calculate(cart), 2750);
    EXPECT_EQ(promo1000.calculate(cart), 2750);
}

TEST_F(PromoCodeDiscountTest, BoundaryValues)
{
    Product product(103, "Product", "Other", 1, "123458");

    cart.addProduct(product, 39999, 50000);

    EXPECT_EQ(promo100.calculate(cart), 9999);

    cart.changeQuantity(103, 40000, 50000);

    EXPECT_EQ(promo100.calculate(cart), 10000);

    cart.changeQuantity(103, 40001, 50000);

    EXPECT_EQ(promo100.calculate(cart), 10000);
}

TEST_F(PromoCodeDiscountTest, Rounding)
{
    Product product(103, "Product", "Other", 1, "123458");

    cart.addProduct(product, 1, 10);

    EXPECT_EQ(promo100.calculate(cart), 0);

    cart.changeQuantity(103, 3, 10);

    EXPECT_EQ(promo100.calculate(cart), 0);

    cart.changeQuantity(103, 4, 10);

    EXPECT_EQ(promo100.calculate(cart), 1);

    cart.changeQuantity(103, 5, 10);

    EXPECT_EQ(promo100.calculate(cart), 1);
}

TEST_F(PromoCodeDiscountTest, MaximumSafeCalculation)
{
    const long long max_price = std::numeric_limits<long long>::max();
    Product expensive(103, "Expensive Product", "Other", max_price, "123458");

    cart.addProduct(expensive, 1, 50);

    EXPECT_EQ(promo1000.calculate(cart), 100000);
}

TEST_F(PromoCodeDiscountTest, CartTotalOverflow)
{
    const long long max_price = std::numeric_limits<long long>::max();
    Product expensive(103, "Expensive Product", "Other", max_price, "123458");

    cart.addProduct(expensive, 1, 50);
    cart.addProduct(milk, 1, 50);

    EXPECT_THROW(promo1000.calculate(cart), ShopException);
}

TEST_F(PromoCodeDiscountTest, CartStateUnchanged)
{
    cart.addProduct(milk, 10, 50);
    cart.addProduct(bread, 2, 30);

    EXPECT_EQ(promo500.calculate(cart), 25247);

    ASSERT_EQ(cart.getItems().size(), 2u);

    EXPECT_EQ(cart.getItems()[0].getQuantity(), 10);
    EXPECT_EQ(cart.getItems()[0].getProduct().getPrice(), 8999);

    EXPECT_EQ(cart.getItems()[1].getQuantity(), 2);
    EXPECT_EQ(cart.getItems()[1].getProduct().getPrice(), 5500);

    EXPECT_EQ(cart.calculateTotal(), 100990);
}