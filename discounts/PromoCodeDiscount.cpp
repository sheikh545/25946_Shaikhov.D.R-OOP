#include "PromoCodeDiscount.h"
#include "ShopException.h"

PromoCodeDiscount::PromoCodeDiscount(int id, const std::string& name, const std::string& code, long long amount) : Discount(id, name), code(code), amount(amount)
{
    if (code.empty())
        throw ShopException("Promo code cannot be empty");

    if (amount != 10000 && amount != 50000 && amount != 100000)
        throw ShopException("Invalid promo code amount");
}

const std::string& PromoCodeDiscount::getCode() const
{
    return code;
}

long long PromoCodeDiscount::getAmount() const
{
    return amount;
}

long long PromoCodeDiscount::calculate(const Cart& cart) const
{
    long long total = cart.calculateTotal();

    long long max_discount = (total / 100) * maxRate + (total % 100) * maxRate / 100;

    if (amount > max_discount)
        return max_discount;

    return amount;
}