#pragma once

#include "Discount.h"

/*!
 * \brief Calculates a promo code discount.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Uses a fixed amount limited to 25 percent of the cart subtotal.
 */

class PromoCodeDiscount : public Discount
{
    std::string code; ///< Promo code.
    long long amount; ///< Nominal discount in kopecks.

    static constexpr int maxRate = 25; ///< Maximum discount rate in percent.

public:
    /// \brief Creates a promo code discount.
    /// \param id Discount ID.
    /// \param name Discount name.
    /// \param code Promo code.
    /// \param amount Nominal discount in kopecks (10000, 50000 or 100000).
    /// \throw ShopException If the ID, name, code or amount is invalid.
    PromoCodeDiscount(int id, const std::string& name, const std::string& code, long long amount);

    /// \brief Returns the promo code.
    /// \return Reference to the promo code.
    const std::string& getCode() const;

    /// \brief Returns the nominal discount amount.
    /// \return Amount in kopecks.
    long long getAmount() const;

    /// \brief Calculates the promo code discount.
    /// \details Returns the smaller of the nominal amount and 25 percent of the subtotal, rounded down to whole kopecks.
    /// \note Compatibility with the quantity discount is checked by Checkout.
    /// \param cart Cart used for the calculation.
    /// \return Discount amount in kopecks.
    /// \throw ShopException If an item total or the cart total overflows.
    long long calculate(const Cart& cart) const override;
};