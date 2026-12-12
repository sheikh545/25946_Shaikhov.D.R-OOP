#pragma once

#include "Product.h"

class CartItem
{
	Product product;
	int quantity;

public:
	CartItem(const Product& product, int quantity);

	const Product& getProduct() const;
	int getQuantity() const;

	void setQuantity(int quantity);
	long long calculateTotal() const;
};