#pragma once

#include <string>

struct PaymentResult
{
    bool success = false;
    std::string method;
    long long paid = 0;
    std::string error;
};