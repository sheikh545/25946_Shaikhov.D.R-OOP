#pragma once

#include "Product.h"

/*!
 * \brief Represents one product in the cart and its quantity.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Stores a product and its quantity in the cart.
 */

class CartItem
{
	Product product; ///< Copy of the product.
	int quantity; ///< Number of units.

public:
	/// \brief Creates a cart item.
	/// \param product Product to store.
	/// \param quantity Number of units.
	/// \throw ShopException If the quantity is zero or negative.
	CartItem(const Product& product, int quantity);

	/// \brief Returns the stored product.
	/// \return Reference to the product.
	const Product& getProduct() const;
	/// \brief Returns the item quantity.
	/// \return Number of units.
	int getQuantity() const;

	/// \brief Changes the item quantity.
	/// \param quantity New number of units.
	/// \throw ShopException If the quantity is zero or negative.
	void setQuantity(int quantity);
	/// \brief Calculates the price of all units of this item.
	/// \return Total price in kopecks.
	/// \throw ShopException If the total exceeds the long long range.
	long long calculateTotal() const;
};
