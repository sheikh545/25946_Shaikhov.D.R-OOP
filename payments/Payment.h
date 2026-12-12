#pragma once

#include "PaymentResult.h"

class Payment
{
protected:
    static void validateTotal(long long total);

public:
    virtual PaymentResult pay(long long total) const = 0;
    virtual ~Payment() = default;
};