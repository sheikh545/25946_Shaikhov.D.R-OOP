#pragma once

#include "Payment.h"

class CardPayment : public Payment
{
    bool approved;

public:
    explicit CardPayment(bool approved = true);
    PaymentResult pay(long long total) const override;
};