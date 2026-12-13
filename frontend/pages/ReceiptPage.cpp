#include "ReceiptPage.h"
#include <Wt/WAnchor.h>
#include <Wt/WMemoryResource.h>
#include "../utils/Ui.h"

ReceiptPage::ReceiptPage()
{
    addStyleClass("shop-screen");

    Ui::header(this, "05. Электронный чек");
    Wt::WContainerWidget* body = Ui::box(this, "receipt-page");
    Ui::text(body, "Электронный чек", "page-title");
    paper = Ui::box(body, "receipt-paper");

    Wt::WContainerWidget* actions = Ui::box(body, "receipt-actions");
    Wt::WPushButton* back = Ui::button(actions, "Назад", "secondary-button");

    download = actions->addNew<Wt::WAnchor>();

    download->setText(Ui::utf8("Скачать PDF"));
    download->addStyleClass("secondary-button");
    download->hide();

    Wt::WPushButton* finish = Ui::button(actions, "Завершить покупку");
    back->clicked().connect([this]() { back_requested.emit(); });
    finish->clicked().connect([this]() { finish_requested.emit(); });
}

void ReceiptPage::showReceipt(const Receipt& receipt, const std::shared_ptr<Wt::WMemoryResource>& pdf)
{
    paper->clear();
    Wt::WContainerWidget* brand = Ui::box(paper, "receipt-brand");
    Ui::image(brand, Ui::logo(), "NSU Market", "receipt-logo");
    Ui::text(brand, "NSU Market", "section-title");

    Wt::WContainerWidget* meta = Ui::box(paper, "receipt-meta");
    Ui::text(meta, "Чек № " + std::to_string(receipt.getId()), "", false);
    Ui::text(meta, receipt.getDate(), "", false);

    for (const CartItem& item : receipt.getItems())
    {
        const Product& product = item.getProduct();
        Wt::WContainerWidget* line = Ui::box(paper, "receipt-line");
        Wt::WContainerWidget* name = Ui::box(line, "receipt-line-name");
        Ui::text(name, product.getName());
        Ui::text(name, std::to_string(item.getQuantity()) + " × " + Ui::money(product.getPrice()), "text-secondary");
        Ui::text(line, Ui::money(product.getPrice() * item.getQuantity()), "price", false);
    }

    Ui::box(paper, "receipt-divider");
    Ui::quoteDetails(paper, receipt.getQuote());

    if (!receipt.getQuote().promoCode.empty())
        Ui::text(paper, "Промокод: " + receipt.getQuote().promoCode, "section-caption");
    Ui::text(paper, std::string("Оплата: ") + (receipt.getPayment().method == "Card" ? "банковская карта" : "QR-код"), "section-caption");

    Ui::text(paper, "Учебный чек. Не является фискальным документом.", "receipt-disclaimer");

    download->setLink(pdf ? Wt::WLink(pdf) : Wt::WLink());
    download->setHidden(!pdf);
}

void ReceiptPage::clearReceipt()
{
    paper->clear();
    download->setLink(Wt::WLink());
    download->hide();
}

Wt::Signal<>& ReceiptPage::backRequested() { return back_requested; }

Wt::Signal<>& ReceiptPage::finishRequested() { return finish_requested; }
