#include <gtest/gtest.h>
#include <type_traits>
#include <array>
#include "Discount.h"
#include "QuantityDiscount.h"
#include "PromoCodeDiscount.h"
#include "LoyaltyCardDiscount.h"
#include "ShopException.h"

class DiscountTest : public testing::Test
{
protected:
    Cart cart;

    Product milk{101, "Milk", "Dairy", 8999, "123456"};
    Product bread{102, "Bread", "Bakery", 5500, "123457"};

    QuantityDiscount quantity_discount{1, "Quantity discount"};
};

TEST_F(DiscountTest, ClassProperties)
{
    EXPECT_TRUE(std::is_abstract<Discount>::value);
    EXPECT_TRUE(std::has_virtual_destructor<Discount>::value);
}

TEST_F(DiscountTest, InitializationConstructor)
{
    const Discount& discount = quantity_discount;

    EXPECT_EQ(discount.getId(), 1);
    EXPECT_EQ(discount.getName(), "Quantity discount");
}

TEST_F(DiscountTest, InvalidId)
{
    EXPECT_THROW(QuantityDiscount(0, "Quantity discount"),ShopException);
    EXPECT_THROW(QuantityDiscount(-1, "Quantity discount"),ShopException);
}

TEST_F(DiscountTest, InvalidName)
{
    EXPECT_THROW(QuantityDiscount(1, ""),ShopException);
}

TEST_F(DiscountTest, Polymorphism)
{
    cart.addProduct(milk, 11, 50);

    const Discount* discount = &quantity_discount;

    EXPECT_EQ(discount->calculate(cart), 14848);
}

TEST_F(DiscountTest, CombinedDiscounts)
{
    cart.addProduct(milk, 12, 50);
    cart.addProduct(bread, 5, 30);

    PromoCodeDiscount promo500(3, "Promo 500", "SHOP500", 50000);

    LoyaltyCardDiscount loyalty_card(5, "Loyalty card");

    std::array<const Discount*, 3> discounts  {&quantity_discount, &promo500, &loyalty_card};

    EXPECT_EQ(discounts[0]->calculate(cart), 16198);
    EXPECT_EQ(discounts[1]->calculate(cart), 33872);
    EXPECT_EQ(discounts[2]->calculate(cart), 6774);

    long long total_discount = 0;

    for (const Discount* discount : discounts)
    {
        total_discount += discount->calculate(cart);
    }

    EXPECT_EQ(cart.calculateTotal(), 135488);
    EXPECT_EQ(total_discount, 56844);
    EXPECT_EQ(cart.calculateTotal() - total_discount,78644);
}