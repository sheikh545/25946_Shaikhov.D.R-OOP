#include <gtest/gtest.h>
#include "Product.h"
#include "ShopException.h"

class ProductTest : public testing::Test
{
protected:
    Product milk{101, "Milk", "Dairy", 8999, "123456"};
};

TEST_F(ProductTest, InitializationConstructor)
{
    EXPECT_EQ(milk.getId(), 101);
    EXPECT_EQ(milk.getName(), "Milk");
    EXPECT_EQ(milk.getCategory(), "Dairy");
    EXPECT_EQ(milk.getPrice(), 8999);
    EXPECT_EQ(milk.getBarcode(), "123456");
}

TEST_F(ProductTest, Setters)
{
    milk.setName("Chocolate Milk");
    milk.setCategory("Drinks");
    milk.setPrice(10000);
    milk.setBarcode("123457");

    EXPECT_EQ(milk.getName(), "Chocolate Milk");
    EXPECT_EQ(milk.getCategory(), "Drinks");
    EXPECT_EQ(milk.getPrice(), 10000);
    EXPECT_EQ(milk.getBarcode(), "123457");
}

TEST_F(ProductTest, InvalidConstructor)
{
    EXPECT_THROW(Product(0, "Milk", "Dairy", 8999, "123456"), ShopException);
    EXPECT_THROW(Product(-1, "Milk", "Dairy", 8999, "123456"), ShopException);
    EXPECT_THROW(Product(101, "", "Dairy", 8999, "123456"), ShopException);
    EXPECT_THROW(Product(101, "Milk", "", 8999, "123456"), ShopException);
    EXPECT_THROW(Product(101, "Milk", "Dairy", 0, "123456"), ShopException);
    EXPECT_THROW(Product(101, "Milk", "Dairy", -100, "123456"), ShopException);
    EXPECT_THROW(Product(101, "Milk", "Dairy", 8999, ""),ShopException);
}

TEST_F(ProductTest, InvalidSetters)
{
    EXPECT_THROW(milk.setName(""), ShopException);
    EXPECT_THROW(milk.setCategory(""), ShopException);
    EXPECT_THROW(milk.setPrice(0), ShopException);
    EXPECT_THROW(milk.setPrice(-100), ShopException);
    EXPECT_THROW(milk.setBarcode(""), ShopException);

    EXPECT_EQ(milk.getName(), "Milk");
    EXPECT_EQ(milk.getCategory(), "Dairy");
    EXPECT_EQ(milk.getPrice(), 8999);
    EXPECT_EQ(milk.getBarcode(), "123456");
}

TEST_F(ProductTest, BoundaryValues)
{
    Product product(1, "A", "B", 1, "000123");

    EXPECT_EQ(product.getId(), 1);
    EXPECT_EQ(product.getPrice(), 1);
    EXPECT_EQ(product.getBarcode(), "000123");
}

TEST_F(ProductTest, IndependentCopy)
{
    Product copy = milk;

    copy.setName("Chocolate Milk");
    copy.setPrice(12000);

    EXPECT_EQ(copy.getName(), "Chocolate Milk");
    EXPECT_EQ(copy.getPrice(), 12000);

    EXPECT_EQ(milk.getName(), "Milk");
    EXPECT_EQ(milk.getPrice(), 8999);
}