#include "Payment.h"
#include "ShopException.h"

void Payment::validateTotal(long long total)
{
    if (total <= 0)
        throw ShopException("Invalid payment amount");
}