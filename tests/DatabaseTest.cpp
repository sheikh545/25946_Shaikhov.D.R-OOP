#include <gtest/gtest.h>
#include <limits>
#include <type_traits>

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStringList>
#include <QTemporaryDir>

#include "Database.h"
#include "ShopException.h"

class DatabaseTest : public testing::Test
{
protected:
    QStringList previous_connections = QSqlDatabase::connectionNames();

    Database database{ ":memory:" };

    QString connection_name;

    Product milk{101, "Milk", "Dairy", 8999, "123456"};
    Product bread{102, "Bread", "Bakery", 5500, "123457"};
    Product cheese{103, "Cheese", "Dairy", 25900, "123458"};

    Quote quote{ 135488, 16198, 0, 6774, 22972, 112516, "", true };

    PaymentResult payment{ true, "Card", 112516, "" };

    const std::string date = "03.12.2026 17:00:00";

    void SetUp() override
    {
        QStringList connections = QSqlDatabase::connectionNames();

        for (const QString& name : previous_connections)
        {
            connections.removeAll(name);
        }

        ASSERT_EQ(connections.size(), 1);

        connection_name = connections[0];

        database.initialize();
    }

    void addProducts()
    {
        database.addProduct(milk, 50);
        database.addProduct(bread, 30);
        database.addProduct(cheese, 20);
    }

    Cart createCart() const
    {
        Cart cart;

        cart.addProduct(milk, 12, 50);
        cart.addProduct(bread, 5, 30);

        return cart;
    }

    bool executeSql(const QString& sql)
    {
        QSqlQuery query(QSqlDatabase::database(connection_name, false));

        return query.exec(sql);
    }
};

TEST(DatabaseConnectionTest, OpenAndCloseConnection)
{
    QStringList before = QSqlDatabase::connectionNames();

    {
        Database database(":memory:");

        EXPECT_TRUE(database.isOpen());
        EXPECT_EQ(QSqlDatabase::connectionNames().size(), before.size() + 1);
    }

    QStringList after = QSqlDatabase::connectionNames();

    before.sort();
    after.sort();

    EXPECT_EQ(before, after);
}

TEST(DatabaseConnectionTest, EmptyPath)
{
    EXPECT_THROW(Database(""), ShopException);
}

TEST(DatabaseConnectionTest, InvalidPath)
{
    QTemporaryDir directory;

    ASSERT_TRUE(directory.isValid());

    std::string path = directory.filePath("missing_directory/shop.db").toStdString();

    int count_before = QSqlDatabase::connectionNames().size();

    EXPECT_THROW(Database database(path), ShopException);

    EXPECT_EQ(QSqlDatabase::connectionNames().size(), count_before);
}

TEST(DatabaseConnectionTest, IndependentConnections)
{
    Database first(":memory:");

    first.initialize();

    {
        Database second(":memory:");

        second.initialize();

        EXPECT_TRUE(first.isOpen());
        EXPECT_TRUE(second.isOpen());

        Product milk(101, "Milk", "Dairy", 8999, "123456");

        first.addProduct(milk, 50);

        EXPECT_EQ(first.getStock(101), 50);
        EXPECT_THROW(second.getProduct(101), ShopException);
    }

    EXPECT_TRUE(first.isOpen());
    EXPECT_EQ(first.getStock(101), 50);
}

TEST(DatabaseConnectionTest, CopyAndMoveDisabled)
{
    EXPECT_FALSE(std::is_copy_constructible<Database>::value);
    EXPECT_FALSE(std::is_copy_assignable<Database>::value);
    EXPECT_FALSE(std::is_move_constructible<Database>::value);
    EXPECT_FALSE(std::is_move_assignable<Database>::value);
}

TEST(DatabaseConnectionTest, QueryBeforeInitialization)
{
    Database database(":memory:");

    EXPECT_THROW(database.getProduct(101), ShopException);

    EXPECT_NO_THROW(database.initialize());

    EXPECT_TRUE(database.searchProducts("").empty());
}

TEST_F(DatabaseTest, EmptyDatabase)
{
    EXPECT_TRUE(database.isOpen());
    EXPECT_TRUE(database.searchProducts("").empty());
    EXPECT_TRUE(database.getPromoCodes().empty());
    EXPECT_TRUE(database.getReceipts().empty());
}

TEST_F(DatabaseTest, RepeatedInitialization)
{
    addProducts();

    database.seedDefaultPromoCodes();

    Cart cart = createCart();

    database.commitPurchase(cart, quote, payment, date);

    EXPECT_NO_THROW(database.initialize());
    EXPECT_NO_THROW(database.initialize());

    EXPECT_EQ(database.searchProducts("").size(), 3u);
    EXPECT_EQ(database.getPromoCodes().size(), 3u);
    EXPECT_EQ(database.getReceipts().size(), 1u);

    EXPECT_EQ(database.getStock(101), 38);
    EXPECT_EQ(database.getStock(102), 25);
}

TEST_F(DatabaseTest, ForeignKeyConstraint)
{
    addProducts();

    EXPECT_FALSE(executeSql("INSERT INTO inventory (product_id, quantity) VALUES (999, 10)"));

    EXPECT_THROW(database.getStock(999), ShopException);
    EXPECT_EQ(database.getStock(101), 50);
}

TEST_F(DatabaseTest, StrictTypeConstraint)
{
    addProducts();

    EXPECT_FALSE(executeSql("UPDATE products SET price = 'invalid' WHERE id = 101"));

    EXPECT_EQ(database.getProduct(101).getPrice(), 8999);
}

TEST_F(DatabaseTest, DatabaseCheckConstraints)
{
    addProducts();

    EXPECT_FALSE(executeSql("UPDATE products SET price = -1 WHERE id = 101"));

    EXPECT_FALSE(executeSql("UPDATE products SET name = '' WHERE id = 101"));

    EXPECT_FALSE(executeSql("UPDATE inventory SET quantity = -1 WHERE product_id = 101"));

    EXPECT_FALSE(executeSql("UPDATE inventory SET quantity = 2147483648 WHERE product_id = 101"));

    EXPECT_EQ(database.getProduct(101).getPrice(), 8999);
    EXPECT_EQ(database.getProduct(101).getName(), "Milk");
    EXPECT_EQ(database.getStock(101), 50);
}

TEST_F(DatabaseTest, AddProduct)
{
    database.addProduct(milk, 50);

    Product product = database.getProduct(101);

    EXPECT_EQ(product.getId(), 101);
    EXPECT_EQ(product.getName(), "Milk");
    EXPECT_EQ(product.getCategory(), "Dairy");
    EXPECT_EQ(product.getPrice(), 8999);
    EXPECT_EQ(product.getBarcode(), "123456");

    EXPECT_EQ(database.getStock(101), 50);
}

TEST_F(DatabaseTest, AddProductWithZeroStock)
{
    database.addProduct(milk, 0);

    EXPECT_EQ(database.getProduct(101).getName(), "Milk");
    EXPECT_EQ(database.getStock(101), 0);
}

TEST_F(DatabaseTest, AddProductWithNegativeStock)
{
    EXPECT_THROW(database.addProduct(milk, -1), ShopException);

    EXPECT_TRUE(database.searchProducts("").empty());
}

TEST_F(DatabaseTest, DuplicateProductId)
{
    database.addProduct(milk, 50);

    Product duplicate(101, "Other Milk", "Dairy", 10000, "654321");

    EXPECT_THROW(database.addProduct(duplicate, 20), ShopException);

    EXPECT_EQ(database.searchProducts("").size(), 1u);
    EXPECT_EQ(database.getProduct(101).getName(), "Milk");
    EXPECT_EQ(database.getStock(101), 50);
}

TEST_F(DatabaseTest, DuplicateBarcode)
{
    database.addProduct(milk, 50);

    Product duplicate(104, "Other Milk", "Dairy", 10000, "123456");

    EXPECT_THROW(database.addProduct(duplicate, 20), ShopException);

    EXPECT_EQ(database.searchProducts("").size(), 1u);
    EXPECT_THROW(database.getProduct(104), ShopException);
    EXPECT_THROW(database.getStock(104), ShopException);
}

TEST_F(DatabaseTest, ProductNotFound)
{
    EXPECT_THROW(database.getProduct(999), ShopException);
}

TEST_F(DatabaseTest, IndependentProductCopy)
{
    database.addProduct(milk, 50);

    Product product = database.getProduct(101);

    product.setName("New Milk");
    product.setPrice(15000);

    EXPECT_EQ(database.getProduct(101).getName(), "Milk");
    EXPECT_EQ(database.getProduct(101).getPrice(), 8999);
}
TEST_F(DatabaseTest, UpdateProduct)
{
    addProducts();

    milk.setName("New Milk");
    milk.setCategory("Drinks");
    milk.setPrice(15000);
    milk.setBarcode("654321");

    database.updateProduct(milk);

    Product product = database.getProduct(101);

    EXPECT_EQ(product.getName(), "New Milk");
    EXPECT_EQ(product.getCategory(), "Drinks");
    EXPECT_EQ(product.getPrice(), 15000);
    EXPECT_EQ(product.getBarcode(), "654321");

    EXPECT_EQ(database.getStock(101), 50);

    EXPECT_THROW(database.findBarcode("123456"), ShopException);
}

TEST_F(DatabaseTest, UpdateUnchangedProduct)
{
    addProducts();

    EXPECT_NO_THROW(database.updateProduct(milk));

    EXPECT_EQ(database.getProduct(101).getPrice(), 8999);
}

TEST_F(DatabaseTest, UpdateMissingProduct)
{
    EXPECT_THROW(database.updateProduct(milk), ShopException);
}

TEST_F(DatabaseTest, UpdateWithDuplicateBarcode)
{
    addProducts();

    milk.setBarcode("123457");

    EXPECT_THROW(database.updateProduct(milk), ShopException);

    EXPECT_EQ(database.getProduct(101).getBarcode(), "123456");
    EXPECT_EQ(database.getProduct(102).getBarcode(), "123457");
}

TEST_F(DatabaseTest, FindBarcode)
{
    addProducts();

    Product product = database.findBarcode("123457");

    EXPECT_EQ(product.getId(), 102);
    EXPECT_EQ(product.getName(), "Bread");
}

TEST_F(DatabaseTest, BarcodeNotFound)
{
    EXPECT_THROW(database.findBarcode("999999"), ShopException);
}

TEST_F(DatabaseTest, BarcodeWithLeadingZeros)
{
    Product product(104, "Product", "Other", 1000, "000123");

    database.addProduct(product, 10);

    EXPECT_EQ(database.findBarcode("000123").getId(), 104);

    EXPECT_THROW(database.findBarcode("123"), ShopException);
}

TEST_F(DatabaseTest, SearchAllProducts)
{
    database.addProduct(cheese, 20);
    database.addProduct(bread, 30);
    database.addProduct(milk, 50);

    std::vector<Product> products = database.searchProducts("");

    ASSERT_EQ(products.size(), 3u);

    EXPECT_EQ(products[0].getId(), 101);
    EXPECT_EQ(products[1].getId(), 102);
    EXPECT_EQ(products[2].getId(), 103);
}

TEST_F(DatabaseTest, SearchByName)
{
    addProducts();

    Product chocolate_milk(104, "Chocolate Milk", "Dairy", 12000, "123459");

    database.addProduct(chocolate_milk, 20);

    std::vector<Product> products = database.searchProducts("Milk");

    ASSERT_EQ(products.size(), 2u);

    EXPECT_EQ(products[0].getId(), 101);
    EXPECT_EQ(products[1].getId(), 104);
}

TEST_F(DatabaseTest, SearchByCategory)
{
    addProducts();

    std::vector<Product> products = database.searchProducts("", "Dairy");

    ASSERT_EQ(products.size(), 2u);

    EXPECT_EQ(products[0].getId(), 101);
    EXPECT_EQ(products[1].getId(), 103);
}

TEST_F(DatabaseTest, SearchByNameAndCategory)
{
    addProducts();

    std::vector<Product> products = database.searchProducts("Milk", "Dairy");

    ASSERT_EQ(products.size(), 1u);

    EXPECT_EQ(products[0].getId(), 101);

    EXPECT_TRUE(database.searchProducts("Milk", "Bakery").empty());
}

TEST_F(DatabaseTest, SearchNotFound)
{
    addProducts();

    EXPECT_TRUE(database.searchProducts("Unknown").empty());
    EXPECT_TRUE(database.searchProducts("", "Unknown").empty());
}

TEST_F(DatabaseTest, CaseSensitiveSearch)
{
    addProducts();

    EXPECT_EQ(database.searchProducts("Milk").size(), 1u);
    EXPECT_TRUE(database.searchProducts("milk").empty());
    EXPECT_TRUE(database.searchProducts("", "dairy").empty());
}

TEST_F(DatabaseTest, SearchSpecialCharacters)
{
    Product product(104, "Farmer's Milk 100%", "Dairy", 10000, "123459");

    database.addProduct(product, 10);

    EXPECT_EQ(database.searchProducts("Farmer's").size(), 1u);
    EXPECT_EQ(database.searchProducts("%").size(), 1u);
    EXPECT_TRUE(database.searchProducts("_").empty());
}

TEST_F(DatabaseTest, SearchSqlInjection)
{
    addProducts();

    EXPECT_TRUE(database.searchProducts("' OR 1=1 --").empty());

    EXPECT_THROW(database.findBarcode("' OR 1=1 --"), ShopException);

    EXPECT_EQ(database.searchProducts("").size(), 3u);
}

TEST_F(DatabaseTest, GetAndSetStock)
{
    addProducts();

    EXPECT_EQ(database.getStock(101), 50);

    database.setStock(101, 38);

    EXPECT_EQ(database.getStock(101), 38);
    EXPECT_EQ(database.getStock(102), 30);
}

TEST_F(DatabaseTest, SetZeroStock)
{
    addProducts();

    database.setStock(101, 0);

    EXPECT_EQ(database.getStock(101), 0);
}

TEST_F(DatabaseTest, SetNegativeStock)
{
    addProducts();

    EXPECT_THROW(database.setStock(101, -1), ShopException);

    EXPECT_EQ(database.getStock(101), 50);
}

TEST_F(DatabaseTest, SetUnchangedStock)
{
    addProducts();

    EXPECT_NO_THROW(database.setStock(101, 50));

    EXPECT_EQ(database.getStock(101), 50);
}

TEST_F(DatabaseTest, StockNotFound)
{
    EXPECT_THROW(database.getStock(999), ShopException);

    EXPECT_THROW(database.setStock(999, 10), ShopException);
}

TEST_F(DatabaseTest, MaximumIntegerValues)
{
    const int max_quantity = std::numeric_limits<int>::max();
    const long long max_price = std::numeric_limits<long long>::max();

    Product expensive(104, "Expensive", "Other", max_price, "123459");

    database.addProduct(expensive, max_quantity);

    EXPECT_EQ(database.getStock(104), max_quantity);
    EXPECT_EQ(database.getProduct(104).getPrice(), max_price);
}

TEST_F(DatabaseTest, AddProductRollback)
{
    ASSERT_TRUE(executeSql(R"(
        CREATE TRIGGER reject_inventory_insert
        BEFORE INSERT ON inventory BEGIN SELECT RAISE(ABORT, 'Test inventory error');
        END; )"));

    EXPECT_THROW(database.addProduct(milk, 50), ShopException);

    EXPECT_TRUE(database.searchProducts("").empty());

    EXPECT_THROW(database.getStock(101), ShopException);

    ASSERT_TRUE(executeSql("DROP TRIGGER reject_inventory_insert"));

    EXPECT_NO_THROW(database.addProduct(milk, 50));

    EXPECT_EQ(database.getStock(101), 50);
}

TEST_F(DatabaseTest, SeedDefaultPromoCodes)
{
    database.seedDefaultPromoCodes();

    std::vector<PromoCodeDiscount> promos = database.getPromoCodes();

    ASSERT_EQ(promos.size(), 3u);

    EXPECT_EQ(promos[0].getId(), 2);
    EXPECT_EQ(promos[0].getCode(), "SHOP100");
    EXPECT_EQ(promos[0].getAmount(), 10000);

    EXPECT_EQ(promos[1].getId(), 3);
    EXPECT_EQ(promos[1].getCode(), "SHOP500");
    EXPECT_EQ(promos[1].getAmount(), 50000);

    EXPECT_EQ(promos[2].getId(), 4);
    EXPECT_EQ(promos[2].getCode(), "SHOP1000");
    EXPECT_EQ(promos[2].getAmount(), 100000);
}

TEST_F(DatabaseTest, RepeatedPromoCodeSeeding)
{
    database.seedDefaultPromoCodes();
    database.seedDefaultPromoCodes();
    database.seedDefaultPromoCodes();

    EXPECT_EQ(database.getPromoCodes().size(), 3u);
}

TEST_F(DatabaseTest, AddPromoCode)
{
    PromoCodeDiscount promo(6, "Weekend promo", "WEEKEND100", 10000);

    database.addPromoCode(promo);

    PromoCodeDiscount result = database.findPromoCode("WEEKEND100");

    EXPECT_EQ(result.getId(), 6);
    EXPECT_EQ(result.getName(), "Weekend promo");
    EXPECT_EQ(result.getCode(), "WEEKEND100");
    EXPECT_EQ(result.getAmount(), 10000);
}

TEST_F(DatabaseTest, DuplicatePromoCodeId)
{
    database.seedDefaultPromoCodes();

    PromoCodeDiscount promo(2, "New promo", "NEW100", 10000);

    EXPECT_THROW(database.addPromoCode(promo), ShopException);

    EXPECT_EQ(database.getPromoCodes().size(), 3u);
    EXPECT_THROW(database.findPromoCode("NEW100"), ShopException);
}

TEST_F(DatabaseTest, DuplicatePromoCode)
{
    database.seedDefaultPromoCodes();

    PromoCodeDiscount promo(6, "New promo", "SHOP100", 10000);

    EXPECT_THROW(database.addPromoCode(promo), ShopException);

    EXPECT_EQ(database.getPromoCodes().size(), 3u);
}

TEST_F(DatabaseTest, PromoCodeNotFound)
{
    database.seedDefaultPromoCodes();

    EXPECT_THROW(database.findPromoCode("UNKNOWN"), ShopException);
    EXPECT_THROW(database.findPromoCode(""), ShopException);
}

TEST_F(DatabaseTest, CaseSensitivePromoCode)
{
    database.seedDefaultPromoCodes();

    EXPECT_NO_THROW(database.findPromoCode("SHOP500"));

    EXPECT_THROW(database.findPromoCode("shop500"), ShopException);
}

TEST_F(DatabaseTest, RestoredPromoCalculation)
{
    database.seedDefaultPromoCodes();

    PromoCodeDiscount promo = database.findPromoCode("SHOP500");

    Cart cart = createCart();

    EXPECT_EQ(cart.calculateTotal(), 135488);
    EXPECT_EQ(promo.calculate(cart), 33872);
}

TEST_F(DatabaseTest, InvalidPromoAmountInDatabase)
{
    database.seedDefaultPromoCodes();

    EXPECT_FALSE(executeSql("UPDATE discounts SET amount = 20000 WHERE code = 'SHOP100'"));

    EXPECT_EQ(database.findPromoCode("SHOP100").getAmount(), 10000);
}

TEST_F(DatabaseTest, PromoCodeSeedingRollback)
{
    PromoCodeDiscount promo(4, "Custom promo", "CUSTOM100", 10000);

    database.addPromoCode(promo);

    EXPECT_THROW(database.seedDefaultPromoCodes(), ShopException);

    EXPECT_EQ(database.getPromoCodes().size(), 1u);

    EXPECT_THROW(database.findPromoCode("SHOP100"), ShopException);
    EXPECT_THROW(database.findPromoCode("SHOP500"), ShopException);

    EXPECT_EQ(database.findPromoCode("CUSTOM100").getAmount(), 10000);
}

TEST_F(DatabaseTest, CommitAndStoreReceipt)
{
    addProducts();

    Cart cart = createCart();

    Receipt receipt = database.commitPurchase(cart, quote, payment, date);

    EXPECT_EQ(receipt.getId(), 1);
    EXPECT_EQ(receipt.getDate(), date);

    ASSERT_EQ(receipt.getItems().size(), 2u);

    EXPECT_EQ(receipt.getQuote().total, 112516);
    EXPECT_EQ(receipt.getPayment().paid, 112516);

    EXPECT_EQ(database.getReceipts().size(), 1u);

    EXPECT_EQ(database.getStock(101), 38);
    EXPECT_EQ(database.getStock(102), 25);
}

TEST_F(DatabaseTest, RestoreReceipt)
{
    addProducts();

    Cart cart = createCart();

    Receipt saved = database.commitPurchase(cart, quote, payment, date);

    Receipt loaded = database.getReceipt(saved.getId());

    EXPECT_EQ(loaded.getId(), saved.getId());
    EXPECT_EQ(loaded.getDate(), date);

    ASSERT_EQ(loaded.getItems().size(), 2u);

    EXPECT_EQ(loaded.getItems()[0].getProduct().getId(), 101);
    EXPECT_EQ(loaded.getItems()[0].getProduct().getName(), "Milk");
    EXPECT_EQ(loaded.getItems()[0].getProduct().getCategory(), "Dairy");
    EXPECT_EQ(loaded.getItems()[0].getProduct().getPrice(), 8999);
    EXPECT_EQ(loaded.getItems()[0].getProduct().getBarcode(), "123456");
    EXPECT_EQ(loaded.getItems()[0].getQuantity(), 12);

    EXPECT_EQ(loaded.getItems()[1].getProduct().getId(), 102);
    EXPECT_EQ(loaded.getItems()[1].getQuantity(), 5);

    EXPECT_EQ(loaded.getQuote().subtotal, 135488);
    EXPECT_EQ(loaded.getQuote().quantityDiscount, 16198);
    EXPECT_EQ(loaded.getQuote().promoDiscount, 0);
    EXPECT_EQ(loaded.getQuote().loyaltyDiscount, 6774);
    EXPECT_EQ(loaded.getQuote().totalDiscount, 22972);
    EXPECT_EQ(loaded.getQuote().total, 112516);
    EXPECT_TRUE(loaded.getQuote().promoCode.empty());
    EXPECT_TRUE(loaded.getQuote().loyaltyCardActive);

    EXPECT_TRUE(loaded.getPayment().success);
    EXPECT_EQ(loaded.getPayment().method, "Card");
    EXPECT_EQ(loaded.getPayment().paid, 112516);
    EXPECT_TRUE(loaded.getPayment().error.empty());

    EXPECT_EQ(loaded.toString(), saved.toString());
}

TEST_F(DatabaseTest, ReceiptWithoutDiscounts)
{
    addProducts();

    Cart cart;

    cart.addProduct(bread, 1, 30);

    Quote simple_quote{5500, 0, 0, 0, 0, 5500, "", false };

    PaymentResult simple_payment{true, "QR", 5500, "" };

    Receipt saved = database.commitPurchase(cart, simple_quote, simple_payment, date);

    Receipt loaded = database.getReceipt(saved.getId());

    EXPECT_EQ(loaded.getQuote().subtotal, 5500);
    EXPECT_EQ(loaded.getQuote().totalDiscount, 0);
    EXPECT_EQ(loaded.getQuote().total, 5500);

    EXPECT_TRUE(loaded.getQuote().promoCode.empty());
    EXPECT_FALSE(loaded.getQuote().loyaltyCardActive);

    EXPECT_EQ(loaded.getPayment().method, "QR");

    EXPECT_EQ(database.getStock(102), 29);
}

TEST_F(DatabaseTest, AutomaticReceiptIds)
{
    addProducts();

    Cart cart = createCart();

    Receipt first = database.commitPurchase(cart, quote, payment, date);
    Receipt second = database.commitPurchase(cart, quote, payment, date);
    Receipt third = database.commitPurchase(cart, quote, payment, date);

    EXPECT_EQ(first.getId(), 1);
    EXPECT_EQ(second.getId(), 2);
    EXPECT_EQ(third.getId(), 3);

    EXPECT_EQ(database.getStock(101), 14);
    EXPECT_EQ(database.getStock(102), 15);

    EXPECT_EQ(database.getReceipts().size(), 3u);
}

TEST_F(DatabaseTest, GetReceipts)
{
    addProducts();

    Cart cart = createCart();

    database.commitPurchase(cart, quote, payment, "04.12.2026 17:00:00");
    database.commitPurchase(cart, quote, payment, "04.12.2026 17:05:00");

    std::vector<Receipt> receipts = database.getReceipts();

    ASSERT_EQ(receipts.size(), 2u);

    EXPECT_EQ(receipts[0].getId(), 1);
    EXPECT_EQ(receipts[1].getId(), 2);

    EXPECT_EQ(receipts[0].getDate(), "04.12.2026 17:00:00");
    EXPECT_EQ(receipts[1].getDate(), "04.12.2026 17:05:00");
}

TEST_F(DatabaseTest, ReceiptNotFound)
{
    EXPECT_THROW(database.getReceipt(999), ShopException);
}

TEST_F(DatabaseTest, HistoricalReceipt)
{
    addProducts();

    Cart cart = createCart();

    Receipt saved = database.commitPurchase(cart, quote, payment, date);

    milk.setName("New Milk");
    milk.setPrice(15000);

    database.updateProduct(milk);

    database.setStock(101, 0);

    cart.clear();

    Receipt loaded = database.getReceipt(saved.getId());

    ASSERT_EQ(loaded.getItems().size(), 2u);

    EXPECT_EQ(loaded.getItems()[0].getProduct().getName(), "Milk");
    EXPECT_EQ(loaded.getItems()[0].getProduct().getPrice(), 8999);
    EXPECT_EQ(loaded.getItems()[0].getQuantity(), 12);

    EXPECT_EQ(loaded.getQuote().total, 112516);

    EXPECT_EQ(database.getProduct(101).getPrice(), 15000);
    EXPECT_EQ(database.getStock(101), 0);
}

TEST_F(DatabaseTest, EmptyCartReceipt)
{
    Cart cart;

    EXPECT_THROW(database.commitPurchase(cart, quote, payment, date), ShopException);

    EXPECT_TRUE(database.getReceipts().empty());
    EXPECT_TRUE(database.isOpen());
}

TEST_F(DatabaseTest, InvalidReceiptDate)
{
    addProducts();
    Cart cart = createCart();

    EXPECT_THROW(database.commitPurchase(cart, quote, payment, ""), ShopException);

    EXPECT_TRUE(database.getReceipts().empty());
}

TEST_F(DatabaseTest, FailedPaymentReceipt)
{
    addProducts();

    Cart cart = createCart();

    payment.success = false;
    payment.error = "Payment declined";

    EXPECT_THROW(database.commitPurchase(cart, quote, payment, date), ShopException);

    EXPECT_TRUE(database.getReceipts().empty());
}

TEST_F(DatabaseTest, InvalidPaidAmount)
{
    addProducts();

    Cart cart = createCart();

    payment.paid -= 1;

    EXPECT_THROW(database.commitPurchase(cart, quote, payment, date), ShopException);

    EXPECT_TRUE(database.getReceipts().empty());
}

TEST_F(DatabaseTest, InvalidDiscountBreakdown)
{
    addProducts();

    Cart cart = createCart();

    quote.quantityDiscount += 1;

    EXPECT_THROW(database.commitPurchase(cart, quote, payment, date), ShopException);

    EXPECT_TRUE(database.getReceipts().empty());
}

TEST_F(DatabaseTest, ReceiptItemsRollback)
{
    addProducts();

    Cart cart = createCart();

    ASSERT_TRUE(executeSql(R"(
        CREATE TRIGGER reject_bread_receipt BEFORE INSERT ON receipt_items
        WHEN NEW.product_id = 102
        BEGIN
            SELECT RAISE(ABORT, 'Test receipt item error');
        END;)"));

    EXPECT_THROW(database.commitPurchase(cart, quote, payment, date), ShopException);

    EXPECT_TRUE(database.getReceipts().empty());

    EXPECT_EQ(database.getStock(101), 50);
    EXPECT_EQ(database.getStock(102), 30);

    ASSERT_TRUE(executeSql("DROP TRIGGER reject_bread_receipt"));

    Receipt receipt = database.commitPurchase(cart, quote, payment, date);

    EXPECT_EQ(database.getReceipts().size(), 1u);
    EXPECT_EQ(receipt.getItems().size(), 2u);

    EXPECT_EQ(database.getStock(101), 38);
    EXPECT_EQ(database.getStock(102), 25);
}

TEST_F(DatabaseTest, SuccessfulPurchase)
{
    addProducts();
    database.seedDefaultPromoCodes();

    Cart cart = createCart();

    Receipt receipt = database.commitPurchase(cart, quote, payment, date);

    EXPECT_EQ(receipt.getId(), 1);
    EXPECT_EQ(receipt.getQuote().total, 112516);

    EXPECT_EQ(database.getStock(101), 38);
    EXPECT_EQ(database.getStock(102), 25);
    EXPECT_EQ(database.getStock(103), 20);

    ASSERT_EQ(database.getReceipts().size(), 1u);

    EXPECT_EQ(database.getReceipt(1).toString(), receipt.toString());

    EXPECT_FALSE(cart.empty());
}

TEST_F(DatabaseTest, PurchaseAllAvailableStock)
{
    addProducts();

    database.setStock(101, 12);
    database.setStock(102, 5);

    Cart cart = createCart();

    database.commitPurchase(cart, quote, payment, date);

    EXPECT_EQ(database.getStock(101), 0);
    EXPECT_EQ(database.getStock(102), 0);

    EXPECT_EQ(database.getReceipts().size(), 1u);
}

TEST_F(DatabaseTest, PurchaseEmptyCart)
{
    addProducts();

    Cart cart;

    EXPECT_THROW(database.commitPurchase(cart, quote, payment, date), ShopException);

    EXPECT_EQ(database.getStock(101), 50);
    EXPECT_EQ(database.getStock(102), 30);

    EXPECT_TRUE(database.getReceipts().empty());
}

TEST_F(DatabaseTest, PurchaseFailedPayment)
{
    addProducts();

    Cart cart = createCart();

    payment.success = false;
    payment.paid = 0;
    payment.error = "Card payment declined";

    EXPECT_THROW(database.commitPurchase(cart, quote, payment, date), ShopException);

    EXPECT_EQ(database.getStock(101), 50);
    EXPECT_EQ(database.getStock(102), 30);

    EXPECT_TRUE(database.getReceipts().empty());
}

TEST_F(DatabaseTest, PurchaseInsufficientStock)
{
    addProducts();

    Cart cart = createCart();

    database.setStock(102, 4);

    EXPECT_THROW(database.commitPurchase(cart, quote, payment, date), ShopException);

    EXPECT_EQ(database.getStock(101), 50);
    EXPECT_EQ(database.getStock(102), 4);

    EXPECT_TRUE(database.getReceipts().empty());
    EXPECT_TRUE(database.isOpen());
}

TEST_F(DatabaseTest, PurchaseChangedPrice)
{
    addProducts();

    Cart cart = createCart();

    bread.setPrice(7000);

    database.updateProduct(bread);

    EXPECT_THROW(database.commitPurchase(cart, quote, payment, date), ShopException);

    EXPECT_EQ(database.getStock(101), 50);
    EXPECT_EQ(database.getStock(102), 30);

    EXPECT_TRUE(database.getReceipts().empty());

    EXPECT_EQ(database.getProduct(102).getPrice(), 7000);
}

TEST_F(DatabaseTest, PurchaseMissingProduct)
{
    database.addProduct(milk, 50);

    Cart cart = createCart();

    EXPECT_THROW(database.commitPurchase(cart, quote, payment, date), ShopException);

    EXPECT_EQ(database.getStock(101), 50);
    EXPECT_TRUE(database.getReceipts().empty());
}

TEST_F(DatabaseTest, PurchaseInvalidPaymentAmount)
{
    addProducts();

    Cart cart = createCart();

    payment.paid -= 1;

    EXPECT_THROW(database.commitPurchase(cart, quote, payment, date), ShopException);

    EXPECT_EQ(database.getStock(101), 50);
    EXPECT_EQ(database.getStock(102), 30);

    EXPECT_TRUE(database.getReceipts().empty());
}

TEST_F(DatabaseTest, PurchaseInvalidQuote)
{
    addProducts();

    Cart cart = createCart();

    quote.subtotal += 1;
    quote.total += 1;
    payment.paid += 1;

    EXPECT_THROW(database.commitPurchase(cart, quote, payment, date), ShopException);

    EXPECT_EQ(database.getStock(101), 50);
    EXPECT_EQ(database.getStock(102), 30);

    EXPECT_TRUE(database.getReceipts().empty());
}

TEST_F(DatabaseTest, PurchaseReceiptItemsRollback)
{
    addProducts();

    Cart cart = createCart();

    ASSERT_TRUE(executeSql(R"(
        CREATE TRIGGER reject_receipt_item BEFORE INSERT ON receipt_items
        WHEN NEW.product_id = 102
        BEGIN
            SELECT RAISE(ABORT, 'Test purchase error');
        END; )"));

    EXPECT_THROW(database.commitPurchase(cart, quote, payment, date), ShopException);

    EXPECT_EQ(database.getStock(101), 50);
    EXPECT_EQ(database.getStock(102), 30);

    EXPECT_TRUE(database.getReceipts().empty());

    ASSERT_TRUE(executeSql("DROP TRIGGER reject_receipt_item"));

    Receipt receipt = database.commitPurchase(cart, quote, payment, date);

    EXPECT_EQ(receipt.getId(), 1);
    EXPECT_EQ(database.getStock(101), 38);
    EXPECT_EQ(database.getStock(102), 25);
    EXPECT_EQ(database.getReceipts().size(), 1u);
}

TEST_F(DatabaseTest, RetryPurchaseAfterRollback)
{
    addProducts();

    Cart cart = createCart();

    database.setStock(102, 4);

    EXPECT_THROW(database.commitPurchase(cart, quote, payment, date), ShopException);

    EXPECT_EQ(database.getStock(101), 50);

    database.setStock(102, 30);

    EXPECT_NO_THROW(database.commitPurchase(cart, quote, payment, date));

    EXPECT_EQ(database.getStock(101), 38);
    EXPECT_EQ(database.getStock(102), 25);

    EXPECT_EQ(database.getReceipts().size(), 1u);
}

TEST_F(DatabaseTest, MultiplePurchases)
{
    addProducts();

    Cart cart = createCart();

    Receipt first = database.commitPurchase(cart, quote, payment, date);
    Receipt second = database.commitPurchase(cart, quote, payment, date);

    EXPECT_EQ(first.getId(), 1);
    EXPECT_EQ(second.getId(), 2);

    EXPECT_EQ(database.getStock(101), 26);
    EXPECT_EQ(database.getStock(102), 20);

    EXPECT_EQ(database.getReceipts().size(), 2u);
}

TEST(DatabasePersistenceTest, ReopenDatabase)
{
    QTemporaryDir directory;

    ASSERT_TRUE(directory.isValid());

    std::string path = directory.filePath("shop.db").toStdString();

    {
        Database database(path);

        database.initialize();
        database.seedDefaultPromoCodes();

        Product milk(101, "Milk", "Dairy", 8999, "123456");

        database.addProduct(milk, 50);

        Cart cart;

        cart.addProduct(milk, 2, 50);

        Quote quote{ 17998, 0, 0, 0, 0, 17998, "", false };

        PaymentResult payment{ true, "Card", 17998, "" };

        database.commitPurchase(cart, quote, payment, "10.12.2026 17:00:00");
    }

    {
        Database database(path);

        database.initialize();

        EXPECT_TRUE(database.isOpen());

        EXPECT_EQ(database.getProduct(101).getName(), "Milk");
        EXPECT_EQ(database.getProduct(101).getPrice(), 8999);
        EXPECT_EQ(database.getStock(101), 48);

        EXPECT_EQ(database.getPromoCodes().size(), 3u);
        EXPECT_EQ(database.getReceipts().size(), 1u);

        Receipt receipt = database.getReceipt(1);

        EXPECT_EQ(receipt.getQuote().total, 17998);
        EXPECT_EQ(receipt.getPayment().paid, 17998);
    }
}

TEST(DatabasePersistenceTest, SharedDatabaseConnections)
{
    QTemporaryDir directory;

    ASSERT_TRUE(directory.isValid());

    std::string path = directory.filePath("shop.db").toStdString();

    Database first(path);
    Database second(path);

    first.initialize();
    second.initialize();

    Product product(101, "Milk", "Dairy", 1000, "123456");

    first.addProduct(product, 5);

    EXPECT_EQ(second.getStock(101), 5);

    Cart first_cart;
    Cart second_cart;

    first_cart.addProduct(product, 4, 5);
    second_cart.addProduct(product, 4, 5);

    Quote quote{ 4000, 0, 0, 0, 0, 4000, "", false };

    PaymentResult payment{ true, "Card", 4000, "" };

    first.commitPurchase(first_cart, quote, payment, "10.12.2026 17:00:00");

    EXPECT_EQ(second.getStock(101), 1);

    EXPECT_THROW(second.commitPurchase(second_cart, quote, payment, "10.12.2026 17:05:00"), ShopException);

    EXPECT_EQ(first.getStock(101), 1);
    EXPECT_EQ(second.getStock(101), 1);

    EXPECT_EQ(first.getReceipts().size(), 1u);
    EXPECT_EQ(second.getReceipts().size(), 1u);
}

TEST_F(DatabaseTest, SeedDefaultProducts)
{
    database.seedDefaultProducts();

    std::vector<Product> products = database.searchProducts("");

    ASSERT_EQ(products.size(), 36u);

    EXPECT_EQ(database.getProduct(101).getName(), "Молоко 3,2%, 1 л");
    EXPECT_EQ(database.getProduct(101).getPrice(), 8999);
    EXPECT_EQ(database.getStock(101), 50);

    EXPECT_EQ(database.getProduct(606).getPrice(), 9999);
    EXPECT_EQ(database.getStock(606), 40);

    EXPECT_EQ(database.findBarcode("2000000001012").getId(), 101);

    int total_stock = 0;

    for (const Product& product : products)
    {
        total_stock += database.getStock(product.getId());
    }

    EXPECT_EQ(total_stock, 1430);
}

TEST_F(DatabaseTest, DefaultProductCategories)
{
    database.seedDefaultProducts();

    EXPECT_EQ(database.searchProducts("", "Молочные продукты").size(), 6u);
    EXPECT_EQ(database.searchProducts("", "Хлеб и выпечка").size(), 6u);
    EXPECT_EQ(database.searchProducts("", "Овощи и фрукты").size(), 6u);
    EXPECT_EQ(database.searchProducts("", "Напитки").size(), 6u);
    EXPECT_EQ(database.searchProducts("", "Бакалея").size(), 6u);
    EXPECT_EQ(database.searchProducts("", "Сладости и снеки").size(), 6u);
}

TEST_F(DatabaseTest, RepeatedProductSeeding)
{
    database.seedDefaultProducts();

    EXPECT_NO_THROW(database.seedDefaultProducts());
    EXPECT_NO_THROW(database.seedDefaultProducts());

    EXPECT_EQ(database.searchProducts("").size(), 36u);
    EXPECT_EQ(database.getStock(101), 50);
}

TEST_F(DatabaseTest, ProductSeedingPreservesChanges)
{
    database.seedDefaultProducts();

    database.setStock(101, 38);

    Product product = database.getProduct(101);

    product.setPrice(10000);

    database.updateProduct(product);

    database.seedDefaultProducts();

    EXPECT_EQ(database.getStock(101), 38);
    EXPECT_EQ(database.getProduct(101).getPrice(), 10000);
    EXPECT_EQ(database.searchProducts("").size(), 36u);
}

TEST_F(DatabaseTest, ProductSeedingRollback)
{
    Product conflicting_product(306, "Custom product", "Other", 10000, "999999");

    database.addProduct(conflicting_product, 10);

    EXPECT_THROW(database.seedDefaultProducts(), ShopException);

    EXPECT_EQ(database.searchProducts("").size(), 1u);

    EXPECT_EQ(database.getProduct(306).getName(), "Custom product");
    EXPECT_EQ(database.getStock(306), 10);

    EXPECT_THROW(database.getProduct(101), ShopException);
    EXPECT_THROW(database.getProduct(305), ShopException);

    ASSERT_TRUE(executeSql("DELETE FROM inventory WHERE product_id = 306"));
    ASSERT_TRUE(executeSql("DELETE FROM products WHERE id = 306"));

    EXPECT_NO_THROW(database.seedDefaultProducts());

    EXPECT_EQ(database.searchProducts("").size(), 36u);
}

TEST_F(DatabaseTest, PurchaseExceedingDiscountLimit)
{
    addProducts();

    Cart cart = createCart();

    quote.totalDiscount = quote.subtotal / 4 + 1;

    quote.loyaltyDiscount = quote.totalDiscount - quote.quantityDiscount;

    quote.total = quote.subtotal - quote.totalDiscount;

    payment.paid = quote.total;

    try
    {
        database.commitPurchase(cart, quote, payment, date);

        FAIL() << "Expected ShopException";
    }
    catch (const ShopException& e)
    {
        EXPECT_STREQ(e.what(), "Total discount exceeds 25 percent");
    }

    EXPECT_EQ(database.getStock(101), 50);
    EXPECT_EQ(database.getStock(102), 30);

    EXPECT_TRUE(database.getReceipts().empty());
}

TEST_F(DatabaseTest, PurchaseWithIncompatibleDiscounts)
{
    addProducts();

    database.seedDefaultPromoCodes();

    Cart cart = createCart();

    quote.promoCode = "SHOP100";
    quote.promoDiscount = 10000;
    quote.loyaltyDiscount = 0;
    quote.loyaltyCardActive = false;

    quote.totalDiscount = quote.quantityDiscount + quote.promoDiscount;

    quote.total = quote.subtotal - quote.totalDiscount;

    payment.paid = quote.total;

    ASSERT_LE(quote.totalDiscount, quote.subtotal / 4);

    try
    {
        database.commitPurchase(cart, quote, payment, date);

        FAIL() << "Expected ShopException";
    }
    catch (const ShopException& e)
    {
        EXPECT_STREQ(e.what(), "Incompatible discounts");
    }

    EXPECT_EQ(database.getStock(101), 50);
    EXPECT_EQ(database.getStock(102), 30);

    EXPECT_TRUE(database.getReceipts().empty());
}

TEST_F(DatabaseTest, TransactionAlreadyStarted)
{
    ASSERT_TRUE(executeSql("BEGIN"));

    EXPECT_THROW(database.initialize(), ShopException);

    EXPECT_THROW(database.addProduct(milk, 50), ShopException);

    ASSERT_TRUE(executeSql("ROLLBACK"));

    EXPECT_TRUE(database.searchProducts("").empty());

    EXPECT_NO_THROW(database.addProduct(milk, 50));

    EXPECT_EQ(database.getStock(101), 50);
}

TEST_F(DatabaseTest, InitializationRollback)
{
    ASSERT_TRUE(executeSql("DROP TABLE seed_history"));

    ASSERT_TRUE(executeSql("DROP TABLE discounts"));

    ASSERT_TRUE(executeSql("CREATE INDEX seed_history ON products(name)"));

    EXPECT_THROW(database.initialize(), ShopException);

    EXPECT_THROW(database.getPromoCodes(), ShopException);

    ASSERT_TRUE(executeSql("DROP INDEX seed_history"));

    EXPECT_NO_THROW(database.initialize());

    EXPECT_NO_THROW(database.seedDefaultPromoCodes());

    EXPECT_EQ(database.getPromoCodes().size(), 3u);
}

TEST_F(DatabaseTest, AddProductCommitFailure)
{
    ASSERT_TRUE(executeSql("CREATE TABLE test_parent (id INTEGER PRIMARY KEY)"));

    ASSERT_TRUE(executeSql(R"(CREATE TABLE test_child(
            parent_id INTEGER REFERENCES test_parent(id) DEFERRABLE INITIALLY DEFERRED
        ))"));

    ASSERT_TRUE(executeSql(R"(
        CREATE TRIGGER reject_product_commit AFTER INSERT ON inventory
        BEGIN
            INSERT INTO test_child (parent_id) VALUES (999);
        END;)"));

    EXPECT_THROW(database.addProduct(milk, 50), ShopException);

    EXPECT_TRUE(database.searchProducts("").empty());

    EXPECT_THROW(database.getStock(101), ShopException);

    ASSERT_TRUE(executeSql("DROP TRIGGER reject_product_commit"));

    EXPECT_NO_THROW(database.addProduct(milk, 50));

    EXPECT_EQ(database.getStock(101), 50);
}

TEST_F(DatabaseTest, AddProductAlreadyRolledBack)
{
    ASSERT_TRUE(executeSql(R"(
        CREATE TRIGGER reject_inventory BEFORE INSERT ON inventory
        BEGIN
            SELECT RAISE(ROLLBACK, 'Test rollback error');
        END;)"));

    EXPECT_THROW(database.addProduct(milk, 50), ShopException);

    EXPECT_TRUE(database.searchProducts("").empty());

    EXPECT_TRUE(database.isOpen());

    ASSERT_TRUE(executeSql("DROP TRIGGER reject_inventory"));

    EXPECT_NO_THROW(database.addProduct(milk, 50));

    EXPECT_EQ(database.getStock(101), 50);
}

TEST_F(DatabaseTest, PurchaseAlreadyRolledBack)
{
    addProducts();

    Cart cart = createCart();

    ASSERT_TRUE(executeSql(R"(
        CREATE TRIGGER reject_receipt_rollback BEFORE INSERT ON receipt_items
        WHEN NEW.product_id = 102
        BEGIN
            SELECT RAISE(ROLLBACK, 'Test purchase rollback');
        END;)"));

    EXPECT_THROW(database.commitPurchase(cart, quote, payment, date), ShopException);

    EXPECT_EQ(database.getStock(101), 50);
    EXPECT_EQ(database.getStock(102), 30);

    EXPECT_TRUE(database.getReceipts().empty());

    ASSERT_TRUE(executeSql("DROP TRIGGER reject_receipt_rollback"));

    EXPECT_NO_THROW(database.commitPurchase(cart, quote, payment, date));

    EXPECT_EQ(database.getStock(101), 38);
    EXPECT_EQ(database.getStock(102), 25);

    EXPECT_EQ(database.getReceipts().size(), 1u);
}

TEST_F(DatabaseTest, ProductSeedingAlreadyRolledBack)
{
    ASSERT_TRUE(executeSql(R"(
        CREATE TRIGGER reject_seed_product BEFORE INSERT ON products
        WHEN NEW.id = 201
        BEGIN
            SELECT RAISE(ROLLBACK, 'Test seeding rollback');
        END;)"));

    EXPECT_THROW(database.seedDefaultProducts(), ShopException);

    EXPECT_TRUE(database.searchProducts("").empty());

    EXPECT_TRUE(database.isOpen());

    ASSERT_TRUE(executeSql("DROP TRIGGER reject_seed_product"));

    EXPECT_NO_THROW(database.seedDefaultProducts());

    EXPECT_EQ(database.searchProducts("").size(), 36u);
}
TEST_F(DatabaseTest, ClosedDatabaseConnection)
{
    addProducts();

    {
        QSqlDatabase db = QSqlDatabase::database(connection_name, false);

        db.close();
    }

    EXPECT_FALSE(database.isOpen());

    try
    {
        database.getProduct(101);

        FAIL() << "Expected ShopException";
    }
    catch (const ShopException& e)
    {
        EXPECT_STREQ(e.what(), "Database is not open");
    }
}
