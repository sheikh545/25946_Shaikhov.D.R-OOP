#pragma once

#include "Cart.h"
#include "Quote.h"
#include "PaymentResult.h"

#include <string>
#include <vector>

class Receipt
{
    int id;
    std::string date;
    std::vector<CartItem> items;

    Quote quote;
    PaymentResult payment;

    static std::string formatMoney(long long amount);

public:
    Receipt(int id, const std::string& date, const Cart& cart, const Quote& quote, const PaymentResult& payment);

    int getId() const;

    const std::string& getDate() const;
    const std::vector<CartItem>& getItems() const;
    const Quote& getQuote() const;
    const PaymentResult& getPayment() const;

    std::string toString() const;
};