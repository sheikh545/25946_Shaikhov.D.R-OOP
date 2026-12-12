#include "Discount.h"
#include "ShopException.h"

Discount::Discount(int id, const std::string& name) : id(id), name(name)
{
    if (id <= 0)
        throw ShopException("Invalid discount ID");

    if (name.empty())
        throw ShopException("Discount name can't be empty");
}

int Discount::getId() const
{
    return id;
}

const std::string& Discount::getName() const
{
    return name;
}