#include "Database.h"
#include "ShopException.h"
#include <QDebug>
#include <QCoreApplication>
#include <QSqlQuery>
#include <QSqlError>
#include <QUuid>
#include <QVariant>
#include <limits>

Database::Database(const std::string& path) : connection_name(QUuid::createUuid().toString(QUuid::WithoutBraces))
{
    if (path.empty())
        throw ShopException("Database path cannot be empty");

    if (!QCoreApplication::instance())
        throw ShopException("QCoreApplication is not initialized");

    if (!QSqlDatabase::isDriverAvailable("QSQLITE"))
        throw ShopException("SQLite driver is not available");

    try
    {
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", connection_name);

        db.setDatabaseName(QString::fromStdString(path));
        db.setConnectOptions("QSQLITE_BUSY_TIMEOUT=5000");

        if (!db.open())
            throw ShopException("Cannot open database: " + db.lastError().text().toStdString());

        execute("PRAGMA foreign_keys = ON");
    }
    catch (...)
    {
        QSqlDatabase::removeDatabase(connection_name);

        throw;
    }
}

Database::~Database()
{
    QSqlDatabase::removeDatabase(connection_name);
}

QSqlDatabase Database::connection() const
{
    QSqlDatabase db = QSqlDatabase::database(connection_name, false);

    if (!db.isOpen())
        throw ShopException("Database is not open");

    return db;
}

bool Database::isOpen() const
{
    return QSqlDatabase::database(connection_name, false).isOpen();
}

void Database::execute(const QString& sql) const
{
    QSqlQuery query(connection());

    if (!query.exec(sql))
        throw ShopException("SQL error: " + query.lastError().text().toStdString());
}

void Database::initialize()
{
    QSqlDatabase db = connection();

    if (!db.transaction())
        throw ShopException("Cannot start transaction: " + db.lastError().text().toStdString());

    try
    {
        execute(R"( CREATE TABLE IF NOT EXISTS products 
                (
                id INTEGER PRIMARY KEY CHECK (id BETWEEN 1 AND 2147483647), name TEXT NOT NULL CHECK (length(name) > 0), category TEXT NOT NULL CHECK (length(category) > 0), price INTEGER NOT NULL CHECK (price > 0),
                barcode TEXT NOT NULL UNIQUE CHECK (length(barcode) > 0)
                ) STRICT;)");

        execute(R"(CREATE TABLE IF NOT EXISTS inventory
            (
                product_id INTEGER PRIMARY KEY, quantity INTEGER NOT NULL CHECK (quantity BETWEEN 0 AND 2147483647), FOREIGN KEY (product_id) REFERENCES products(id)
            ) STRICT;)");

        execute(R"(CREATE TABLE IF NOT EXISTS discounts
            (
                id INTEGER PRIMARY KEY CHECK (id BETWEEN 1 AND 2147483647), name TEXT NOT NULL CHECK (length(name) > 0), type TEXT NOT NULL CHECK (type = 'PromoCode'), 
                code TEXT NOT NULL UNIQUE CHECK (length(code) > 0), amount INTEGER NOT NULL CHECK (amount IN (10000, 50000, 100000))
            ) STRICT;)");

        execute(R"( CREATE TABLE IF NOT EXISTS receipts
            (
                id INTEGER PRIMARY KEY AUTOINCREMENT CHECK (id BETWEEN 1 AND 2147483647), date TEXT NOT NULL CHECK (length(date) > 0),
                subtotal INTEGER NOT NULL CHECK (subtotal > 0), quantity_discount INTEGER NOT NULL CHECK (quantity_discount >= 0),
                promo_discount INTEGER NOT NULL CHECK (promo_discount >= 0), loyalty_discount INTEGER NOT NULL CHECK (loyalty_discount >= 0), 
                total_discount INTEGER NOT NULL CHECK (total_discount BETWEEN 0 AND subtotal), total INTEGER NOT NULL CHECK (total > 0),
                promo_code TEXT NOT NULL DEFAULT '', loyalty_card_active INTEGER NOT NULL CHECK (loyalty_card_active IN (0, 1)),
                payment_method TEXT NOT NULL CHECK (payment_method IN ('Card', 'QR')), paid INTEGER NOT NULL CHECK (paid = total),
                CHECK (quantity_discount <= total_discount), CHECK (promo_discount <= total_discount - quantity_discount), CHECK (loyalty_discount = total_discount - quantity_discount - promo_discount),
                CHECK (total = subtotal - total_discount), CHECK (promo_code <> '' OR promo_discount = 0), CHECK (loyalty_card_active = 1 OR loyalty_discount = 0)
            ) STRICT;)");

        execute(R"( CREATE TABLE IF NOT EXISTS receipt_items
            (
                id INTEGER PRIMARY KEY, receipt_id INTEGER NOT NULL, product_id INTEGER NOT NULL CHECK (product_id BETWEEN 1 AND 2147483647), name TEXT NOT NULL CHECK (length(name) > 0), category TEXT NOT NULL CHECK (length(category) > 0), 
                price INTEGER NOT NULL CHECK (price > 0), barcode TEXT NOT NULL CHECK (length(barcode) > 0), quantity INTEGER NOT NULL CHECK (quantity BETWEEN 1 AND 2147483647), 
                UNIQUE (receipt_id, product_id), FOREIGN KEY (receipt_id) REFERENCES receipts(id)
            ) STRICT;)");

        execute(R"( CREATE TABLE IF NOT EXISTS seed_history
            ( name TEXT PRIMARY KEY NOT NULL ) STRICT;)");

        if (!db.commit())
            throw ShopException("Cannot commit transaction: " + db.lastError().text().toStdString());
    }
    catch (...)
    {
        if (!db.rollback())
            qWarning() << "Rollback failed:" << db.lastError().text();

        throw;
    }
}

void Database::prepare(QSqlQuery& query, const QString& sql)
{
    if (!query.prepare(sql))
        throw ShopException("SQL preparation error: " + query.lastError().text().toStdString());
}

void Database::executePrepared(QSqlQuery& query)
{
    if (!query.exec())
        throw ShopException("SQL execution error: " + query.lastError().text().toStdString());
}

bool Database::nextRow(QSqlQuery& query)
{
    bool found = query.next();

    if (!found && query.lastError().isValid())
        throw ShopException("SQL reading error: " + query.lastError().text().toStdString());

    return found;
}

Product Database::readProduct(const QSqlQuery& query)
{
    int id = query.value(0).toInt();
    std::string name = query.value(1).toString().toStdString();
    std::string category = query.value(2).toString().toStdString();
    long long price = query.value(3).toLongLong();
    std::string barcode = query.value(4).toString().toStdString();

    return Product(id, name, category, price, barcode);
}

void Database::addProduct(const Product& product, int quantity)
{
    if (quantity < 0)
        throw ShopException("Invalid stock quantity");

    QSqlDatabase db = connection();

    if (!db.transaction())
        throw ShopException("Cannot start transaction: " + db.lastError().text().toStdString());

    try
    {
        insertProduct(product, quantity);

        if (!db.commit())
            throw ShopException("Cannot commit transaction: " + db.lastError().text().toStdString());
    }
    catch (...)
    {
        if (!db.rollback())
            qWarning() << "Rollback failed:" << db.lastError().text();

        throw;
    }
}

void Database::insertProduct(const Product& product, int quantity)
{
    {
        QSqlQuery query(connection());

        prepare(query, "INSERT INTO products (id, name, category, price, barcode) VALUES (:id, :name, :category, :price, :barcode)");

        query.bindValue(":id", product.getId());
        query.bindValue(":name", QString::fromStdString(product.getName()));
        query.bindValue(":category", QString::fromStdString(product.getCategory()));
        query.bindValue(":price", product.getPrice());
        query.bindValue(":barcode", QString::fromStdString(product.getBarcode()));

        executePrepared(query);
    }

    {
        QSqlQuery query(connection());

        prepare(query, "INSERT INTO inventory (product_id, quantity) VALUES (:id, :quantity)");

        query.bindValue(":id", product.getId());
        query.bindValue(":quantity", quantity);

        executePrepared(query);
    }
}


void Database::updateProduct(const Product& product)
{
    QSqlQuery query(connection());

    prepare(query, "UPDATE products SET name = :name, category = :category, price = :price, barcode = :barcode WHERE id = :id");

    query.bindValue(":id", product.getId());
    query.bindValue(":name", QString::fromStdString(product.getName()));
    query.bindValue(":category", QString::fromStdString(product.getCategory()));
    query.bindValue(":price", product.getPrice());
    query.bindValue(":barcode", QString::fromStdString(product.getBarcode()));

    executePrepared(query);

    if (query.numRowsAffected() == 0)
        throw ShopException("Product not found");
}

Product Database::getProduct(int id) const
{
    QSqlQuery query(connection());

    prepare(query, "SELECT id, name, category, price, barcode FROM products WHERE id = :id");

    query.bindValue(":id", id);

    executePrepared(query);

    if (!nextRow(query))
        throw ShopException("Product not found");

    return readProduct(query);
}

Product Database::findBarcode(const std::string& barcode) const
{
    QSqlQuery query(connection());

    prepare(query, "SELECT id, name, category, price, barcode FROM products WHERE barcode = :barcode");

    query.bindValue(":barcode", QString::fromStdString(barcode));

    executePrepared(query);

    if (!nextRow(query))
        throw ShopException("Product not found");

    return readProduct(query);
}

std::vector<Product> Database::searchProducts(const std::string& search, const std::string& category) const
{
    QSqlQuery query(connection());
    QString sql = "SELECT id, name, category, price, barcode FROM products WHERE 1 = 1";

    if (!search.empty())
        sql += " AND instr(name, :search) > 0";

    if (!category.empty())
        sql += " AND category = :category";

    sql += " ORDER BY id";

    prepare(query, sql);

    if (!search.empty())
        query.bindValue(":search", QString::fromStdString(search));

    if (!category.empty())
        query.bindValue(":category", QString::fromStdString(category));

    executePrepared(query);

    std::vector<Product> products;

    while (nextRow(query))
    {
        products.push_back(readProduct(query));
    }

    return products;
}

int Database::getStock(int id) const
{
    QSqlQuery query(connection());

    prepare(query, "SELECT quantity FROM inventory WHERE product_id = :id");

    query.bindValue(":id", id);

    executePrepared(query);

    if (!nextRow(query))
        throw ShopException("Product not found");

    return query.value(0).toInt();
}

void Database::setStock(int id, int quantity)
{
    if (quantity < 0)
        throw ShopException("Invalid stock quantity");

    QSqlQuery query(connection());

    prepare(query, "UPDATE inventory SET quantity = :quantity WHERE product_id = :id");

    query.bindValue(":id", id);
    query.bindValue(":quantity", quantity);

    executePrepared(query);

    if (query.numRowsAffected() == 0)
        throw ShopException("Product not found");
}

PromoCodeDiscount Database::readPromoCode(const QSqlQuery& query)
{
    int id = query.value(0).toInt();
    std::string name = query.value(1).toString().toStdString();
    std::string code = query.value(2).toString().toStdString();
    long long amount = query.value(3).toLongLong();

    return PromoCodeDiscount(id, name, code, amount);
}

void Database::seedDefaultPromoCodes()
{
    execute(R"(INSERT INTO discounts (id, name, type, code, amount)
        VALUES (2, 'Promo 100', 'PromoCode', 'SHOP100', 10000), (3, 'Promo 500', 'PromoCode', 'SHOP500', 50000), (4, 'Promo 1000', 'PromoCode', 'SHOP1000', 100000) ON CONFLICT(code) DO NOTHING;
    )");
}

void Database::addPromoCode(const PromoCodeDiscount& promo)
{
    QSqlQuery query(connection());

    prepare(query, "INSERT INTO discounts (id, name, type, code, amount) VALUES (:id, :name, 'PromoCode', :code, :amount)");

    query.bindValue(":id", promo.getId());
    query.bindValue(":name", QString::fromStdString(promo.getName()));
    query.bindValue(":code", QString::fromStdString(promo.getCode()));
    query.bindValue(":amount", promo.getAmount());

    executePrepared(query);
}

PromoCodeDiscount Database::findPromoCode(const std::string& code) const
{
    QSqlQuery query(connection());

    prepare(query, "SELECT id, name, code, amount FROM discounts WHERE code = :code AND type = 'PromoCode'");

    query.bindValue(":code", QString::fromStdString(code));

    executePrepared(query);

    if (!nextRow(query))
        throw ShopException("Promo code not found");

    return readPromoCode(query);
}

std::vector<PromoCodeDiscount> Database::getPromoCodes() const
{
    QSqlQuery query(connection());

    prepare(query, "SELECT id, name, code, amount FROM discounts WHERE type = 'PromoCode' ORDER BY id");

    executePrepared(query);

    std::vector<PromoCodeDiscount> promos;

    while (nextRow(query))
    {
        promos.push_back(readPromoCode(query));
    }

    return promos;
}

Receipt Database::insertReceipt(const Cart& cart, const Quote& quote, const PaymentResult& payment, const std::string& date)
{
    if (quote.totalDiscount > quote.subtotal / 4)
        throw ShopException("Total discount exceeds 25 percent");

    if (quote.quantityDiscount > 0 && (quote.promoDiscount > 0 || !quote.promoCode.empty()))
        throw ShopException("Incompatible discounts");

    QSqlDatabase db = connection();

    int receipt_id = 0;

    {
        QSqlQuery query(db);

        prepare(query, R"( INSERT INTO receipts
            (date, subtotal, quantity_discount, promo_discount, loyalty_discount, total_discount, total, promo_code, loyalty_card_active, payment_method, paid )
            VALUES
            ( :date, :subtotal, :quantity_discount, :promo_discount, :loyalty_discount, :total_discount, :total, :promo_code, :loyalty_card_active, :payment_method, :paid))");

        query.bindValue(":date", QString::fromStdString(date));
        query.bindValue(":subtotal", quote.subtotal);
        query.bindValue(":quantity_discount", quote.quantityDiscount);
        query.bindValue(":promo_discount", quote.promoDiscount);
        query.bindValue(":loyalty_discount", quote.loyaltyDiscount);
        query.bindValue(":total_discount", quote.totalDiscount);
        query.bindValue(":total", quote.total);
        query.bindValue(":promo_code", QString::fromStdString(quote.promoCode));
        query.bindValue(":loyalty_card_active", static_cast<int>(quote.loyaltyCardActive));
        query.bindValue(":payment_method", QString::fromStdString(payment.method));
        query.bindValue(":paid", payment.paid);

        executePrepared(query);

        bool ok = false;

        long long generated_id = query.lastInsertId().toLongLong(&ok);

        if (!ok || generated_id <= 0 || generated_id > std::numeric_limits<int>::max())
            throw ShopException("Invalid generated receipt ID");

        receipt_id = static_cast<int>(generated_id);
    }

    Receipt receipt(receipt_id, date, cart, quote, payment);

    for (const CartItem& item : receipt.getItems())
    {
        const Product& product = item.getProduct();

        QSqlQuery query(db);

        prepare(query, R"( INSERT INTO receipt_items
            ( receipt_id, product_id, name, category, price, barcode, quantity )
            VALUES
            ( :receipt_id, :product_id, :name, :category, :price, :barcode, :quantity ) )");

        query.bindValue(":receipt_id", receipt_id);
        query.bindValue(":product_id", product.getId());
        query.bindValue(":name", QString::fromStdString(product.getName()));
        query.bindValue(":category", QString::fromStdString(product.getCategory()));
        query.bindValue(":price", product.getPrice());
        query.bindValue(":barcode", QString::fromStdString(product.getBarcode()));
        query.bindValue(":quantity", item.getQuantity());

        executePrepared(query);
    }

    return receipt;
}


Cart Database::readReceiptItems(int receipt_id) const
{
    QSqlQuery query(connection());

    prepare(query, R"( SELECT product_id, name, category, price, barcode, quantity FROM receipt_items WHERE receipt_id = :receipt_id ORDER BY id)");

    query.bindValue(":receipt_id", receipt_id);

    executePrepared(query);

    Cart cart;

    while (nextRow(query))
    {
        Product product = readProduct(query);

        int quantity = query.value(5).toInt();

        cart.addProduct(product, quantity, quantity);
    }

    return cart;
}

Receipt Database::getReceipt(int id) const
{
    std::string date;

    Quote quote;
    PaymentResult payment;

    {
        QSqlQuery query(connection());

        prepare(query, R"(SELECT  date, subtotal, quantity_discount, promo_discount, loyalty_discount, total_discount, total, promo_code, loyalty_card_active, payment_method, paid
            FROM receipts WHERE id = :id )");

        query.bindValue(":id", id);

        executePrepared(query);

        if (!nextRow(query))
            throw ShopException("Receipt not found");

        date = query.value(0).toString().toStdString();

        quote.subtotal = query.value(1).toLongLong();
        quote.quantityDiscount = query.value(2).toLongLong();
        quote.promoDiscount = query.value(3).toLongLong();
        quote.loyaltyDiscount = query.value(4).toLongLong();
        quote.totalDiscount = query.value(5).toLongLong();
        quote.total = query.value(6).toLongLong();
        quote.promoCode = query.value(7).toString().toStdString();
        quote.loyaltyCardActive = query.value(8).toBool();

        payment.success = true;
        payment.method = query.value(9).toString().toStdString();
        payment.paid = query.value(10).toLongLong();
        payment.error = "";
    }

    Cart cart = readReceiptItems(id);

    return Receipt(id, date, cart, quote, payment);
}

std::vector<Receipt> Database::getReceipts() const
{
    std::vector<int> receipt_ids;

    {
        QSqlQuery query(connection());

        prepare(query, "SELECT id FROM receipts ORDER BY id");

        executePrepared(query);

        while (nextRow(query))
        {
            receipt_ids.push_back(query.value(0).toInt());
        }
    }

    std::vector<Receipt> receipts;

    for (int id : receipt_ids)
    {
        receipts.push_back(getReceipt(id));
    }

    return receipts;
}

void Database::decreaseStock(int id, int quantity)
{
    if (quantity <= 0)
        throw ShopException("Invalid quantity");

    QSqlQuery query(connection());

    prepare(query, "UPDATE inventory SET quantity = quantity - :quantity WHERE product_id = :id AND quantity >= :quantity");

    query.bindValue(":id", id);
    query.bindValue(":quantity", quantity);

    executePrepared(query);

    if (query.numRowsAffected() != 1)
        throw ShopException("Not enough products in stock");
}

Receipt Database::commitPurchase(const Cart& cart, const Quote& quote, const PaymentResult& payment, const std::string& date)
{
    if (cart.empty())
        throw ShopException("Cart is empty");

    if (!payment.success)
        throw ShopException("Payment was not successful");

    execute("BEGIN IMMEDIATE");

    try
    {
        for (const CartItem& item : cart.getItems())
        {
            int id = item.getProduct().getId();

            Product current_product = getProduct(id);

            if (current_product.getPrice() != item.getProduct().getPrice())
                throw ShopException("Product price has changed");

            decreaseStock(id, item.getQuantity());
        }

        Receipt receipt = insertReceipt(cart, quote, payment, date);

        execute("COMMIT");

        return receipt;
    }
    catch (...)
    {
        try
        {
            execute("ROLLBACK");
        }
        catch (const std::exception& e)
        {
            qWarning() << "Rollback failed:" << e.what();
        }

        throw;
    }
}

void Database::seedDefaultProducts()
{
    execute("BEGIN IMMEDIATE");

    try
    {
        bool initialized = false;

        {
            QSqlQuery query(connection());

            prepare(query, "SELECT name FROM seed_history WHERE name = 'default_products_v1'");

            executePrepared(query);

            initialized = nextRow(query);
        }

        if (!initialized)
        {
            struct SeedProduct
            {
                Product product;
                int quantity;
            };

            const std::vector<SeedProduct> products =
            {
                // Dairy products
                {Product(101, "Молоко 3,2%, 1 л", "Молочные продукты", 8999, "2000000001012"), 50},
                {Product(102, "Кефир 2,5%, 1 л", "Молочные продукты", 9499, "2000000001029"), 35},
                {Product(103, "Сметана 20%, 300 г", "Молочные продукты", 11999, "2000000001036"), 30},
                {Product(104, "Творог 5%, 200 г", "Молочные продукты", 12999, "2000000001043"), 25},
                {Product(105, "Сыр Гауда, 200 г", "Молочные продукты", 25999, "2000000001050"), 25},
                {Product(106, "Масло сливочное, 180 г", "Молочные продукты", 21999, "2000000001067"), 30},

                // Bread and bakery
                {Product(201, "Хлеб пшеничный, 400 г", "Хлеб и выпечка", 5499, "2000000002019"), 40},
                {Product(202, "Хлеб ржаной, 400 г", "Хлеб и выпечка", 6499, "2000000002026"), 35},
                {Product(203, "Багет, 250 г", "Хлеб и выпечка", 7999, "2000000002033"), 25},
                {Product(204, "Круассан, 70 г", "Хлеб и выпечка", 6999, "2000000002040"), 30},
                {Product(205, "Булочка с корицей, 100 г", "Хлеб и выпечка", 5999, "2000000002057"), 25},
                {Product(206, "Лаваш, 200 г", "Хлеб и выпечка", 7499, "2000000002064"), 20},

                // Vegetables and fruits
                {Product(301, "Яблоки, 1 кг", "Овощи и фрукты", 14999, "2000000003016"), 40},
                {Product(302, "Бананы, 1 кг", "Овощи и фрукты", 13999, "2000000003023"), 40},
                {Product(303, "Апельсины, 1 кг", "Овощи и фрукты", 17999, "2000000003030"), 30},
                {Product(304, "Картофель, 1 кг", "Овощи и фрукты", 5999, "2000000003047"), 50},
                {Product(305, "Огурцы, 500 г", "Овощи и фрукты", 12999, "2000000003054"), 25},
                {Product(306, "Томаты, 500 г", "Овощи и фрукты", 15999, "2000000003061"), 25},

                // Drinks
                {Product(401, "Вода питьевая, 0,5 л", "Напитки", 3999, "2000000004013"), 100},
                {Product(402, "Вода питьевая, 1,5 л", "Напитки", 5999, "2000000004020"), 70},
                {Product(403, "Кола, 1 л", "Напитки", 11999, "2000000004037"), 50},
                {Product(404, "Сок яблочный, 1 л", "Напитки", 14999, "2000000004044"), 40},
                {Product(405, "Сок апельсиновый, 1 л", "Напитки", 16999, "2000000004051"), 40},
                {Product(406, "Чай холодный, 0,5 л", "Напитки", 8999, "2000000004068"), 50},

                // Grocery
                {Product(501, "Рис, 900 г", "Бакалея", 11999, "2000000005010"), 40},
                {Product(502, "Гречка, 900 г", "Бакалея", 9999, "2000000005027"), 40},
                {Product(503, "Макароны, 450 г", "Бакалея", 8999, "2000000005034"), 50},
                {Product(504, "Мука, 1 кг", "Бакалея", 7999, "2000000005041"), 40},
                {Product(505, "Сахар, 1 кг", "Бакалея", 8499, "2000000005058"), 50},
                {Product(506, "Масло подсолнечное, 1 л", "Бакалея", 14999, "2000000005065"), 35},

                // Sweets and snacks
                {Product(601, "Шоколад молочный, 90 г", "Сладости и снеки", 11999, "2000000006017"), 50},
                {Product(602, "Шоколад тёмный, 90 г", "Сладости и снеки", 12999, "2000000006024"), 40},
                {Product(603, "Чипсы, 140 г", "Сладости и снеки", 14999, "2000000006031"), 45},
                {Product(604, "Печенье, 300 г", "Сладости и снеки", 10999, "2000000006048"), 35},
                {Product(605, "Вафли, 200 г", "Сладости и снеки", 8999, "2000000006055"), 35},
                {Product(606, "Мармелад, 150 г", "Сладости и снеки", 9999, "2000000006062"), 40}
            };

            for (const SeedProduct& entry : products)
            {
                insertProduct(entry.product, entry.quantity);
            }

            execute("INSERT INTO seed_history (name) VALUES ('default_products_v1')");
        }

        execute("COMMIT");
    }
    catch (...)
    {
        try
        {
            execute("ROLLBACK");
        }
        catch (const std::exception& e)
        {
            qWarning() << "Rollback failed:" << e.what();
        }

        throw;
    }
}