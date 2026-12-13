#pragma once
#include <vector>
#include "Receipt.h"

class ReceiptPdfExporter
{
public:
    static std::vector<unsigned char> create(const Receipt& receipt);
};
