#pragma once

#include "CartItem.h"
#include <vector>

class Cart
{
    std::vector<CartItem> items;
    std::vector<CartItem>::iterator findItem(int id);

public:
    void addProduct(const Product& product, int quantity, int available);
    void removeProduct(int id);
    void changeQuantity(int id, int quantity,int available);

    const std::vector<CartItem>& getItems() const;
    long long calculateTotal() const;
    bool empty() const;

    void clear();
};