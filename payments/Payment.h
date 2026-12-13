#pragma once

#include "PaymentResult.h"

/*!
 * \brief Base class for payment methods.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Defines a common interface for simulated payments.
 */

class Payment
{
protected:
    /// \brief Checks the payment amount.
    /// \param total Amount in kopecks.
    /// \throw ShopException If the amount is zero or negative.
    static void validateTotal(long long total);

public:
    /// \brief Processes a simulated payment.
    /// \param total Amount to pay in kopecks.
    /// \return Payment result.
    /// \throw ShopException If the amount is zero or negative.
    virtual PaymentResult pay(long long total) const = 0;
    /// \brief Virtual destructor.
    virtual ~Payment() = default;
};