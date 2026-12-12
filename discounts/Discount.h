#pragma once

#include "Cart.h"
#include <string>

class Discount
{
    int id;
    std::string name;

public:
    Discount(int id, const std::string& name);

    int getId() const;
    const std::string& getName() const;

    virtual long long calculate(const Cart& cart) const = 0;

    virtual ~Discount() = default;
};