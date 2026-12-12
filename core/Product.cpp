#include "Product.h"
#include "ShopException.h"

Product::Product(int id, const std::string& name, const std::string& category, long long price, const std::string& barcode) : id(id), name(name), category(category), price(price), barcode(barcode)
{
	if (id <= 0)
		throw ShopException("Invalid product ID");

	validateText(name, "Product name can't be empty");
	validateText(category, "Category can't be empty");
	validateText(barcode, "Barcode can't be empty");

	validatePrice(price);
}

void Product::validateText(const std::string& value, const char* message)
{
	if (value.empty())
		throw ShopException(message);
}

void Product::validatePrice(long long price)
{
	if (price <= 0)
		throw ShopException("Invalid product price");
}

int Product::getId() const
{
	return id;
}

const std::string& Product::getName() const
{
	return name;
}

const std::string& Product::getCategory() const
{
	return category;
}

long long Product::getPrice() const
{
	return price;
}

const std::string& Product::getBarcode() const
{
	return barcode;
}

void Product::setName(const std::string& name)
{
	validateText(name, "Product name can't be empty");
	this->name = name;
}

void Product::setCategory(const std::string& category)
{
	validateText(category, "Category can't be empty");
	this->category = category;
}

void Product::setPrice(long long price)
{
	validatePrice(price);
	this->price = price;
}

void Product::setBarcode(const std::string& barcode)
{
	validateText(barcode, "Barcode can't be empty");
	this->barcode = barcode;
}
