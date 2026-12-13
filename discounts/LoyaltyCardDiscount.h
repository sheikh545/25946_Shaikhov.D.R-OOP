#pragma once

#include "Discount.h"

/*!
 * \brief Calculates a loyalty card discount.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Uses 5 percent of the original cart subtotal.
 */

class LoyaltyCardDiscount : public Discount
{
    static constexpr int rate = 5; ///< Discount rate in percent.

public:
    /// \brief Inherits the constructor from Discount.
    using Discount::Discount;

    /// \brief Calculates the loyalty card discount.
    /// \details Rounds the result down to whole kopecks.
    /// \note Checkout reduces this amount if the combined discount would exceed 25 percent.
    /// \param cart Cart used for the calculation.
    /// \return Discount amount in kopecks before applying the combined limit.
    /// \throw ShopException If an item total or the cart total overflows.
    long long calculate(const Cart& cart) const override;
};