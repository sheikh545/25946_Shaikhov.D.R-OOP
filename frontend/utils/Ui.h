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

namespace Ui
{
    inline Wt::WString utf8(const std::string& value) { return Wt::WString::fromUTF8(value); }

    inline std::string money(long long kopecks)
    {

        std::string fraction = std::to_string(kopecks % 100);

        if (fraction.size() == 1)
            fraction = "0" + fraction;

        return std::to_string(kopecks / 100) + "," + fraction + " ₽";
    }

    inline Wt::WContainerWidget* box(Wt::WContainerWidget* parent, const std::string& style)
    {
        Wt::WContainerWidget* result = parent->addNew<Wt::WContainerWidget>();
        result->addStyleClass(style);

        return result;
    }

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

    inline Wt::WPushButton* button(Wt::WContainerWidget* parent, const std::string& label, const std::string& style = "primary-button")
    {
        Wt::WPushButton* result = parent->addNew<Wt::WPushButton>(utf8(label));
        result->addStyleClass(style);

        return result;
    }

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

    inline std::string logo() {return asset("images/logo", "images/nsu-market-placeholder.svg");}
    inline std::string productImage(int id) { return asset("images/products/" + std::to_string(id), "images/products/placeholder.svg"); }

    inline Wt::WImage* image(Wt::WContainerWidget* parent, const std::string& path, const std::string& alt, const std::string& style)
    {
        Wt::WImage* result = parent->addNew<Wt::WImage>(Wt::WLink(path));

        result->setAlternateText(utf8(alt));
        result->addStyleClass(style);

        return result;
    }

    inline void header(Wt::WContainerWidget* parent, const std::string& stage)
    {
        Wt::WContainerWidget* top = box(parent, "app-header");
        Wt::WContainerWidget* brand = box(top, "header-brand");

        image(brand, logo(), "NSU Market", "header-logo");

        text(brand, "NSU MARKET", "brand-label", false);
        text(top, stage, "header-stage");
        text(top, "Касса № 1", "header-meta");
    }

    inline void amount(Wt::WContainerWidget* parent, const std::string& name, long long value, bool discount = false)
    {
        Wt::WContainerWidget* row = box(parent, discount ? "amount-row discount" : "amount-row");

        text(row, name, "", false);
        text(row, (discount && value != 0 ? "−" : "") + money(value), "price", false);
    }

    inline void total(Wt::WContainerWidget* parent, const Quote& quote)
    {
        Wt::WContainerWidget* row = box(parent, "total-row");

        text(row, "Итого к оплате", "", false);
        text(row, money(quote.total), "price", false);
    }

    inline void quoteDetails(Wt::WContainerWidget* parent, const Quote& quote)
    {
        amount(parent, "Без скидок", quote.subtotal);
        amount(parent, "За количество", quote.quantityDiscount, true);
        amount(parent, "Промокод", quote.promoDiscount, true);
        amount(parent, "Дисконтная карта", quote.loyaltyDiscount, true);

        total(parent, quote);
    }

    inline void message(Wt::WText* target, const std::string& value)
    {
        target->setText(utf8(value));
        target->setHidden(value.empty());
    }
}
