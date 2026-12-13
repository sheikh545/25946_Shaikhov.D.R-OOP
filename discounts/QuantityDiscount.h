#pragma once

#include "Discount.h"

/*!
 * \brief Calculates a discount based on product quantity.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Applies a 15 percent discount to each cart item with more than 10 units.
 */

class QuantityDiscount : public Discount
{
    static constexpr int threshold = 10; ///< Quantity must exceed this value.
    static constexpr int rate = 15; ///< Discount rate in percent.

public:
    /// \brief Creates a quantity discount.
    /// \param id Discount ID.
    /// \param name Discount name.
    /// \throw ShopException If the ID is not positive or the name is empty.
    QuantityDiscount(int id, const std::string& name);
    /// \brief Checks whether the cart contains an item with more than 10 units.
    /// \param cart Cart to check.
    /// \return True if the discount is applicable, otherwise false.
    bool isApplicable(const Cart& cart) const;
    /// \brief Calculates the quantity discount.
    /// \details Rounds the discount down to whole kopecks for each eligible item.
    /// \param cart Cart used for the calculation.
    /// \return Total quantity discount in kopecks.
    /// \throw ShopException If an item total or the cart total overflows.
    long long calculate(const Cart& cart) const override;
};