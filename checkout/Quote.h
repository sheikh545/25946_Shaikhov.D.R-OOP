#pragma once

#include <string>

struct Quote
{
    long long subtotal = 0;
    long long quantityDiscount = 0;
    long long promoDiscount = 0;
    long long loyaltyDiscount = 0;
    long long totalDiscount = 0;
    long long total = 0;

    std::string promoCode;
    bool loyaltyCardActive = false;
};