#pragma once

#include "Cart.h"
#include "Quote.h"
#include "PaymentResult.h"

#include <string>
#include <vector>

/*!
 * \brief Stores information about a completed purchase.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Contains the purchased items, date, price calculation and payment result.
 */

class Receipt
{
    int id; ///< Receipt ID.
    std::string date; ///< Purchase date and time.
    std::vector<CartItem> items; ///< Copy of the purchased items.

    Quote quote; ///< Price and discount information.
    PaymentResult payment; ///< Payment result.

    /// \brief Formats a non-negative amount in rubles with two decimal places.
    /// \param amount Amount in kopecks.
    /// \return Formatted amount.
    static std::string formatMoney(long long amount);

public:
    /// \brief Creates a receipt for a successful purchase.
    /// \param id Receipt ID.
    /// \param date Purchase date and time.
    /// \param cart Cart containing the purchased items.
    /// \param quote Calculated price and discounts.
    /// \param payment Successful payment result.
    /// \throw ShopException If the ID, date, cart, totals or payment result are invalid.
    Receipt(int id, const std::string& date, const Cart& cart, const Quote& quote, const PaymentResult& payment);

    /// \brief Returns the receipt ID.
    /// \return Receipt ID.
    int getId() const;

    /// \brief Returns the purchase date and time.
    /// \return Const reference to the date string.
    const std::string& getDate() const;
    /// \brief Returns the purchased items.
    /// \return Const reference to the list of items.
    const std::vector<CartItem>& getItems() const;
    /// \brief Returns the purchase price and discounts.
    /// \return Const reference to the quote.
    const Quote& getQuote() const;
    /// \brief Returns the payment information.
    /// \return Const reference to the payment result.
    const PaymentResult& getPayment() const;

    /// \brief Creates a text version of the receipt.
    /// \return Receipt as a string.
    std::string toString() const;
};