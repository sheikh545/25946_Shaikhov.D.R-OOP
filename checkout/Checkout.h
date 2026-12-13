#pragma once

#include "Inventory.h"
#include "Cart.h"
#include "Quote.h"

#include "QuantityDiscount.h"
#include "PromoCodeDiscount.h"
#include "LoyaltyCardDiscount.h"
#include "Receipt.h"
#include "Payment.h"


/*!
 * \brief Manages the purchase process.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Handles the cart, discounts, payment and receipt creation.
 */
class Checkout
{
    Inventory& inventory; ///< Access to products and stock.
    Database& database; ///< Database used for the purchase.
    Cart cart; ///< Current shopping cart.

    QuantityDiscount quantity_discount; ///< Quantity discount rule.
    LoyaltyCardDiscount loyalty_card; ///< Loyalty card discount rule.

    std::string active_promo_code; ///< Current promo code or an empty string.
    bool loyalty_card_active = false; ///< Whether the loyalty card is active.

    /// \brief Checks the cart against current stock and prices.
    /// \throw ShopException If the cart is empty, a product is unavailable, stock is insufficient or a price has changed.
    void validateCart() const;
    /// \brief Compares the expected and current quotes.
    /// \param expected Quote confirmed by the customer.
    /// \param current Newly calculated quote.
    /// \throw ShopException If the quotes differ.
    void validateQuote(const Quote& expected, const Quote& current) const;

    /// \brief Removes the promo code if the quantity discount applies.
    void checkPromoCompatibility();

public:
    /// \brief Creates a checkout with an empty cart.
    /// \param inventory Inventory used to access products and the database.
    explicit Checkout(Inventory& inventory);

    /// \brief Searches for products by name and category.
    /// \param query Part of the product name. Empty means any name.
    /// \param category Product category. Empty means any category.
    /// \return Matching products ordered by ID.
    /// \throw ShopException If a database operation fails.
    std::vector<Product> searchProducts(const std::string& query, const std::string& category = "") const;

    /// \brief Adds a product to the cart by ID.
    /// \param id Product ID.
    /// \param quantity Number of units to add.
    /// \throw ShopException If the product is not found, the quantity is invalid, stock is insufficient or the cart price has changed.
    void addProduct(int id, int quantity = 1);
    /// \brief Adds a product to the cart by barcode.
    /// \param barcode Product barcode.
    /// \param quantity Number of units to add.
    /// \throw ShopException If the product is not found or cannot be added to the cart.
    void addBarcode(const std::string& barcode, int quantity = 1);
    /// \brief Removes a product from the cart.
    /// \param id Product ID.
    /// \throw ShopException If the product is not in the cart.
    void removeProduct(int id);
    /// \brief Changes the quantity of a product in the cart.
    /// \param id Product ID.
    /// \param quantity New number of units.
    /// \throw ShopException If the product is not found, the quantity is invalid or stock is insufficient.
    void changeQuantity(int id, int quantity);
    /// \brief Returns the current cart.
    /// \return Const reference to the cart.
    const Cart& getCart() const;
    /// \brief Clears the cart and removes active discounts.
    void clearCart();
    /// \brief Checks and activates a promo code.
    /// \param code Promo code to apply.
    /// \throw ShopException If the code is not found or the quantity discount applies.
    void applyPromoCode(const std::string& code);
    /// \brief Removes the active promo code.
    void removePromoCode();
    /// \brief Returns the active promo code.
    /// \return Promo code or an empty string.
    const std::string& getActivePromoCode() const;
    /// \brief Activates the loyalty card discount.
    void activateLoyaltyCard();
    /// \brief Deactivates the loyalty card discount.
    void deactivateLoyaltyCard();
    /// \brief Checks whether the loyalty card is active.
    /// \return True if the loyalty card is active.
    bool isLoyaltyCardActive() const;
    /// \brief Calculates the purchase total and applicable discounts.
    /// \details Limits the combined discount to 25 percent of the subtotal.
    /// \return Quote with all amounts in kopecks.
    /// \throw ShopException If the cart total overflows or the active promo code cannot be read.
    Quote calculateQuote() const;

    /// \brief Validates the purchase, processes payment and saves the receipt.
    /// \details Clears the cart after the purchase is saved successfully.
    /// \param payment Payment method used for the purchase.
    /// \param expected_quote Quote confirmed by the customer.
    /// \return Receipt for the completed purchase.
    /// \throw ShopException If validation, payment or a database operation fails.
    Receipt completePurchase(const Payment& payment, const Quote& expected_quote);
};