#include <gtest/gtest.h>

#include "PaymentResult.h"

TEST(PaymentResultTest, DefaultInitialization)
{
    PaymentResult result;

    EXPECT_FALSE(result.success);
    EXPECT_TRUE(result.method.empty());
    EXPECT_EQ(result.paid, 0);
    EXPECT_TRUE(result.error.empty());
}

TEST(PaymentResultTest, SuccessfulPayment)
{
    PaymentResult result{true, "Card", 78644, ""};

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.method, "Card");
    EXPECT_EQ(result.paid, 78644);
    EXPECT_TRUE(result.error.empty());
}

TEST(PaymentResultTest, FailedPayment)
{
    PaymentResult result {false, "Card", 0, "Card payment declined"};

    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.method, "Card");
    EXPECT_EQ(result.paid, 0);
    EXPECT_EQ(result.error, "Card payment declined");
}

TEST(PaymentResultTest, IndependentCopy)
{
    PaymentResult result{true, "Card", 78644, ""};

    PaymentResult copy = result;

    copy.success = false;
    copy.method = "QR";
    copy.paid = 0;
    copy.error = "QR payment declined";

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.method, "Card");
    EXPECT_EQ(result.paid, 78644);
    EXPECT_TRUE(result.error.empty());
}