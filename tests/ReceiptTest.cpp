#include <gtest/gtest.h>
#include <limits>

#include "Receipt.h"
#include "ShopException.h"

class ReceiptTest : public testing::Test
{
protected:
    Cart cart;

    Product milk{101, "Milk", "Dairy", 8999, "123456"};
    Product bread{102, "Bread", "Bakery", 5500, "123457"};

    Quote quote{135488, 16198, 33872, 6774, 56844, 78644, "SHOP500", true};

    PaymentResult payment{ true, "Card", 78644, ""};

    const int id = 1;
    const std::string date = "08.12.2026 17:00:00";

    void SetUp() override
    {
        cart.addProduct(milk, 12, 50);
        cart.addProduct(bread, 5, 30);
    }
};

TEST_F(ReceiptTest, InitializationConstructor)
{
    Receipt receipt(id, date, cart, quote, payment);

    EXPECT_EQ(receipt.getId(), id);
    EXPECT_EQ(receipt.getDate(), date);

    ASSERT_EQ(receipt.getItems().size(), 2u);

    EXPECT_EQ(receipt.getItems()[0].getProduct().getName(), "Milk");
    EXPECT_EQ(receipt.getItems()[0].getProduct().getPrice(), 8999);
    EXPECT_EQ(receipt.getItems()[0].getQuantity(), 12);

    EXPECT_EQ(receipt.getItems()[1].getProduct().getName(), "Bread");
    EXPECT_EQ(receipt.getItems()[1].getProduct().getPrice(), 5500);
    EXPECT_EQ(receipt.getItems()[1].getQuantity(), 5);

    EXPECT_EQ(receipt.getQuote().subtotal, 135488);
    EXPECT_EQ(receipt.getQuote().quantityDiscount, 16198);
    EXPECT_EQ(receipt.getQuote().promoDiscount, 33872);
    EXPECT_EQ(receipt.getQuote().loyaltyDiscount, 6774);
    EXPECT_EQ(receipt.getQuote().totalDiscount, 56844);
    EXPECT_EQ(receipt.getQuote().total, 78644);
    EXPECT_EQ(receipt.getQuote().promoCode, "SHOP500");
    EXPECT_TRUE(receipt.getQuote().loyaltyCardActive);

    EXPECT_TRUE(receipt.getPayment().success);
    EXPECT_EQ(receipt.getPayment().method, "Card");
    EXPECT_EQ(receipt.getPayment().paid, 78644);
    EXPECT_TRUE(receipt.getPayment().error.empty());
}

TEST_F(ReceiptTest, InvalidId)
{
    EXPECT_THROW(Receipt(0, date, cart, quote, payment), ShopException);
    EXPECT_THROW(Receipt(-1, date, cart, quote, payment), ShopException);
}

TEST_F(ReceiptTest, InvalidDate)
{
    EXPECT_THROW(Receipt(id, "", cart, quote, payment), ShopException);
}

TEST_F(ReceiptTest, EmptyCart)
{
    cart.clear();

    EXPECT_THROW(Receipt(id, date, cart, quote, payment), ShopException);
}

TEST_F(ReceiptTest, InvalidSubtotal)
{
    quote.subtotal = 10000;

    EXPECT_THROW(Receipt(id, date, cart, quote, payment), ShopException);
}

TEST_F(ReceiptTest, InvalidDiscount)
{
    quote.totalDiscount = -1;

    EXPECT_THROW(Receipt(id, date, cart, quote, payment), ShopException);

    quote.totalDiscount = quote.subtotal + 1;

    EXPECT_THROW(Receipt(id, date, cart, quote, payment), ShopException);
}

TEST_F(ReceiptTest, InvalidTotal)
{
    quote.total = 10000;

    EXPECT_THROW(Receipt(id, date, cart, quote, payment), ShopException);
}

TEST_F(ReceiptTest, FailedPayment)
{
    payment.success = false;
    payment.paid = 0;
    payment.error = "Card payment declined";

    EXPECT_THROW(Receipt(id, date, cart, quote, payment), ShopException);
}

TEST_F(ReceiptTest, InvalidPaidAmount)
{
    payment.paid = quote.total - 1;

    EXPECT_THROW(Receipt(id, date, cart, quote, payment), ShopException);

    payment.paid = quote.total + 1;

    EXPECT_THROW(Receipt(id, date, cart, quote, payment), ShopException);
}

TEST_F(ReceiptTest, InvalidPaymentResult)
{
    payment.method.clear();

    EXPECT_THROW(Receipt(id, date, cart, quote, payment), ShopException);

    payment.method = "Card";
    payment.error = "Unexpected payment error";

    EXPECT_THROW(Receipt(id, date, cart, quote, payment), ShopException);
}

TEST_F(ReceiptTest, IndependentSnapshot)
{
    Receipt receipt(id, date, cart, quote, payment);

    cart.changeQuantity(101, 1, 50);
    cart.removeProduct(102);
    cart.clear();

    milk.setPrice(15000);

    quote = Quote{};
    payment = PaymentResult{};

    ASSERT_EQ(receipt.getItems().size(), 2u);

    EXPECT_EQ(receipt.getItems()[0].getQuantity(), 12);
    EXPECT_EQ(receipt.getItems()[0].getProduct().getPrice(), 8999);
    EXPECT_EQ(receipt.getItems()[1].getQuantity(), 5);

    EXPECT_EQ(receipt.getQuote().subtotal, 135488);
    EXPECT_EQ(receipt.getQuote().total, 78644);
    EXPECT_EQ(receipt.getQuote().promoCode, "SHOP500");

    EXPECT_TRUE(receipt.getPayment().success);
    EXPECT_EQ(receipt.getPayment().paid, 78644);
}

TEST_F(ReceiptTest, ToString)
{
    Receipt receipt(id, date, cart, quote, payment);

    std::string text = receipt.toString();

    EXPECT_NE(text.find("Receipt ID: 1"), std::string::npos);
    EXPECT_NE(text.find(date), std::string::npos);

    EXPECT_NE(text.find("Milk"), std::string::npos);
    EXPECT_NE(text.find("Bread"), std::string::npos);

    EXPECT_NE(text.find("12 x 89.99 = 1079.88 RUB"), std::string::npos);
    EXPECT_NE(text.find("5 x 55.00 = 275.00 RUB"), std::string::npos);

    EXPECT_NE(text.find("Subtotal: 1354.88 RUB"), std::string::npos);
    EXPECT_NE(text.find("Quantity discount: 161.98 RUB"), std::string::npos);
    EXPECT_NE(text.find("Promo code: SHOP500"), std::string::npos);
    EXPECT_NE(text.find("Promo discount: 338.72 RUB"), std::string::npos);
    EXPECT_NE(text.find("Loyalty discount: 67.74 RUB"), std::string::npos);
    EXPECT_NE(text.find("Total discount: 568.44 RUB"), std::string::npos);

    EXPECT_NE(text.find("Total: 786.44 RUB"), std::string::npos);
    EXPECT_NE(text.find("Payment method: Card"), std::string::npos);
    EXPECT_NE(text.find("Paid: 786.44 RUB"), std::string::npos);
    EXPECT_NE(text.find("Thank you for your purchase!"), std::string::npos);
}

TEST_F(ReceiptTest, MoneyFormatting)
{
    Cart small_cart;

    Product product(103, "Product", "Other", 5, "123458");

    small_cart.addProduct(product, 1, 10);

    Quote small_quote{5, 0, 0, 0, 0, 5, "", false };

    PaymentResult small_payment{true, "QR", 5, "" };

    Receipt receipt(id, date, small_cart, small_quote, small_payment);

    std::string text = receipt.toString();

    EXPECT_NE(text.find("1 x 0.05 = 0.05 RUB"), std::string::npos);
    EXPECT_NE(text.find("Subtotal: 0.05 RUB"), std::string::npos);
    EXPECT_NE(text.find("Total discount: 0.00 RUB"), std::string::npos);
    EXPECT_NE(text.find("Total: 0.05 RUB"), std::string::npos);
    EXPECT_NE(text.find("Paid: 0.05 RUB"), std::string::npos);
}

TEST_F(ReceiptTest, CartTotalOverflow)
{
    cart.clear();

    const long long max_price = std::numeric_limits<long long>::max();

    Product expensive(103, "Expensive Product", "Other", max_price, "123458");

    cart.addProduct(expensive, 2, 50);

    EXPECT_THROW(Receipt(id, date, cart, quote, payment), ShopException);
}