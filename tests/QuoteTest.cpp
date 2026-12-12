#include <gtest/gtest.h>

#include "Quote.h"

TEST(QuoteTest, DefaultInitialization)
{
    Quote quote;

    EXPECT_EQ(quote.subtotal, 0);
    EXPECT_EQ(quote.quantityDiscount, 0);
    EXPECT_EQ(quote.promoDiscount, 0);
    EXPECT_EQ(quote.loyaltyDiscount, 0);
    EXPECT_EQ(quote.totalDiscount, 0);
    EXPECT_EQ(quote.total, 0);
    EXPECT_TRUE(quote.promoCode.empty());
    EXPECT_FALSE(quote.loyaltyCardActive);
}

TEST(QuoteTest, AggregateInitialization)
{
    Quote quote{135488, 16198, 33872, 6774, 56844, 78644, "SHOP500", true};

    EXPECT_EQ(quote.subtotal, 135488);
    EXPECT_EQ(quote.quantityDiscount, 16198);
    EXPECT_EQ(quote.promoDiscount, 33872);
    EXPECT_EQ(quote.loyaltyDiscount, 6774);
    EXPECT_EQ(quote.totalDiscount, 56844);
    EXPECT_EQ(quote.total, 78644);
    EXPECT_EQ(quote.promoCode, "SHOP500");
    EXPECT_TRUE(quote.loyaltyCardActive);
}

TEST(QuoteTest, IndependentCopy)
{
    Quote quote{135488, 16198, 33872, 6774, 56844, 78644, "SHOP500", true};

    Quote copy = quote;

    copy.subtotal = 0;
    copy.quantityDiscount = 0;
    copy.promoDiscount = 0;
    copy.loyaltyDiscount = 0;
    copy.totalDiscount = 0;
    copy.total = 0;
    copy.promoCode.clear();
    copy.loyaltyCardActive = false;

    EXPECT_EQ(quote.subtotal, 135488);
    EXPECT_EQ(quote.quantityDiscount, 16198);
    EXPECT_EQ(quote.promoDiscount, 33872);
    EXPECT_EQ(quote.loyaltyDiscount, 6774);
    EXPECT_EQ(quote.totalDiscount, 56844);
    EXPECT_EQ(quote.total, 78644);
    EXPECT_EQ(quote.promoCode, "SHOP500");
    EXPECT_TRUE(quote.loyaltyCardActive);
}