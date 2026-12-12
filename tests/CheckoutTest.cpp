#include <gtest/gtest.h>
#include <limits>

#include "Checkout.h"
#include "CardPayment.h"
#include "QRPayment.h"
#include "ShopException.h"
#include "Database.h"
#include <QDateTime>
#include <QString>

namespace
{
    class TrackingPayment : public Payment
    {
        mutable int calls = 0;

    public:
        PaymentResult pay(long long total) const override
        {
            ++calls;

            validateTotal(total);

            return PaymentResult{ true, "Card", total, "" };
        }

        int getCalls() const
        {
            return calls;
        }
    };
}

class InvalidAmountPayment : public CardPayment
{
public:
    InvalidAmountPayment() : CardPayment(true)
    {
    }

    PaymentResult pay(long long total) const override
    {
        PaymentResult result = CardPayment::pay(total);

        result.paid -= 1;

        return result;
    }
};

class CheckoutTest : public testing::Test
{
protected:
    Database database{ ":memory:" };

    Inventory inventory{database};
    Checkout checkout{inventory};

    Product milk{101, "Milk", "Dairy", 8999, "123456"};
    Product bread{102, "Bread", "Bakery", 5500, "123457"};

    CardPayment card_success{true};
    CardPayment card_failure{false};

    QRPayment qr_success{true};
    QRPayment qr_failure{false};

    TrackingPayment tracking_payment;

    const int receipt_id = 1;

    void SetUp() override
    {
        database.initialize();
        database.seedDefaultPromoCodes();
        inventory.addProduct(milk, 50);
        inventory.addProduct(bread, 30);
    }

    Quote preparePurchase()
    {
        checkout.addProduct(101, 12);
        checkout.addProduct(102, 5);

        checkout.activateLoyaltyCard();

        return checkout.calculateQuote();
    }

    void expectPurchaseUnchanged()
    {
        ASSERT_EQ(checkout.getCart().getItems().size(), 2u);

        EXPECT_EQ(checkout.getCart().getItems()[0].getQuantity(), 12);
        EXPECT_EQ(checkout.getCart().getItems()[1].getQuantity(), 5);

        EXPECT_TRUE(checkout.getActivePromoCode().empty());
        EXPECT_TRUE(checkout.isLoyaltyCardActive());

        EXPECT_EQ(checkout.calculateQuote().subtotal, 135488);
        EXPECT_EQ(checkout.calculateQuote().total, 112516);
    }
};


TEST_F(CheckoutTest, InitialState)
{
    EXPECT_TRUE(checkout.getCart().empty());
    EXPECT_TRUE(checkout.getActivePromoCode().empty());
    EXPECT_FALSE(checkout.isLoyaltyCardActive());

    Quote quote = checkout.calculateQuote();

    EXPECT_EQ(quote.subtotal, 0);
    EXPECT_EQ(quote.totalDiscount, 0);
    EXPECT_EQ(quote.total, 0);
}

TEST_F(CheckoutTest, SearchProducts)
{
    std::vector<Product> products = checkout.searchProducts("");

    EXPECT_EQ(products.size(), 2u);

    products = checkout.searchProducts("Milk");

    ASSERT_EQ(products.size(), 1u);
    EXPECT_EQ(products[0].getId(), 101);

    products = checkout.searchProducts("", "Bakery");

    ASSERT_EQ(products.size(), 1u);
    EXPECT_EQ(products[0].getId(), 102);

    products = checkout.searchProducts("Milk", "Bakery");

    EXPECT_TRUE(products.empty());

    products = checkout.searchProducts("Unknown product");

    EXPECT_TRUE(products.empty());
}

TEST_F(CheckoutTest, AddProduct)
{
    checkout.addProduct(101);
    checkout.addProduct(101, 2);
    checkout.addProduct(102, 1);

    const std::vector<CartItem>& items = checkout.getCart().getItems();

    ASSERT_EQ(items.size(), 2u);

    EXPECT_EQ(items[0].getProduct().getId(), 101);
    EXPECT_EQ(items[0].getQuantity(), 3);

    EXPECT_EQ(items[1].getProduct().getId(), 102);
    EXPECT_EQ(items[1].getQuantity(), 1);

    EXPECT_EQ(checkout.getCart().calculateTotal(), 32497);

    EXPECT_EQ(inventory.getStock(101), 50);
    EXPECT_EQ(inventory.getStock(102), 30);
}

TEST_F(CheckoutTest, AddByBarcode)
{
    checkout.addBarcode("123456");
    checkout.addBarcode("123456", 2);

    const std::vector<CartItem>& items = checkout.getCart().getItems();

    ASSERT_EQ(items.size(), 1u);

    EXPECT_EQ(items[0].getProduct().getId(), 101);
    EXPECT_EQ(items[0].getQuantity(), 3);

    EXPECT_EQ(checkout.getCart().calculateTotal(), 26997);
}

TEST_F(CheckoutTest, InvalidProduct)
{
    EXPECT_THROW(checkout.addProduct(999), ShopException);
    EXPECT_THROW(checkout.addBarcode("999999"), ShopException);

    EXPECT_TRUE(checkout.getCart().empty());
}

TEST_F(CheckoutTest, InvalidQuantity)
{
    EXPECT_THROW(checkout.addProduct(101, 0), ShopException);
    EXPECT_THROW(checkout.addProduct(101, -1), ShopException);
    EXPECT_THROW(checkout.addBarcode("123456", -1), ShopException);

    EXPECT_TRUE(checkout.getCart().empty());
}

TEST_F(CheckoutTest, InsufficientStock)
{
    EXPECT_THROW(checkout.addProduct(101, 51), ShopException);

    EXPECT_TRUE(checkout.getCart().empty());

    checkout.addProduct(101, 50);

    EXPECT_THROW(checkout.addProduct(101, 1), ShopException);

    ASSERT_EQ(checkout.getCart().getItems().size(), 1u);

    EXPECT_EQ(checkout.getCart().getItems()[0].getQuantity(), 50);
    EXPECT_EQ(inventory.getStock(101), 50);
}

TEST_F(CheckoutTest, ChangeQuantity)
{
    checkout.addProduct(101, 3);

    checkout.changeQuantity(101, 5);

    ASSERT_EQ(checkout.getCart().getItems().size(), 1u);

    EXPECT_EQ(checkout.getCart().getItems()[0].getQuantity(), 5);
    EXPECT_EQ(checkout.getCart().calculateTotal(), 44995);
}

TEST_F(CheckoutTest, InvalidQuantityChange)
{
    checkout.addProduct(101, 3);

    EXPECT_THROW(checkout.changeQuantity(101, 0), ShopException);
    EXPECT_THROW(checkout.changeQuantity(101, -1), ShopException);
    EXPECT_THROW(checkout.changeQuantity(101, 51), ShopException);
    EXPECT_THROW(checkout.changeQuantity(102, 5), ShopException);
    EXPECT_THROW(checkout.changeQuantity(999, 5), ShopException);

    ASSERT_EQ(checkout.getCart().getItems().size(), 1u);

    EXPECT_EQ(checkout.getCart().getItems()[0].getQuantity(), 3);
}

TEST_F(CheckoutTest, RemoveProduct)
{
    checkout.addProduct(101, 3);
    checkout.addProduct(102, 2);

    checkout.removeProduct(101);

    ASSERT_EQ(checkout.getCart().getItems().size(), 1u);

    EXPECT_EQ(checkout.getCart().getItems()[0].getProduct().getId(), 102);
    EXPECT_EQ(checkout.getCart().calculateTotal(), 11000);

    EXPECT_THROW(checkout.removeProduct(101), ShopException);

    checkout.removeProduct(102);

    EXPECT_TRUE(checkout.getCart().empty());
}

TEST_F(CheckoutTest, ClearCart)
{
    preparePurchase();

    checkout.clearCart();

    EXPECT_TRUE(checkout.getCart().empty());
    EXPECT_TRUE(checkout.getActivePromoCode().empty());
    EXPECT_FALSE(checkout.isLoyaltyCardActive());

    Quote quote = checkout.calculateQuote();

    EXPECT_EQ(quote.subtotal, 0);
    EXPECT_EQ(quote.totalDiscount, 0);
    EXPECT_EQ(quote.total, 0);

    EXPECT_EQ(inventory.getStock(101), 50);
    EXPECT_EQ(inventory.getStock(102), 30);
}

TEST_F(CheckoutTest, QuantityDiscount)
{
    checkout.addProduct(101, 10);

    Quote quote = checkout.calculateQuote();

    EXPECT_EQ(quote.quantityDiscount, 0);
    EXPECT_EQ(quote.total, 89990);

    checkout.changeQuantity(101, 11);

    quote = checkout.calculateQuote();

    EXPECT_EQ(quote.subtotal, 98989);
    EXPECT_EQ(quote.quantityDiscount, 14848);
    EXPECT_EQ(quote.totalDiscount, 14848);
    EXPECT_EQ(quote.total, 84141);
}

TEST_F(CheckoutTest, PromoCodes)
{
    checkout.addProduct(101, 10);
    checkout.addProduct(102, 2);

    checkout.applyPromoCode("SHOP100");

    Quote quote = checkout.calculateQuote();

    EXPECT_EQ(quote.promoCode, "SHOP100");
    EXPECT_EQ(quote.promoDiscount, 10000);
    EXPECT_EQ(quote.total, 90990);

    checkout.applyPromoCode("SHOP500");

    quote = checkout.calculateQuote();

    EXPECT_EQ(quote.promoCode, "SHOP500");
    EXPECT_EQ(quote.promoDiscount, 25247);
    EXPECT_EQ(quote.total, 75743);

    checkout.applyPromoCode("SHOP1000");

    quote = checkout.calculateQuote();

    EXPECT_EQ(quote.promoCode, "SHOP1000");
    EXPECT_EQ(quote.promoDiscount, 25247);
    EXPECT_EQ(quote.total, 75743);
}

TEST_F(CheckoutTest, InvalidPromoCode)
{
    EXPECT_THROW(checkout.applyPromoCode("UNKNOWN"), ShopException);
    EXPECT_THROW(checkout.applyPromoCode(""), ShopException);

    EXPECT_TRUE(checkout.getActivePromoCode().empty());

    checkout.applyPromoCode("SHOP500");

    EXPECT_THROW(checkout.applyPromoCode("shop500"), ShopException);
    EXPECT_THROW(checkout.applyPromoCode("UNKNOWN"), ShopException);

    EXPECT_EQ(checkout.getActivePromoCode(), "SHOP500");
}

TEST_F(CheckoutTest, RemovePromoCode)
{
    checkout.addProduct(101, 10);
    checkout.applyPromoCode("SHOP500");

    EXPECT_EQ(checkout.calculateQuote().promoDiscount, 22497);

    checkout.removePromoCode();

    Quote quote = checkout.calculateQuote();

    EXPECT_TRUE(checkout.getActivePromoCode().empty());
    EXPECT_TRUE(quote.promoCode.empty());
    EXPECT_EQ(quote.promoDiscount, 0);
    EXPECT_EQ(quote.total, 89990);

    checkout.removePromoCode();

    EXPECT_TRUE(checkout.getActivePromoCode().empty());
}

TEST_F(CheckoutTest, LoyaltyCard)
{
    checkout.addProduct(101, 10);
    checkout.addProduct(102, 2);

    EXPECT_EQ(checkout.calculateQuote().loyaltyDiscount, 0);

    checkout.activateLoyaltyCard();

    Quote quote = checkout.calculateQuote();

    EXPECT_TRUE(checkout.isLoyaltyCardActive());
    EXPECT_TRUE(quote.loyaltyCardActive);
    EXPECT_EQ(quote.loyaltyDiscount, 5049);
    EXPECT_EQ(quote.total, 95941);

    checkout.activateLoyaltyCard();

    EXPECT_EQ(checkout.calculateQuote().loyaltyDiscount, 5049);

    checkout.deactivateLoyaltyCard();

    quote = checkout.calculateQuote();

    EXPECT_FALSE(checkout.isLoyaltyCardActive());
    EXPECT_FALSE(quote.loyaltyCardActive);
    EXPECT_EQ(quote.loyaltyDiscount, 0);
    EXPECT_EQ(quote.total, 100990);
}

TEST_F(CheckoutTest, CombinedDiscounts)
{
    Quote quote = preparePurchase();

    EXPECT_EQ(quote.subtotal, 135488);
    EXPECT_EQ(quote.quantityDiscount, 16198);
    EXPECT_EQ(quote.promoDiscount, 0);
    EXPECT_EQ(quote.loyaltyDiscount, 6774);
    EXPECT_EQ(quote.totalDiscount, 22972);
    EXPECT_EQ(quote.total, 112516);
    EXPECT_TRUE(quote.promoCode.empty());
    EXPECT_TRUE(quote.loyaltyCardActive);
}

TEST_F(CheckoutTest, RecalculateAfterQuantityChange)
{
    preparePurchase();

    checkout.changeQuantity(101, 10);

    Quote quote = checkout.calculateQuote();

    EXPECT_EQ(quote.subtotal, 117490);
    EXPECT_EQ(quote.quantityDiscount, 0);
    EXPECT_EQ(quote.promoDiscount, 0);
    EXPECT_EQ(quote.loyaltyDiscount, 5874);
    EXPECT_EQ(quote.totalDiscount, 5874);
    EXPECT_EQ(quote.total, 111616);
    EXPECT_TRUE(quote.promoCode.empty());
    EXPECT_TRUE(quote.loyaltyCardActive);

    checkout.applyPromoCode("SHOP500");

    quote = checkout.calculateQuote();

    EXPECT_EQ(quote.subtotal, 117490);
    EXPECT_EQ(quote.quantityDiscount, 0);
    EXPECT_EQ(quote.promoDiscount, 29372);
    EXPECT_EQ(quote.loyaltyDiscount, 0);
    EXPECT_EQ(quote.totalDiscount, 29372);
    EXPECT_EQ(quote.total, 88118);
    EXPECT_EQ(quote.promoCode, "SHOP500");
    EXPECT_TRUE(quote.loyaltyCardActive);
}

TEST_F(CheckoutTest, EmptyCartWithDiscounts)
{
    checkout.applyPromoCode("SHOP500");
    checkout.activateLoyaltyCard();

    Quote quote = checkout.calculateQuote();

    EXPECT_EQ(quote.subtotal, 0);
    EXPECT_EQ(quote.quantityDiscount, 0);
    EXPECT_EQ(quote.promoDiscount, 0);
    EXPECT_EQ(quote.loyaltyDiscount, 0);
    EXPECT_EQ(quote.totalDiscount, 0);
    EXPECT_EQ(quote.total, 0);

    EXPECT_EQ(quote.promoCode, "SHOP500");
    EXPECT_TRUE(quote.loyaltyCardActive);
}

TEST_F(CheckoutTest, SuccessfulCardPurchase)
{
    Quote quote = preparePurchase();

    Receipt receipt = checkout.completePurchase(card_success, quote);

    EXPECT_EQ(receipt.getId(), receipt_id);
    EXPECT_FALSE(receipt.getDate().empty());

    ASSERT_EQ(receipt.getItems().size(), 2u);

    EXPECT_EQ(receipt.getItems()[0].getQuantity(), 12);
    EXPECT_EQ(receipt.getItems()[1].getQuantity(), 5);

    EXPECT_EQ(receipt.getQuote().subtotal, 135488);
    EXPECT_EQ(receipt.getQuote().totalDiscount, 22972);
    EXPECT_EQ(receipt.getQuote().total, 112516);

    EXPECT_TRUE(receipt.getPayment().success);
    EXPECT_EQ(receipt.getPayment().method, "Card");
    EXPECT_EQ(receipt.getPayment().paid, 112516);

    EXPECT_EQ(inventory.getStock(101), 38);
    EXPECT_EQ(inventory.getStock(102), 25);

    EXPECT_TRUE(checkout.getCart().empty());
    EXPECT_TRUE(checkout.getActivePromoCode().empty());
    EXPECT_FALSE(checkout.isLoyaltyCardActive());

    EXPECT_EQ(checkout.calculateQuote().total, 0);
}

TEST_F(CheckoutTest, SuccessfulQRPurchase)
{
    Quote quote = preparePurchase();

    Receipt receipt = checkout.completePurchase(qr_success, quote);

    EXPECT_TRUE(receipt.getPayment().success);
    EXPECT_EQ(receipt.getPayment().method, "QR");
    EXPECT_EQ(receipt.getPayment().paid, 112516);

    EXPECT_EQ(inventory.getStock(101), 38);
    EXPECT_EQ(inventory.getStock(102), 25);

    EXPECT_TRUE(checkout.getCart().empty());
    EXPECT_TRUE(checkout.getActivePromoCode().empty());
    EXPECT_FALSE(checkout.isLoyaltyCardActive());
}

TEST_F(CheckoutTest, DeclinedPayment)
{
    Quote quote = preparePurchase();

    EXPECT_THROW(checkout.completePurchase(card_failure, quote), ShopException);

    expectPurchaseUnchanged();

    EXPECT_EQ(inventory.getStock(101), 50);
    EXPECT_EQ(inventory.getStock(102), 30);

    EXPECT_THROW(checkout.completePurchase(qr_failure, quote), ShopException);

    expectPurchaseUnchanged();

    EXPECT_EQ(inventory.getStock(101), 50);
    EXPECT_EQ(inventory.getStock(102), 30);
}

TEST_F(CheckoutTest, RetryAfterDecline)
{
    Quote quote = preparePurchase();

    EXPECT_THROW(checkout.completePurchase(card_failure, quote), ShopException);

    expectPurchaseUnchanged();

    Receipt receipt = checkout.completePurchase(qr_success, quote);

    EXPECT_TRUE(receipt.getPayment().success);
    EXPECT_EQ(receipt.getPayment().method, "QR");
    EXPECT_EQ(receipt.getPayment().paid, 112516);

    EXPECT_EQ(inventory.getStock(101), 38);
    EXPECT_EQ(inventory.getStock(102), 25);

    EXPECT_TRUE(checkout.getCart().empty());
}

TEST_F(CheckoutTest, EmptyPurchase)
{
    Quote quote = checkout.calculateQuote();

    EXPECT_THROW(checkout.completePurchase(tracking_payment, quote), ShopException);

    EXPECT_EQ(tracking_payment.getCalls(), 0);
    EXPECT_TRUE(checkout.getCart().empty());

    EXPECT_EQ(inventory.getStock(101), 50);
    EXPECT_EQ(inventory.getStock(102), 30);
}

TEST_F(CheckoutTest, StockChanged)
{
    Quote quote = preparePurchase();

    inventory.setStock(102, 4);

    EXPECT_THROW(checkout.completePurchase(tracking_payment, quote), ShopException);

    EXPECT_EQ(tracking_payment.getCalls(), 0);

    EXPECT_EQ(inventory.getStock(101), 50);
    EXPECT_EQ(inventory.getStock(102), 4);

    expectPurchaseUnchanged();
}

TEST_F(CheckoutTest, PriceChanged)
{
    Quote quote = preparePurchase();

    bread.setPrice(7000);

    inventory.updateProduct(bread);

    EXPECT_THROW(checkout.completePurchase(tracking_payment, quote), ShopException);

    EXPECT_EQ(tracking_payment.getCalls(), 0);

    EXPECT_EQ(inventory.getStock(101), 50);
    EXPECT_EQ(inventory.getStock(102), 30);

    EXPECT_EQ(inventory.getProduct(102).getPrice(), 7000);

    expectPurchaseUnchanged();

    EXPECT_EQ(checkout.getCart().getItems()[1].getProduct().getPrice(), 5500);
}

TEST_F(CheckoutTest, ChangedQuote)
{
    Quote quote = preparePurchase();

    Quote changed = quote;
    ++changed.subtotal;

    EXPECT_THROW(checkout.completePurchase(tracking_payment, changed), ShopException);

    changed = quote;
    ++changed.quantityDiscount;

    EXPECT_THROW(checkout.completePurchase(tracking_payment, changed), ShopException);

    changed = quote;
    ++changed.promoDiscount;

    EXPECT_THROW(checkout.completePurchase(tracking_payment, changed), ShopException);

    changed = quote;
    ++changed.loyaltyDiscount;

    EXPECT_THROW(checkout.completePurchase(tracking_payment, changed), ShopException);

    changed = quote;
    ++changed.totalDiscount;

    EXPECT_THROW(checkout.completePurchase(tracking_payment, changed), ShopException);

    changed = quote;
    ++changed.total;

    EXPECT_THROW(checkout.completePurchase(tracking_payment, changed), ShopException);

    changed = quote;
    changed.promoCode = "SHOP100";

    EXPECT_THROW(checkout.completePurchase(tracking_payment, changed), ShopException);

    changed = quote;
    changed.loyaltyCardActive = false;

    EXPECT_THROW(checkout.completePurchase(tracking_payment, changed), ShopException);

    EXPECT_EQ(tracking_payment.getCalls(), 0);

    EXPECT_EQ(inventory.getStock(101), 50);
    EXPECT_EQ(inventory.getStock(102), 30);

    expectPurchaseUnchanged();
}

TEST_F(CheckoutTest, QuoteChangedAfterCartUpdate)
{
    Quote old_quote = preparePurchase();

    checkout.changeQuantity(101, 11);

    Quote new_quote = checkout.calculateQuote();

    EXPECT_NE(old_quote.total, new_quote.total);

    EXPECT_THROW(checkout.completePurchase(tracking_payment, old_quote), ShopException);

    EXPECT_EQ(tracking_payment.getCalls(), 0);

    EXPECT_EQ(inventory.getStock(101), 50);
    EXPECT_EQ(inventory.getStock(102), 30);

    Receipt receipt = checkout.completePurchase(tracking_payment, new_quote);

    EXPECT_EQ(tracking_payment.getCalls(), 1);

    EXPECT_EQ(receipt.getPayment().paid, new_quote.total);

    EXPECT_EQ(inventory.getStock(101), 39);
    EXPECT_EQ(inventory.getStock(102), 25);

    EXPECT_TRUE(checkout.getCart().empty());
}

TEST_F(CheckoutTest, AutomaticReceiptDate)
{
    Quote quote = preparePurchase();

    qint64 before = QDateTime::currentSecsSinceEpoch();

    Receipt receipt = checkout.completePurchase(card_success, quote);

    qint64 after = QDateTime::currentSecsSinceEpoch();

    QDateTime receipt_date = QDateTime::fromString(QString::fromStdString(receipt.getDate()), "dd.MM.yyyy HH:mm:ss");

    ASSERT_TRUE(receipt_date.isValid());

    EXPECT_GE(receipt_date.toSecsSinceEpoch(), before);
    EXPECT_LE(receipt_date.toSecsSinceEpoch(), after);

    EXPECT_EQ(database.getReceipt(receipt.getId()).getDate(), receipt.getDate());

    EXPECT_TRUE(checkout.getCart().empty());
}

TEST_F(CheckoutTest, IndependentCheckouts)
{
    Checkout second_checkout(inventory);

    Quote first_quote = preparePurchase();

    EXPECT_TRUE(second_checkout.getCart().empty());
    EXPECT_TRUE(second_checkout.getActivePromoCode().empty());
    EXPECT_FALSE(second_checkout.isLoyaltyCardActive());

    second_checkout.addProduct(101, 45);

    Quote second_quote = second_checkout.calculateQuote();

    checkout.completePurchase(card_success, first_quote);

    EXPECT_EQ(inventory.getStock(101), 38);
    EXPECT_EQ(inventory.getStock(102), 25);

    EXPECT_TRUE(checkout.getCart().empty());

    EXPECT_FALSE(second_checkout.getCart().empty());

    EXPECT_THROW(second_checkout.completePurchase(tracking_payment, second_quote), ShopException);

    EXPECT_EQ(tracking_payment.getCalls(), 0);

    ASSERT_EQ(second_checkout.getCart().getItems().size(), 1u);

    EXPECT_EQ(second_checkout.getCart().getItems()[0].getQuantity(), 45);

    EXPECT_EQ(inventory.getStock(101), 38);
    EXPECT_EQ(inventory.getStock(102), 25);
}

TEST_F(CheckoutTest, ReceiptAfterInventoryUpdate)
{
    Quote quote = preparePurchase();

    Receipt receipt = checkout.completePurchase(card_success, quote);

    milk.setPrice(15000);
    milk.setName("New Milk");

    inventory.updateProduct(milk);

    checkout.addProduct(101, 1);

    EXPECT_EQ(checkout.getCart().calculateTotal(), 15000);

    ASSERT_EQ(receipt.getItems().size(), 2u);

    EXPECT_EQ(receipt.getItems()[0].getProduct().getName(), "Milk");
    EXPECT_EQ(receipt.getItems()[0].getProduct().getPrice(), 8999);
    EXPECT_EQ(receipt.getItems()[0].getQuantity(), 12);

    EXPECT_EQ(receipt.getQuote().subtotal, 135488);
    EXPECT_EQ(receipt.getQuote().total, 112516);
    EXPECT_EQ(receipt.getPayment().paid, 112516);
}

TEST_F(CheckoutTest, CartTotalOverflow)
{
    const long long max_price = std::numeric_limits<long long>::max();

    Product expensive(103, "Expensive Product", "Other", max_price, "123458");

    inventory.addProduct(expensive, 2);

    checkout.addProduct(103, 2);

    EXPECT_THROW(checkout.calculateQuote(), ShopException);

    Quote quote;

    EXPECT_THROW(checkout.completePurchase(tracking_payment, quote), ShopException);

    EXPECT_EQ(tracking_payment.getCalls(), 0);

    EXPECT_EQ(inventory.getStock(103), 2);
    EXPECT_FALSE(checkout.getCart().empty());
}

TEST_F(CheckoutTest, PromoCodeFromDatabase)
{
    PromoCodeDiscount promo(6, "Weekend promo", "WEEKEND100", 10000);

    database.addPromoCode(promo);

    checkout.addProduct(101, 10);

    checkout.applyPromoCode("WEEKEND100");

    Quote quote = checkout.calculateQuote();

    EXPECT_EQ(quote.promoCode, "WEEKEND100");
    EXPECT_EQ(quote.subtotal, 89990);
    EXPECT_EQ(quote.promoDiscount, 10000);
    EXPECT_EQ(quote.total, 79990);
}

TEST_F(CheckoutTest, PurchaseStoredInDatabase)
{
    Quote quote = preparePurchase();

    Receipt receipt = checkout.completePurchase(card_success, quote);

    ASSERT_EQ(database.getReceipts().size(), 1u);

    Receipt loaded = database.getReceipt(receipt.getId());

    EXPECT_EQ(receipt.getId(), 1);

    EXPECT_EQ(loaded.toString(), receipt.toString());

    EXPECT_EQ(loaded.getQuote().total, 112516);
    EXPECT_EQ(loaded.getPayment().paid, 112516);

    EXPECT_EQ(database.getStock(101), 38);
    EXPECT_EQ(database.getStock(102), 25);

    EXPECT_TRUE(checkout.getCart().empty());
}

TEST_F(CheckoutTest, FailedPurchaseNotStored)
{
    Quote quote = preparePurchase();

    EXPECT_THROW(checkout.completePurchase(card_failure, quote), ShopException);

    EXPECT_TRUE(database.getReceipts().empty());

    EXPECT_EQ(database.getStock(101), 50);
    EXPECT_EQ(database.getStock(102), 30);

    expectPurchaseUnchanged();
}

TEST_F(CheckoutTest, AutomaticReceiptIds)
{
    checkout.addProduct(101, 1);

    Quote first_quote = checkout.calculateQuote();

    Receipt first = checkout.completePurchase(card_success, first_quote);

    checkout.addProduct(102, 1);

    Quote second_quote = checkout.calculateQuote();

    Receipt second = checkout.completePurchase(card_success, second_quote);

    EXPECT_EQ(first.getId(), 1);
    EXPECT_EQ(second.getId(), 2);

    EXPECT_EQ(database.getReceipts().size(), 2u);

    EXPECT_EQ(database.getStock(101), 49);
    EXPECT_EQ(database.getStock(102), 29);
}

TEST_F(CheckoutTest, InvalidPaymentAmount)
{
    Quote quote = preparePurchase();

    InvalidAmountPayment payment;

    try
    {
        checkout.completePurchase(payment, quote);

        FAIL() << "Expected ShopException";
    }
    catch (const ShopException& e)
    {
        EXPECT_STREQ(e.what(), "Invalid payment amount");
    }

    EXPECT_EQ(inventory.getStock(101), 50);
    EXPECT_EQ(inventory.getStock(102), 30);

    EXPECT_TRUE(database.getReceipts().empty());

    expectPurchaseUnchanged();
}