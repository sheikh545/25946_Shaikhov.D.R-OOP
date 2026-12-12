#pragma once

#include "Discount.h"

class QuantityDiscount : public Discount
{
    static constexpr int threshold = 10;
    static constexpr int rate = 15;

public:
    QuantityDiscount(int id, const std::string& name);
    bool isApplicable(const Cart& cart) const;
    long long calculate(const Cart& cart) const override;
};