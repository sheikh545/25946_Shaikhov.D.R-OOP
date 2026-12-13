#pragma once

#include <string>

/*!
 * \brief Stores the result of a payment.
 * \author Damir Shaikhov 
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Contains the payment status, method, paid amount and error message.
 */
struct PaymentResult
{
    bool success = false; ///< Whether the payment succeeded.
    std::string method; ///< Payment method.
    long long paid = 0; ///< Amount paid in kopecks.
    std::string error; ///< Error message on failure.
};