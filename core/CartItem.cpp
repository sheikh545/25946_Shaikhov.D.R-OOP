#include "CartItem.h"
#include "ShopException.h"

#include <limits>

CartItem::CartItem(const Product& product, int quantity) : product(product), quantity(quantity)
{
	if (quantity <= 0)
		throw ShopException("Invalid quantity");
}

const Product& CartItem::getProduct() const
{
	return product;
}

int CartItem::getQuantity() const
{
	return quantity;
}

void CartItem::setQuantity(int quantity)
{
	if (quantity <= 0)
		throw ShopException("Invalid quantity");

	this->quantity = quantity;
}

long long CartItem::calculateTotal() const
{
	if (product.getPrice() > std::numeric_limits<long long>::max() / quantity)
		throw ShopException("Invalid price or quantity");

	return product.getPrice() * quantity;
}