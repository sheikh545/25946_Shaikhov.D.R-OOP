#include <gtest/gtest.h>
#include <limits>
#include "QRPayment.h"
#include "ShopException.h"

class QRPaymentTest : public testing::Test
{
protected:
    QRPayment qr_success{true};
    QRPayment qr_failure{false};

    const long long total = 78644;
};

TEST_F(QRPaymentTest, DefaultConstructor)
{
    QRPayment qr;

    PaymentResult result = qr.pay(total);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.method, "QR");
    EXPECT_EQ(result.paid, total);
    EXPECT_TRUE(result.error.empty());
}

TEST_F(QRPaymentTest, SuccessfulPayment)
{
    PaymentResult result = qr_success.pay(total);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.method, "QR");
    EXPECT_EQ(result.paid, total);
    EXPECT_TRUE(result.error.empty());
}

TEST_F(QRPaymentTest, DeclinedPayment)
{
    PaymentResult result = qr_failure.pay(total);

    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.method, "QR");
    EXPECT_EQ(result.paid, 0);
    EXPECT_EQ(result.error, "QR payment declined");
}

TEST_F(QRPaymentTest, ZeroAmount)
{
    EXPECT_THROW(qr_success.pay(0), ShopException);
    EXPECT_THROW(qr_failure.pay(0), ShopException);
}

TEST_F(QRPaymentTest, NegativeAmount)
{
    EXPECT_THROW(qr_success.pay(-1), ShopException);
    EXPECT_THROW(qr_success.pay(-10000), ShopException);
}

TEST_F(QRPaymentTest, MinimumValidAmount)
{
    PaymentResult result = qr_success.pay(1);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.paid, 1);
    EXPECT_TRUE(result.error.empty());
}

TEST_F(QRPaymentTest, MaximumValidAmount)
{
    const long long max_amount = std::numeric_limits<long long>::max();

    PaymentResult result = qr_success.pay(max_amount);

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.paid, max_amount);
    EXPECT_TRUE(result.error.empty());
}

TEST_F(QRPaymentTest, MinimumInvalidAmount)
{
    const long long min_amount = std::numeric_limits<long long>::min();

    EXPECT_THROW( qr_success.pay(min_amount), ShopException);
}

TEST_F(QRPaymentTest, RepeatedPayments)
{
    PaymentResult first = qr_success.pay(10000);
    PaymentResult second = qr_success.pay(50000);

    EXPECT_TRUE(first.success);
    EXPECT_TRUE(second.success);

    EXPECT_EQ(first.paid, 10000);
    EXPECT_EQ(second.paid, 50000);
}

TEST_F(QRPaymentTest, RepeatedDeclinedPayments)
{
    PaymentResult first = qr_failure.pay(10000);
    PaymentResult second = qr_failure.pay(50000);

    EXPECT_FALSE(first.success);
    EXPECT_FALSE(second.success);

    EXPECT_EQ(first.paid, 0);
    EXPECT_EQ(second.paid, 0);

    EXPECT_EQ(first.error, "QR payment declined");
    EXPECT_EQ(second.error, "QR payment declined");
}