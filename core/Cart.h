#pragma once

#include "CartItem.h"
#include <vector>

/*!
 * \brief Stores products selected by the customer.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Allows the customer to add and remove products and change their quantities.
 */

class Cart
{
    std::vector<CartItem> items;///< Items in the cart.
    /// \brief Finds a cart item by product ID.
    /// \param id Product ID.
    /// \return Iterator to the item or items.end() if not found.
    std::vector<CartItem>::iterator findItem(int id);

public:
    /// \brief Adds a product or increases its quantity in the cart.
    /// \param product Product to add.
    /// \param quantity Number of units to add.
    /// \param available Number of units in stock.
    /// \throw ShopException If the quantity is invalid, stock is insufficient or the price has changed.
    void addProduct(const Product& product, int quantity, int available);
    /// \brief Removes a product from the cart.
    /// \param id Product ID.
    /// \throw ShopException If the product is not in the cart.
    void removeProduct(int id);
    /// \brief Sets the quantity of an existing cart item.
    /// \param id Product ID.
    /// \param quantity New number of units.
    /// \param available Number of units in stock.
    /// \throw ShopException If the quantity is invalid, stock is insufficient or the product is not in the cart.
    void changeQuantity(int id, int quantity, int available);

    /// \brief Returns all cart items.
    /// \return Reference to the list of items.
    const std::vector<CartItem>& getItems() const;
    /// \brief Calculates the cart total before discounts.
    /// \return Total price in kopecks.
    /// \throw ShopException If an item total or the cart total exceeds the long long range.
    long long calculateTotal() const;
    /// \brief Checks whether the cart is empty.
    /// \return True if the cart has no items.
    bool empty() const;

    /// \brief Removes all items from the cart.
    void clear();
};
