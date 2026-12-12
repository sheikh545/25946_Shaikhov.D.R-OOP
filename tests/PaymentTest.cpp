#include <gtest/gtest.h>
#include <type_traits>
#include <array>
#include "Payment.h"
#include "CardPayment.h"
#include "QRPayment.h"

#include "ShopException.h"
#include "Inventory.h"
#include "Cart.h"
#include "QuantityDiscount.h"
#include "PromoCodeDiscount.h"
#include "LoyaltyCardDiscount.h"
#include "Database.h"

class PaymentTest : public testing::Test
{
protected:
    CardPayment card_success{true};
    CardPayment card_failure{false};

    QRPayment qr_success{true};
    QRPayment qr_failure{false};

    const long long total = 78644;
};

TEST_F(PaymentTest, ClassProperties)
{
    EXPECT_TRUE(std::is_abstract<Payment>::value);
    EXPECT_TRUE(std::has_virtual_destructor<Payment>::value);
}

TEST_F(PaymentTest, SuccessfulPolymorphism)
{
    std::array<const Payment*, 2> payments{ &card_success, &qr_success};

    for (const Payment* payment : payments)
    {
        PaymentResult result = payment->pay(total);

        EXPECT_TRUE(result.success);
        EXPECT_EQ(result.paid, total);
        EXPECT_TRUE(result.error.empty());
    }

    EXPECT_EQ(payments[0]->pay(total).method, "Card");
    EXPECT_EQ(payments[1]->pay(total).method, "QR");
}

TEST_F(PaymentTest, FailedPolymorphism)
{
    std::array<const Payment*, 2> payments { &card_failure, &qr_failure};

    for (const Payment* payment : payments)
    {
        PaymentResult result = payment->pay(total);

        EXPECT_FALSE(result.success);
        EXPECT_EQ(result.paid, 0);
        EXPECT_FALSE(result.error.empty());
    }

    EXPECT_EQ(payments[0]->pay(total).method, "Card");
    EXPECT_EQ(payments[1]->pay(total).method, "QR");
}

TEST_F(PaymentTest, InvalidPaymentAmount)
{
    std::array<const Payment*, 4> payments { &card_success, &card_failure, &qr_success, &qr_failure};

    for (const Payment* payment : payments)
    {
        EXPECT_THROW(payment->pay(0), ShopException);
        EXPECT_THROW(payment->pay(-100), ShopException);
    }
}

TEST_F(PaymentTest, SuccessfulPurchaseIntegration)
{
    Database database(":memory:");

    database.initialize();

    Inventory inventory(database);
    Cart cart;

    Product milk(101, "Milk", "Dairy", 8999, "123456");
    Product bread(102, "Bread", "Bakery", 5500, "123457");

    inventory.addProduct(milk, 50);
    inventory.addProduct(bread, 30);

    cart.addProduct( inventory.getProduct(101), 12, inventory.getStock(101));

    cart.addProduct( inventory.getProduct(102), 5, inventory.getStock(102));

    QuantityDiscount quantity_discount( 1, "Quantity discount");
    PromoCodeDiscount promo500( 3, "Promo 500", "SHOP500", 50000);
    LoyaltyCardDiscount loyalty_card( 5, "Loyalty card");

    long long subtotal = cart.calculateTotal();
    long long total_discount = quantity_discount.calculate(cart) + promo500.calculate(cart) + loyalty_card.calculate(cart);
    long long final_total = subtotal - total_discount;

    EXPECT_EQ(subtotal, 135488);
    EXPECT_EQ(total_discount, 56844);
    EXPECT_EQ(final_total, 78644);

    PaymentResult result = card_success.pay(final_total);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.paid, 78644);
    EXPECT_EQ(result.method, "Card");

    EXPECT_FALSE(cart.empty());

    EXPECT_EQ(inventory.getStock(101), 50);
    EXPECT_EQ(inventory.getStock(102), 30);
}

TEST_F(PaymentTest, FailedPurchaseIntegration)
{
    Database database(":memory:");

    database.initialize();

    Inventory inventory(database);
    Cart cart;

    Product milk(101, "Milk", "Dairy", 8999, "123456");

    inventory.addProduct(milk, 50);

    cart.addProduct(inventory.getProduct(101), 12, inventory.getStock(101));

    QuantityDiscount quantity_discount( 1, "Quantity discount");

    long long final_total = cart.calculateTotal() - quantity_discount.calculate(cart);

    PaymentResult result = qr_failure.pay(final_total);

    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.paid, 0);
    EXPECT_EQ(result.method, "QR");

    EXPECT_FALSE(cart.empty());

    ASSERT_EQ(cart.getItems().size(), 1u);

    EXPECT_EQ(cart.getItems()[0].getQuantity(), 12);
    EXPECT_EQ(cart.calculateTotal(), 107988);

    EXPECT_EQ(inventory.getStock(101), 50);
}