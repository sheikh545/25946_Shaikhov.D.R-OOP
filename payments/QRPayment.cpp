#include "QRPayment.h"

QRPayment::QRPayment(bool approved): approved(approved){}

PaymentResult QRPayment::pay(long long total) const
{
    validateTotal(total);

    if (!approved)
    { 
        return PaymentResult{false, "QR", 0, "QR payment declined" };
    }

    return PaymentResult{true, "QR", total, ""};
}