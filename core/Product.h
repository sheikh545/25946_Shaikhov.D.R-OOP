#pragma once

#include <string>

class Product
{
	int id;
	std::string name;
	std::string category;
	long long price;
	std::string barcode;

	static void validateText(const std::string& value, const char* message);
	static void validatePrice(long long price);

public:
	Product(int id, const std::string& name, const std::string& category, long long price, const std::string& barcode);

	int getId() const;
	const std::string& getName() const;
	const std::string& getCategory() const;
	long long getPrice() const;
	const std::string& getBarcode() const;

	void setName(const std::string& name);
	void setCategory(const std::string& category);
	void setPrice(long long price);
	void setBarcode(const std::string& barcode);
};