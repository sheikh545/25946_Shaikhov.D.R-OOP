#pragma once

#include <string>
#include <QString>
#include <QSqlDatabase>
#include <vector>
#include <QSqlQuery>
#include "Product.h"
#include "PromoCodeDiscount.h"
#include "Receipt.h"

class Database
{
    QString connection_name;

    QSqlDatabase connection() const;

    void execute(const QString& sql) const;
    static void prepare(QSqlQuery& query, const QString& sql);
    static void executePrepared(QSqlQuery& query);
    static bool nextRow(QSqlQuery& query);

    static Product readProduct(const QSqlQuery& query);

    static PromoCodeDiscount readPromoCode(const QSqlQuery& query);

    Receipt insertReceipt(const Cart& cart, const Quote& quote, const PaymentResult& payment, const std::string& date);
    Cart readReceiptItems(int receipt_id) const;

    void decreaseStock(int id, int quantity);

    void insertProduct(const Product& product, int quantity);

public:
    explicit Database(const std::string& path);

    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    Database(Database&&) = delete;
    Database& operator=(Database&&) = delete;

    bool isOpen() const;
    void initialize();

    void addProduct(const Product& product, int quantity);
    void updateProduct(const Product& product);
    Product getProduct(int id) const;

    Product findBarcode(const std::string& barcode) const;

    std::vector<Product> searchProducts(const std::string& query, const std::string& category = "") const;

    int getStock(int id) const;
    void setStock(int id, int quantity);

    void seedDefaultPromoCodes();
    void addPromoCode(const PromoCodeDiscount& promo);
    PromoCodeDiscount findPromoCode(const std::string& code) const;
    std::vector<PromoCodeDiscount> getPromoCodes() const;

    Receipt getReceipt(int id) const;
    std::vector<Receipt> getReceipts() const;

    Receipt commitPurchase(const Cart& cart, const Quote& quote, const PaymentResult& payment, const std::string& date);

    void seedDefaultProducts();
};