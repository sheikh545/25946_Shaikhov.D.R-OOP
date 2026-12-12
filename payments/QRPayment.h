#pragma once

#include "Payment.h"

class QRPayment : public Payment
{
    bool approved;

public:
    explicit QRPayment(bool approved = true);
    PaymentResult pay(long long total) const override;
};