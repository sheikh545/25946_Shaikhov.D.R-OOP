#pragma once

#include <stdexcept>

/*!
 * \brief Exception for errors in shop operations.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Used to report errors in shop operations.
 */

class ShopException : public std::runtime_error
{
public:
	/// \brief Uses the constructors of std::runtime_error.
	using std::runtime_error::runtime_error;
};

