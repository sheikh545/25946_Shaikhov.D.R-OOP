#include <gtest/gtest.h>
#include <limits>

#include "CardPayment.h"
#include "ShopException.h"

class CardPaymentTest : public testing::Test
{
protected:
    CardPayment card_success{true};
    CardPayment card_failure{false};

    const long long total = 78644;
};

TEST_F(CardPaymentTest, DefaultConstructor)
{
    CardPayment card;

    PaymentResult result = card.pay(total);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.method, "Card");
    EXPECT_EQ(result.paid, total);
    EXPECT_TRUE(result.error.empty());
}

TEST_F(CardPaymentTest, SuccessfulPayment)
{
    PaymentResult result = card_success.pay(total);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.method, "Card");
    EXPECT_EQ(result.paid, total);
    EXPECT_TRUE(result.error.empty());
}

TEST_F(CardPaymentTest, DeclinedPayment)
{
    PaymentResult result = card_failure.pay(total);

    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.method, "Card");
    EXPECT_EQ(result.paid, 0);
    EXPECT_EQ(result.error, "Card payment declined");
}

TEST_F(CardPaymentTest, ZeroAmount)
{
    EXPECT_THROW(card_success.pay(0), ShopException);
    EXPECT_THROW(card_failure.pay(0), ShopException);
}

TEST_F(CardPaymentTest, NegativeAmount)
{
    EXPECT_THROW(card_success.pay(-1), ShopException);
    EXPECT_THROW(card_success.pay(-10000), ShopException);
}

TEST_F(CardPaymentTest, MinimumValidAmount)
{
    PaymentResult result = card_success.pay(1);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.paid, 1);
    EXPECT_TRUE(result.error.empty());
}

TEST_F(CardPaymentTest, MaximumValidAmount)
{
    const long long max_amount = std::numeric_limits<long long>::max();

    PaymentResult result = card_success.pay(max_amount);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.paid, max_amount);
    EXPECT_TRUE(result.error.empty());
}

TEST_F(CardPaymentTest, MinimumInvalidAmount)
{
    const long long min_amount = std::numeric_limits<long long>::min();

    EXPECT_THROW( card_success.pay(min_amount), ShopException);
}

TEST_F(CardPaymentTest, RepeatedPayments)
{
    PaymentResult first = card_success.pay(10000);
    PaymentResult second = card_success.pay(50000);

    EXPECT_TRUE(first.success);
    EXPECT_TRUE(second.success);

    EXPECT_EQ(first.paid, 10000);
    EXPECT_EQ(second.paid, 50000);
}

TEST_F(CardPaymentTest, RepeatedDeclinedPayments)
{
    PaymentResult first = card_failure.pay(10000);
    PaymentResult second = card_failure.pay(50000);

    EXPECT_FALSE(first.success);
    EXPECT_FALSE(second.success);

    EXPECT_EQ(first.paid, 0);
    EXPECT_EQ(second.paid, 0);

    EXPECT_EQ(first.error, "Card payment declined");
    EXPECT_EQ(second.error, "Card payment declined");
}