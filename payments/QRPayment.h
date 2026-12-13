#pragma once

#include "Payment.h"

/*!
 * \brief Simulates payment by QR code.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Returns approval or refusal without contacting a payment system.
 */

class QRPayment : public Payment
{
    bool approved; ///< Whether the simulated payment is approved.

public:
    /// \brief Creates a simulated payment.
    /// \param approved True to approve the payment, false to decline it.
    explicit QRPayment(bool approved = true);
    /// \brief Simulates a QR code payment.
    /// \param total Amount to pay in kopecks.
    /// \return Payment result with the full amount on success or zero on failure.
    /// \throw ShopException If the amount is zero or negative.
    PaymentResult pay(long long total) const override;
};