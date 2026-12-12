#pragma once

#include "Inventory.h"
#include "Cart.h"
#include "Quote.h"

#include "QuantityDiscount.h"
#include "PromoCodeDiscount.h"
#include "LoyaltyCardDiscount.h"
#include "Receipt.h"
#include "Payment.h"


class Checkout
{
    Inventory& inventory;
    Database& database;
    Cart cart;

    QuantityDiscount quantity_discount;
    LoyaltyCardDiscount loyalty_card;

    std::string active_promo_code;
    bool loyalty_card_active = false;

    void validateCart() const;
    void validateQuote(const Quote& expected, const Quote& current) const;

    void checkPromoCompatibility();

public:
    explicit Checkout(Inventory& inventory);

    std::vector<Product> searchProducts( const std::string& query, const std::string& category = "") const;

    void addProduct(int id, int quantity = 1);
    void addBarcode(const std::string& barcode, int quantity = 1);
    void removeProduct(int id);
    void changeQuantity(int id, int quantity);
    const Cart& getCart() const;
    void clearCart();
    void applyPromoCode(const std::string& code);
    void removePromoCode();
    const std::string& getActivePromoCode() const;
    void activateLoyaltyCard();
    void deactivateLoyaltyCard();
    bool isLoyaltyCardActive() const;
    Quote calculateQuote() const;

    Receipt completePurchase(const Payment& payment, const Quote& expected_quote);
};