#include "Cart.h"
#include "ShopException.h"

#include <limits>

std::vector<CartItem>::iterator Cart::findItem(int id)
{
    for (std::vector<CartItem>::iterator iter = items.begin(); iter != items.end(); ++iter)
    {
        if (iter->getProduct().getId() == id)
            return iter;
    }

    return items.end();
}

void Cart::addProduct(const Product& product, int quantity, int available)
{
    if (quantity <= 0)
        throw ShopException("Invalid quantity");

    if (quantity > available)
        throw ShopException("Not enough products in stock");

    std::vector<CartItem>::iterator iter = findItem(product.getId());

    if (iter != items.end())
    {
        if (iter->getQuantity() > available - quantity)
            throw ShopException("Not enough products in stock");

        if (iter->getProduct().getPrice() != product.getPrice())
            throw ShopException("Product price has changed");

        int new_quantity = iter->getQuantity() + quantity;
        iter->setQuantity(new_quantity);
    }
    else
    {
        items.push_back(CartItem(product, quantity));
    }
}

void Cart::removeProduct(int id)
{
    std::vector<CartItem>::iterator iter = findItem(id);

    if (iter == items.end())
        throw ShopException("Product not found in cart");

    items.erase(iter);
}

void Cart::changeQuantity(int id, int quantity, int available)
{
    if (quantity <= 0)
        throw ShopException("Invalid quantity");

    if (quantity > available)
        throw ShopException("Not enough products in stock");

    std::vector<CartItem>::iterator iter = findItem(id);

    if (iter == items.end())
        throw ShopException("Product not found in cart");

    iter->setQuantity(quantity);
}

const std::vector<CartItem>& Cart::getItems() const
{
    return items;
}

long long Cart::calculateTotal() const
{
    long long total = 0;

    const long long max_price = std::numeric_limits<long long>::max();

    for (const CartItem& item : items)
    {
        long long item_total = item.calculateTotal();

        if (item_total > max_price - total)
            throw ShopException("Cart total overflow");

        total += item_total;
    }

    return total;
}

bool Cart::empty() const
{
    return items.empty();
}

void Cart::clear()
{
    items.clear();
}