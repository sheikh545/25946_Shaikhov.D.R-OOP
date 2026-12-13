#pragma once

#include <string>

/*!
 * \brief Stores the purchase price and discounts.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details All monetary values are stored in kopecks.
 */
struct Quote
{
    long long subtotal = 0; ///< Total before discounts.
    long long quantityDiscount = 0; ///< Quantity discount amount.
    long long promoDiscount = 0; ///< Promo code discount amount.
    long long loyaltyDiscount = 0; ///< Loyalty card discount amount.
    long long totalDiscount = 0; ///< Sum of all applied discounts.
    long long total = 0; ///< Total after discounts.

    std::string promoCode; ///< Applied promo code or an empty string.
    bool loyaltyCardActive = false; ///< Whether the loyalty card is active.
};