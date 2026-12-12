#include "LoyaltyCardDiscount.h"

long long LoyaltyCardDiscount::calculate(const Cart& cart) const
{
    long long total = cart.calculateTotal();

    long long discount = (total / 100) * rate + (total % 100) * rate / 100;

    return discount;
}