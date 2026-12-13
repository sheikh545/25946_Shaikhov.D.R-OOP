#include "SuccessPage.h"
#include <Wt/WAnchor.h>
#include <Wt/WMemoryResource.h>
#include "../utils/Ui.h"

SuccessPage::SuccessPage()
{
    addStyleClass("shop-screen");

    Ui::header(this, "04. Покупка завершена");
    Wt::WContainerWidget* body = Ui::box(this, "success-page");

    Ui::text(body, "✓", "success-mark");
    Ui::text(body, "Спасибо за покупку!", "success-heading");
    Ui::text(body, "Оплата успешно выполнена", "success-description");

    amount = Ui::text(body, "", "success-amount price");
    receipt_number = Ui::text(body, "", "receipt-number");
    Wt::WContainerWidget* actions = Ui::box(body, "success-actions");
    view_button = Ui::button(actions, "Показать чек", "secondary-button");

    download = actions->addNew<Wt::WAnchor>();
    download->setText(Ui::utf8("Скачать PDF"));
    download->addStyleClass("secondary-button");

    Wt::WPushButton* finish = Ui::button(body, "Завершить покупку", "primary-button success-finish");
    error = Ui::text(body, "", "page-error");

    error->hide();
    Ui::text(body, "Учебный чек - Не является фискальным документом", "success-note");

    view_button->clicked().connect([this]() { receipt_requested.emit(); });
    finish->clicked().connect([this]() { finish_requested.emit(); });

    clearReceipt();
}

void SuccessPage::showReceipt(const Receipt& receipt, const std::shared_ptr<Wt::WMemoryResource>& pdf)
{
    amount->setText(Ui::utf8(Ui::money(receipt.getQuote().total)));
    receipt_number->setText(Ui::utf8("Ваш чек № " + std::to_string(receipt.getId())));

    view_button->setDisabled(false);
    download->setLink(pdf ? Wt::WLink(pdf) : Wt::WLink());
    download->setHidden(!pdf);

    setError("");
}
void SuccessPage::clearReceipt()
{
    amount->setText("");
    receipt_number->setText("");
    view_button->setDisabled(true);
    download->setLink(Wt::WLink());
    download->hide();
    setError("");
}

void SuccessPage::setError(const std::string& message) { Ui::message(error, message); }

Wt::Signal<>& SuccessPage::receiptRequested() { return receipt_requested; }

Wt::Signal<>& SuccessPage::finishRequested() { return finish_requested; }
