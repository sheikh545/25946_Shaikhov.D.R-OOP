#pragma once

#include "Discount.h"

class PromoCodeDiscount : public Discount
{
    std::string code;
    long long amount;

    static constexpr int maxRate = 25;

public:
    PromoCodeDiscount(int id, const std::string& name, const std::string& code, long long amount);

    const std::string& getCode() const;

    long long getAmount() const;

    long long calculate(const Cart& cart) const override;
};