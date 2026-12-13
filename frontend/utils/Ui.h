#pragma once
#include <string>
#include <initializer_list>
#include <filesystem>
#include <system_error>
#include <Wt/WContainerWidget.h>
#include <Wt/WText.h>
#include <Wt/WPushButton.h>
#include <Wt/WImage.h>
#include <Wt/WLink.h>
#include <Wt/WString.h>
#include "Quote.h"

/*!
 * \brief Contains common UI helpers.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Provides widget creation, text formatting and purchase summary functions.
 */
namespace Ui
{
    /// \brief Converts a UTF-8 string to Wt text.
    /// \param value UTF-8 string.
    /// \return Converted Wt string.
    inline Wt::WString utf8(const std::string& value) { return Wt::WString::fromUTF8(value); }

    /// \brief Formats a nonnegative amount as rubles and kopecks.
    /// \param kopecks Amount in kopecks.
    /// \return Formatted amount with a ruble sign.
    inline std::string money(long long kopecks)
    {

        std::string fraction = std::to_string(kopecks % 100);

        if (fraction.size() == 1)
            fraction = "0" + fraction;

        return std::to_string(kopecks / 100) + "," + fraction + " ₽";
    }

    /// \brief Creates a styled container.
    /// \param parent Parent widget.
    /// \param style CSS class.
    /// \return Pointer to the new container owned by the parent.
    inline Wt::WContainerWidget* box(Wt::WContainerWidget* parent, const std::string& style)
    {
        Wt::WContainerWidget* result = parent->addNew<Wt::WContainerWidget>();
        result->addStyleClass(style);

        return result;
    }

    /// \brief Creates a plain text widget.
    /// \param parent Parent widget.
    /// \param value UTF-8 text.
    /// \param style Optional CSS class.
    /// \param block True for block text, false for inline text.
    /// \return Pointer to the new text widget owned by the parent.
    inline Wt::WText* text(Wt::WContainerWidget* parent, const std::string& value, const std::string& style = "", bool block = true)
    {
        Wt::WText* result = parent->addNew<Wt::WText>();

        result->setTextFormat(Wt::TextFormat::Plain);
        result->setText(utf8(value));

        if (!style.empty())
            result->addStyleClass(style);

        result->setInline(!block);

        return result;
    }

    /// \brief Creates a styled button.
    /// \param parent Parent widget.
    /// \param label Button text.
    /// \param style CSS class.
    /// \return Pointer to the new button owned by the parent.
    inline Wt::WPushButton* button(Wt::WContainerWidget* parent, const std::string& label, const std::string& style = "primary-button")
    {
        Wt::WPushButton* result = parent->addNew<Wt::WPushButton>(utf8(label));
        result->addStyleClass(style);

        return result;
    }

    /// \brief Finds an image asset in the www directory.
    /// \param base Relative path without a file extension.
    /// \param fallback Path to use if no matching file exists.
    /// \return Relative asset path or fallback.
    inline std::string asset(const std::string& base, const std::string& fallback)
    {
        for (const char* ext : { ".svg", ".png", ".jpg", ".jpeg", ".webp" })
        {
            std::string relative = base + ext;
            std::error_code error;

            if (std::filesystem::is_regular_file("www/" + relative, error))
                return relative;
        }
        return fallback;
    }

    /// \brief Finds the store logo.
    /// \return Logo path or placeholder path.
    inline std::string logo() { return asset("images/logo", "images/nsu-market-placeholder.svg"); }
    /// \brief Finds the image for a product.
    /// \param id Product ID.
    /// \return Product image path or placeholder path.
    inline std::string productImage(int id) { return asset("images/products/" + std::to_string(id), "images/products/placeholder.svg"); }

    /// \brief Creates a styled image widget.
    /// \param parent Parent widget.
    /// \param path Image path.
    /// \param alt Alternate text.
    /// \param style CSS class.
    /// \return Pointer to the new image owned by the parent.
    inline Wt::WImage* image(Wt::WContainerWidget* parent, const std::string& path, const std::string& alt, const std::string& style)
    {
        Wt::WImage* result = parent->addNew<Wt::WImage>(Wt::WLink(path));

        result->setAlternateText(utf8(alt));
        result->addStyleClass(style);

        return result;
    }

    /// \brief Creates the common page header.
    /// \param parent Parent widget.
    /// \param stage Text describing the current checkout stage.
    inline void header(Wt::WContainerWidget* parent, const std::string& stage)
    {
        Wt::WContainerWidget* top = box(parent, "app-header");
        Wt::WContainerWidget* brand = box(top, "header-brand");

        image(brand, logo(), "NSU Market", "header-logo");

        text(brand, "NSU MARKET", "brand-label", false);
        text(top, stage, "header-stage");
        text(top, "Касса № 1", "header-meta");
    }

    /// \brief Adds an amount row to a purchase summary.
    /// \param parent Parent widget.
    /// \param name Row label.
    /// \param value Nonnegative amount in kopecks.
    /// \param discount True to style the row as a discount and show a minus sign for a nonzero amount.
    inline void amount(Wt::WContainerWidget* parent, const std::string& name, long long value, bool discount = false)
    {
        Wt::WContainerWidget* row = box(parent, discount ? "amount-row discount" : "amount-row");

        text(row, name, "", false);
        text(row, (discount && value != 0 ? "−" : "") + money(value), "price", false);
    }

    /// \brief Adds the final purchase total row.
    /// \param parent Parent widget.
    /// \param quote Purchase quote.
    inline void total(Wt::WContainerWidget* parent, const Quote& quote)
    {
        Wt::WContainerWidget* row = box(parent, "total-row");

        text(row, "Итого к оплате", "", false);
        text(row, money(quote.total), "price", false);
    }

    /// \brief Displays the subtotal, discounts and final total.
    /// \param parent Parent widget.
    /// \param quote Purchase quote.
    inline void quoteDetails(Wt::WContainerWidget* parent, const Quote& quote)
    {
        amount(parent, "Без скидок", quote.subtotal);
        amount(parent, "За количество", quote.quantityDiscount, true);
        amount(parent, "Промокод", quote.promoDiscount, true);
        amount(parent, "Дисконтная карта", quote.loyaltyDiscount, true);

        total(parent, quote);
    }

    /// \brief Updates a message and hides it if empty.
    /// \param target Text widget.
    /// \param value Message text.
    inline void message(Wt::WText* target, const std::string& value)
    {
        target->setText(utf8(value));
        target->setHidden(value.empty());
    }
}
