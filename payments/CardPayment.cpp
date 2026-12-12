#include "CardPayment.h"

CardPayment::CardPayment(bool approved) : approved(approved){}

PaymentResult CardPayment::pay(long long total) const
{
    validateTotal(total);

    if (!approved)
    {
        return PaymentResult{false, "Card", 0, "Card payment declined"};
    }

    return PaymentResult{ true,"Card", total, ""};
}