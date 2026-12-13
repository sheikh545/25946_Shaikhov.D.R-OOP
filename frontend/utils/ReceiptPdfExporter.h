#pragma once
#include <vector>
#include "Receipt.h"

/*!
 * \brief Creates PDF receipts.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Uses Qt to generate the PDF in memory without writing a separate file.
 */
class ReceiptPdfExporter
{
public:
    /// \brief Generates a PDF from a receipt.
    /// \param receipt Completed purchase receipt.
    /// \return PDF data as a byte vector.
    /// \throw std::runtime_error If the PDF buffer, document or page cannot be created or the output is invalid.
    static std::vector<unsigned char> create(const Receipt& receipt);
};
