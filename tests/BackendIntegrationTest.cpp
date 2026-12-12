#include <gtest/gtest.h>
#include <string>
#include <vector>

#include <QTemporaryDir>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QStringList>

#include "Database.h"
#include "Inventory.h"
#include "Checkout.h"
#include "CardPayment.h"
#include "QRPayment.h"
#include "ShopException.h"

class BackendIntegrationTest : public testing::Test
{
protected:
    Database database{":memory:"};

    Inventory inventory{database};
    Checkout checkout{inventory};

    CardPayment card_success{true};
    CardPayment card_failure{false};
    QRPayment qr_success{true};

    void SetUp() override
    {
        database.initialize();
        database.seedDefaultProducts();
        database.seedDefaultPromoCodes();
    }
};

TEST_F(BackendIntegrationTest, CompletePurchaseWithPromoCode)
{
    ASSERT_EQ(checkout.searchProducts("").size(), 36u);

    std::vector<Product> dairy = checkout.searchProducts("", "Молочные продукты");

    ASSERT_EQ(dairy.size(), 6u);

    checkout.addBarcode("2000000001012", 10);
    checkout.addProduct(201, 2);

    checkout.applyPromoCode("SHOP500");
    checkout.activateLoyaltyCard();

    Quote quote = checkout.calculateQuote();

    EXPECT_EQ(quote.subtotal, 100988);
    EXPECT_EQ(quote.quantityDiscount, 0);
    EXPECT_EQ(quote.promoDiscount, 25247);
    EXPECT_EQ(quote.loyaltyDiscount, 0);
    EXPECT_EQ(quote.totalDiscount, 25247);
    EXPECT_EQ(quote.total, 75741);

    Receipt receipt = checkout.completePurchase(card_success, quote);

    EXPECT_EQ(receipt.getId(), 1);
    EXPECT_FALSE(receipt.getDate().empty());

    EXPECT_EQ(receipt.getPayment().method, "Card");
    EXPECT_EQ(receipt.getPayment().paid, 75741);

    EXPECT_EQ(inventory.getStock(101), 40);
    EXPECT_EQ(inventory.getStock(201), 38);

    EXPECT_EQ(database.getReceipts().size(), 1u);
    EXPECT_EQ(database.getReceipt(receipt.getId()).toString(), receipt.toString());

    EXPECT_TRUE(checkout.getCart().empty());
    EXPECT_TRUE(checkout.getActivePromoCode().empty());
    EXPECT_FALSE(checkout.isLoyaltyCardActive());
}

TEST_F(BackendIntegrationTest, QuantityDiscountOverridesPromoCode)
{
    checkout.addProduct(101, 10);

    checkout.applyPromoCode("SHOP500");
    checkout.activateLoyaltyCard();

    EXPECT_EQ(checkout.getActivePromoCode(), "SHOP500");

    checkout.addProduct(101, 2);
    checkout.addProduct(201, 5);

    EXPECT_TRUE(checkout.getActivePromoCode().empty());

    EXPECT_THROW(checkout.applyPromoCode("SHOP100"), ShopException);

    Quote quote = checkout.calculateQuote();

    EXPECT_EQ(quote.subtotal, 135483);
    EXPECT_EQ(quote.quantityDiscount, 16198);
    EXPECT_EQ(quote.promoDiscount, 0);
    EXPECT_EQ(quote.loyaltyDiscount, 6774);
    EXPECT_EQ(quote.totalDiscount, 22972);
    EXPECT_EQ(quote.total, 112511);

    Receipt receipt = checkout.completePurchase(qr_success, quote);

    EXPECT_EQ(receipt.getPayment().method, "QR");
    EXPECT_EQ(receipt.getPayment().paid, 112511);

    EXPECT_EQ(inventory.getStock(101), 38);
    EXPECT_EQ(inventory.getStock(201), 35);

    EXPECT_EQ(database.getReceipts().size(), 1u);

    EXPECT_TRUE(checkout.getCart().empty());
}

TEST_F(BackendIntegrationTest, RetryPurchaseAfterPaymentFailure)
{
    checkout.addProduct(101, 5);
    checkout.applyPromoCode("SHOP100");
    checkout.activateLoyaltyCard();

    Quote quote = checkout.calculateQuote();

    EXPECT_THROW(checkout.completePurchase(card_failure, quote), ShopException);

    EXPECT_EQ(inventory.getStock(101), 50);
    EXPECT_TRUE(database.getReceipts().empty());

    EXPECT_FALSE(checkout.getCart().empty());
    EXPECT_EQ(checkout.getActivePromoCode(), "SHOP100");
    EXPECT_TRUE(checkout.isLoyaltyCardActive());

    EXPECT_EQ(checkout.calculateQuote().total, quote.total);

    Receipt receipt = checkout.completePurchase(qr_success, quote);

    EXPECT_EQ(receipt.getId(), 1);
    EXPECT_EQ(receipt.getPayment().method, "QR");
    EXPECT_EQ(receipt.getPayment().paid, quote.total);

    EXPECT_EQ(inventory.getStock(101), 45);
    EXPECT_EQ(database.getReceipts().size(), 1u);

    EXPECT_TRUE(checkout.getCart().empty());
}

TEST(BackendTransactionTest, RollbackAfterReceiptError)
{
    QStringList previous_connections = QSqlDatabase::connectionNames();

    Database database(":memory:");

    database.initialize();
    database.seedDefaultProducts();
    database.seedDefaultPromoCodes();

    Inventory inventory(database);
    Checkout checkout(inventory);
    CardPayment payment(true);

    QStringList connections = QSqlDatabase::connectionNames();

    for (const QString& name : previous_connections)
    {
        connections.removeAll(name);
    }

    ASSERT_EQ(connections.size(), 1);

    QString connection_name = connections[0];

    {
        QSqlQuery query(QSqlDatabase::database(connection_name, false));

        ASSERT_TRUE(query.exec(R"(
            CREATE TRIGGER reject_receipt_item BEFORE INSERT ON receipt_items
            WHEN NEW.product_id = 201
            BEGIN
                SELECT RAISE(ABORT, 'Test receipt error');
            END;)")) << query.lastError().text().toStdString();
    }

    checkout.addProduct(101, 12);
    checkout.addProduct(201, 5);
    checkout.activateLoyaltyCard();

    Quote quote = checkout.calculateQuote();

    EXPECT_THROW(checkout.completePurchase(payment, quote), ShopException);

    EXPECT_EQ(inventory.getStock(101), 50);
    EXPECT_EQ(inventory.getStock(201), 40);
    EXPECT_TRUE(database.getReceipts().empty());

    ASSERT_EQ(checkout.getCart().getItems().size(), 2u);

    EXPECT_EQ(checkout.getCart().getItems()[0].getQuantity(), 12);
    EXPECT_EQ(checkout.getCart().getItems()[1].getQuantity(), 5);
    EXPECT_TRUE(checkout.isLoyaltyCardActive());

    {
        QSqlQuery query(QSqlDatabase::database(connection_name, false));

        ASSERT_TRUE(query.exec("SELECT COUNT(*) FROM receipt_items"));
        ASSERT_TRUE(query.next());

        EXPECT_EQ(query.value(0).toInt(), 0);
    }

    {
        QSqlQuery query(QSqlDatabase::database(connection_name, false));

        ASSERT_TRUE(query.exec("DROP TRIGGER reject_receipt_item"));
    }

    Receipt receipt = checkout.completePurchase(payment, quote);

    EXPECT_EQ(receipt.getId(), 1);
    EXPECT_EQ(inventory.getStock(101), 38);
    EXPECT_EQ(inventory.getStock(201), 35);
    EXPECT_EQ(database.getReceipts().size(), 1u);

    EXPECT_TRUE(checkout.getCart().empty());
}

TEST(BackendPersistenceTest, RestartApplication)
{
    QTemporaryDir directory;

    ASSERT_TRUE(directory.isValid());

    std::string path = directory.filePath("shop.db").toStdString();

    std::string first_receipt_text;

    {
        Database database(path);

        database.initialize();
        database.seedDefaultProducts();
        database.seedDefaultPromoCodes();

        Inventory inventory(database);
        Checkout checkout(inventory);
        CardPayment payment(true);

        checkout.addProduct(101, 12);
        checkout.addProduct(201, 5);
        checkout.activateLoyaltyCard();

        Quote quote = checkout.calculateQuote();

        Receipt receipt = checkout.completePurchase(payment, quote);

        first_receipt_text = receipt.toString();

        EXPECT_EQ(receipt.getId(), 1);
        EXPECT_EQ(inventory.getStock(101), 38);
        EXPECT_EQ(inventory.getStock(201), 35);

        Product milk = inventory.getProduct(101);

        milk.setPrice(9999);

        inventory.updateProduct(milk);
    }

    {
        Database database(path);

        database.initialize();
        database.seedDefaultProducts();
        database.seedDefaultPromoCodes();

        Inventory inventory(database);
        Checkout checkout(inventory);
        QRPayment payment(true);

        EXPECT_EQ(inventory.searchProducts("").size(), 36u);
        EXPECT_EQ(database.getPromoCodes().size(), 3u);

        EXPECT_EQ(inventory.getStock(101), 38);
        EXPECT_EQ(inventory.getStock(201), 35);
        EXPECT_EQ(inventory.getProduct(101).getPrice(), 9999);

        ASSERT_EQ(database.getReceipts().size(), 1u);

        Receipt first = database.getReceipt(1);

        EXPECT_EQ(first.toString(), first_receipt_text);
        EXPECT_EQ(first.getItems()[0].getProduct().getPrice(), 8999);

        checkout.addProduct(101, 1);

        Quote quote = checkout.calculateQuote();

        Receipt second = checkout.completePurchase(payment, quote);

        EXPECT_EQ(second.getId(), 2);
        EXPECT_EQ(second.getQuote().total, 9999);

        EXPECT_EQ(inventory.getStock(101), 37);
        EXPECT_EQ(database.getReceipts().size(), 2u);
    }
}