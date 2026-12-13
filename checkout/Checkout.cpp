#include "Checkout.h"
#include "ShopException.h"
#include "Database.h"
#include <QDateTime>
#include <QString>

Checkout::Checkout(Inventory& inventory) : inventory(inventory), database(inventory.getDatabase()), quantity_discount(1, "Quantity discount"), loyalty_card(5, "Loyalty card") {}

std::vector<Product> Checkout::searchProducts( const std::string& query, const std::string& category) const
{
    return inventory.searchProducts(query, category);
}

void Checkout::addProduct(int id, int quantity)
{
    Product product = inventory.getProduct(id);

    int available = inventory.getStock(id);

    cart.addProduct(product, quantity, available);

    checkPromoCompatibility();
}
void Checkout::addBarcode(const std::string& barcode, int quantity)
{
    Product product = inventory.findBarcode(barcode);

    addProduct(product.getId(), quantity);
}

void Checkout::removeProduct(int id)
{
    cart.removeProduct(id);
}

void Checkout::changeQuantity(int id, int quantity)
{
    int available = inventory.getStock(id);

    cart.changeQuantity(id, quantity, available);

    checkPromoCompatibility();
}

const Cart& Checkout::getCart() const
{
    return cart;
}

void Checkout::clearCart()
{
    cart.clear();

    removePromoCode();

    deactivateLoyaltyCard();
}

void Checkout::applyPromoCode(const std::string& code)
{
    if (quantity_discount.isApplicable(cart))
        throw ShopException("Promo code cannot be combined with quantity discount");

    database.findPromoCode(code);

    active_promo_code = code;
}

void Checkout::removePromoCode()
{
    active_promo_code.clear();
}

const std::string& Checkout::getActivePromoCode() const
{
    return active_promo_code;
}

void Checkout::activateLoyaltyCard()
{
    loyalty_card_active = true;
}

void Checkout::deactivateLoyaltyCard()
{
    loyalty_card_active = false;
}

bool Checkout::isLoyaltyCardActive() const
{
    return loyalty_card_active;
}

Quote Checkout::calculateQuote() const
{
    Quote quote{};

    quote.subtotal = cart.calculateTotal();

    quote.quantityDiscount = quantity_discount.calculate(cart);

    quote.promoDiscount = 0;
    quote.loyaltyDiscount = 0;

    quote.promoCode = "";
    quote.loyaltyCardActive = isLoyaltyCardActive();

    if (!active_promo_code.empty() && !quantity_discount.isApplicable(cart))
    {
        PromoCodeDiscount promo = database.findPromoCode(active_promo_code);

        quote.promoDiscount = promo.calculate(cart);
        quote.promoCode = active_promo_code;
    }

    if (quote.loyaltyCardActive)
    {
        quote.loyaltyDiscount = loyalty_card.calculate(cart);
    }

    const long long max_discount = quote.subtotal / 4;

    long long remaining_discount = max_discount - quote.quantityDiscount - quote.promoDiscount;

    if (quote.loyaltyDiscount > remaining_discount)
        quote.loyaltyDiscount = remaining_discount;

    quote.totalDiscount = quote.quantityDiscount + quote.promoDiscount + quote.loyaltyDiscount;

    quote.total = quote.subtotal - quote.totalDiscount;

    return quote;
}

void Checkout::validateCart() const
{
    if (cart.empty())
        throw ShopException("Cart is empty");

    for (const CartItem& item : cart.getItems())
    {
        int id = item.getProduct().getId();

        Product current_product = inventory.getProduct(id);

        int available = inventory.getStock(id);

        if (item.getQuantity() > available)
            throw ShopException("Not enough products in stock");

        if (item.getProduct().getPrice() != current_product.getPrice())
            throw ShopException("Product price has changed");
    }
}

void Checkout::validateQuote(const Quote& expected, const Quote& current) const
{
    if (expected.subtotal != current.subtotal || expected.quantityDiscount != current.quantityDiscount || expected.promoDiscount != current.promoDiscount || expected.loyaltyDiscount != current.loyaltyDiscount ||
        expected.totalDiscount != current.totalDiscount || expected.total != current.total || expected.promoCode != current.promoCode || expected.loyaltyCardActive != current.loyaltyCardActive)
    {
        throw ShopException("Purchase quote has changed");
    }
}

Receipt Checkout::completePurchase(const Payment& payment, const Quote& expected_quote)
{
    validateCart();

    Quote current_quote = calculateQuote();

    validateQuote(expected_quote, current_quote);

    PaymentResult result = payment.pay(current_quote.total);

    if (!result.success)
        throw ShopException("Payment failed: " + result.error);

    if (result.paid != current_quote.total)
        throw ShopException("Invalid payment amount");

    std::string date = QDateTime::currentDateTime().toString("dd.MM.yyyy HH:mm:ss").toStdString();

    Receipt receipt = database.commitPurchase(cart, current_quote, result, date);

    clearCart();

    return receipt;
}

void Checkout::checkPromoCompatibility()
{
    if (quantity_discount.isApplicable(cart))
        removePromoCode();
}
