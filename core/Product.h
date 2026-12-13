#pragma once

#include <string>

/*!
 * \brief Stores product information.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Stores the ID, name, category, price and barcode.
 */

class Product
{
	int id; ///< Product ID.
	std::string name; ///< Product name.
	std::string category; ///< Product category.
	long long price; ///< Price in kopecks.
	std::string barcode; ///< Product barcode.

	/// \brief Checks that a string is not empty.
	/// \param value String to check.
	/// \param message Error message.
	/// \throw ShopException If the string is empty.
	static void validateText(const std::string& value, const char* message);
	/// \brief Checks that the price is positive.
	/// \param price Price in kopecks.
	/// \throw ShopException If the price is zero or negative.
	static void validatePrice(long long price);

public:
	/// \brief Creates a product.
	/// \param id Product ID.
	/// \param name Product name.
	/// \param category Product category.
	/// \param price Price in kopecks.
	/// \param barcode Product barcode.
	/// \throw ShopException If the ID or price is not positive, or a string is empty.
	Product(int id, const std::string& name, const std::string& category, long long price, const std::string& barcode);

	/// \brief Returns the product ID.
	/// \return Product ID.
	int getId() const;
	/// \brief Returns the product name.
	/// \return Reference to the product name.
	const std::string& getName() const;
	/// \brief Returns the product category.
	/// \return Reference to the category.
	const std::string& getCategory() const;
	/// \brief Returns the product price.
	/// \return Price in kopecks.
	long long getPrice() const;
	/// \brief Returns the product barcode.
	/// \return Reference to the barcode.
	const std::string& getBarcode() const;

	/// \brief Changes the product name.
	/// \param name New name.
	/// \throw ShopException If the name is empty.
	void setName(const std::string& name);
	/// \brief Changes the product category.
	/// \param category New category.
	/// \throw ShopException If the category is empty.
	void setCategory(const std::string& category);
	/// \brief Changes the product price.
	/// \param price New price in kopecks.
	/// \throw ShopException If the price is zero or negative.
	void setPrice(long long price);
	/// \brief Changes the product barcode.
	/// \param barcode New barcode.
	/// \throw ShopException If the barcode is empty.
	void setBarcode(const std::string& barcode);
};