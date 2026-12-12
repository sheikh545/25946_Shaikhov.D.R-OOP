#pragma once

#include "Discount.h"

class LoyaltyCardDiscount : public Discount
{
    static constexpr int rate = 5;

public:
    using Discount::Discount;

    long long calculate(const Cart& cart) const override;
};