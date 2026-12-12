#include "Receipt.h"
#include "ShopException.h"

#include <sstream>
#include <iomanip>

Receipt::Receipt(int id, const std::string& date, const Cart& cart, const Quote& quote, const PaymentResult& payment) : id(id), date(date), items(cart.getItems()), quote(quote), payment(payment)
{
    if (id <= 0)
        throw ShopException("Invalid receipt ID");

    if (date.empty())
        throw ShopException("Receipt date cannot be empty");

    if (items.empty())
        throw ShopException("Cannot create receipt for empty cart");

    if (quote.subtotal != cart.calculateTotal())
        throw ShopException("Invalid receipt subtotal");

    if (quote.totalDiscount < 0 || quote.totalDiscount > quote.subtotal)
        throw ShopException("Invalid receipt discount");

    if (quote.total != quote.subtotal - quote.totalDiscount)
        throw ShopException("Invalid receipt total");

    if (!payment.success)
        throw ShopException("Payment was not successful");

    if (payment.paid != quote.total)
        throw ShopException("Invalid paid amount");

    if (payment.method.empty() || !payment.error.empty())
        throw ShopException("Invalid payment result");
}

int Receipt::getId() const
{
    return id;
}

const std::string& Receipt::getDate() const
{
    return date;
}

const std::vector<CartItem>& Receipt::getItems() const
{
    return items;
}

const Quote& Receipt::getQuote() const
{
    return quote;
}

const PaymentResult& Receipt::getPayment() const
{
    return payment;
}

std::string Receipt::formatMoney(long long amount)
{
    std::ostringstream stream;
    stream << amount / 100 << '.' << std::setfill('0') << std::setw(2) << amount % 100;

    return stream.str();
}

std::string Receipt::toString() const
{
    std::ostringstream stream;

    stream << "========== RECEIPT ==========\n";
    stream << "Receipt ID: " << id << '\n';
    stream << "Date: " << date << '\n';

    stream << "-----------------------------\n";

    for (const CartItem& item : items)
    {
        stream << item.getProduct().getName() << '\n';
        stream << item.getQuantity() << " x " << formatMoney(item.getProduct().getPrice()) << " = " << formatMoney(item.calculateTotal()) << " RUB\n";
    }
    stream << "-----------------------------\n";

    stream << "Subtotal: " << formatMoney(quote.subtotal) << " RUB\n";
    stream << "Quantity discount: " << formatMoney(quote.quantityDiscount) << " RUB\n";
    stream << "Promo code: " << quote.promoCode << '\n';
    stream << "Promo discount: " << formatMoney(quote.promoDiscount) << " RUB\n";
    stream << "Loyalty discount: " << formatMoney(quote.loyaltyDiscount) << " RUB\n";
    stream << "Total discount: " << formatMoney(quote.totalDiscount) << " RUB\n";

    stream << "-----------------------------\n";

    stream << "Total: " << formatMoney(quote.total) << " RUB\n";
    stream << "Payment method: " << payment.method << '\n';
    stream << "Paid: " << formatMoney(payment.paid) << " RUB\n";

    stream << "=============================\n";

    stream << "Thank you for your purchase!\n";

    return stream.str();
}