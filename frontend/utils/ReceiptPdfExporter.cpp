#include "ReceiptPdfExporter.h"
#include <stdexcept>
#include <functional>
#include "CartItem.h"
#include "Product.h"
#include "Quote.h"
#include <string>
#include <QBuffer>
#include <QByteArray>
#include <QPdfWriter>
#include <QPainter>
#include <QPageSize>
#include <QPageLayout>
#include <QMargins>
#include <QFont>
#include <QString>

namespace
{
    /// \brief Formats an amount for the PDF receipt.
    /// \param amount Nonnegative amount in kopecks.
    /// \return Formatted amount in rubles.
    std::string money(long long amount)
    {
        std::string fraction = std::to_string(amount % 100);

        return std::to_string(amount / 100) + "," + (fraction.size() == 1 ? "0" : "") + fraction + " руб.";
    }

    /// \brief Converts UTF-8 text to a Qt string.
    /// \param value UTF-8 string.
    /// \return Converted Qt string.
    QString text(const std::string& value)
    {
        return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size()));
    }
}

std::vector<unsigned char> ReceiptPdfExporter::create(const Receipt& receipt)
{
    QByteArray bytes;
    QBuffer buffer(&bytes);

    if (!buffer.open(QIODevice::WriteOnly))
        throw std::runtime_error("Cannot open PDF buffer");

    {
        QPdfWriter writer(&buffer);

        writer.setResolution(96);
        writer.setPageSize(QPageSize(QPageSize::A4));
        writer.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);

        writer.setTitle(QStringLiteral("NSU Market receipt"));
        QPainter painter;

        if (!painter.begin(&writer))
            throw std::runtime_error("Cannot create PDF");

        painter.setFont(QFont(QStringLiteral("Arial"), 12));

        const int width = writer.width();
        const int height = writer.height();

        int y = 0;

        const std::function<void(const std::string&, bool)> line = [&](const std::string& value, bool bold)
            {
                QFont font(QStringLiteral("Arial"), bold ? 15 : 12);
                font.setBold(bold);
                painter.setFont(font);
                QString content = text(value);
                QRect bounds = painter.boundingRect(QRect(0, 0, width, height), Qt::TextWordWrap, content);

                int line_height = bounds.height() + 12;

                if (y + line_height > height)
                {
                    if (!writer.newPage())
                        throw std::runtime_error("Cannot create PDF page");
                    y = 0;
                }

                painter.drawText(QRect(0, y, width, line_height), Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, content);

                y += line_height;
            };

        line("NSU Market", true);
        line("Чек № " + std::to_string(receipt.getId()) + "   " + receipt.getDate(), false);
        line("Учебный документ. Не является фискальным чеком.", false);

        y += 12;

        for (const CartItem& item : receipt.getItems())
        {
            const Product& product = item.getProduct();

            line(product.getName(), false);
            line("    " + std::to_string(item.getQuantity()) + " × " + money(product.getPrice()) + " = " + money(product.getPrice() * item.getQuantity()), false);
        }

        const Quote& quote = receipt.getQuote();

        y += 12;
        line("Без скидок: " + money(quote.subtotal), false);
        line("Количественная скидка: " + money(quote.quantityDiscount), false);
        line("Промокод: " + money(quote.promoDiscount) + (quote.promoCode.empty() ? "" : " (" + quote.promoCode + ")"), false);
        line("Дисконтная карта: " + money(quote.loyaltyDiscount), false);
        line("Итого: " + money(quote.total), true);
        line(std::string("Способ оплаты: ") + (receipt.getPayment().method == "Card" ? "карта" : "QR"), false);
        line("Оплачено: " + money(receipt.getPayment().paid), false);
        line("Спасибо за покупку!", false);

        if (!painter.end())
            throw std::runtime_error("Cannot finish PDF");
    }

    buffer.close();

    if (!bytes.startsWith("%PDF-"))
        throw std::runtime_error("Invalid PDF output");

    return std::vector<unsigned char>(bytes.begin(), bytes.end());
}
