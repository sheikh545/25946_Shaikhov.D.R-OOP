#include <gtest/gtest.h>
#include "ShopException.h"

TEST(ShopExceptionTest, ErrorMessage)
{
    ShopException exception("Invalid price");
    EXPECT_STREQ(exception.what(), "Invalid price");
}

TEST(ShopExceptionTest, StandardExceptionInheritance)
{
    EXPECT_THROW(throw ShopException("Shop error"),std::runtime_error);
    EXPECT_THROW(throw ShopException("Shop error"),std::exception);
}