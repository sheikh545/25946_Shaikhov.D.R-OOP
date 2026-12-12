#include "QuantityDiscount.h"

QuantityDiscount::QuantityDiscount(int id, const std::string& name) : Discount(id, name) {}

long long QuantityDiscount::calculate(const Cart& cart) const
{
    cart.calculateTotal();

    long long discount = 0;

    for (const CartItem& item : cart.getItems())
    {
        if (item.getQuantity() > threshold)
        {
            long long total = item.calculateTotal();

            long long item_discount = (total / 100) * rate + (total % 100) * rate / 100;

            discount += item_discount;
        }
    }

    return discount;
}

bool QuantityDiscount::isApplicable(const Cart& cart) const
{
    for (const CartItem& item : cart.getItems())
    {
        if (item.getQuantity() > threshold)
            return true;
    }

    return false;
}   