#pragma once

#include "Cart.h"
#include <string>

/*!
 * \brief Base class for discounts.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Defines a common interface for calculating discounts.
 */

class Discount
{
    int id; ///< Discount ID.
    std::string name; ///< Discount name.

public:
    /// \brief Creates a discount.
    /// \param id Discount ID.
    /// \param name Discount name.
    /// \throw ShopException If the ID is not positive or the name is empty.
    Discount(int id, const std::string& name);

    /// \brief Returns the discount ID.
    /// \return Discount ID.
    int getId() const;
    /// \brief Returns the discount name.
    /// \return Reference to the discount name.
    const std::string& getName() const;

    /// \brief Calculates a discount for the cart.
    /// \param cart Cart used for the calculation.
    /// \return Discount amount in kopecks.
    virtual long long calculate(const Cart& cart) const = 0;

    /// \brief Virtual destructor.
    virtual ~Discount() = default;
};