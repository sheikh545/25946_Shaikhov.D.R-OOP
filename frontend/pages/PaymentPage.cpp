#include "PaymentPage.h"
#include "../utils/Ui.h"

PaymentPage::PaymentPage()
{
    addStyleClass("shop-screen");

    Ui::header(this, "03. Оплата");
    Wt::WContainerWidget* body = Ui::box(this, "payment-page");
    Wt::WContainerWidget* heading = Ui::box(body, "payment-heading");

    Ui::text(heading, "Выберите способ оплаты", "page-title");
    Ui::text(heading, "Сумма к оплате", "section-caption");

    amount = Ui::text(body, "", "payment-amount price");
    methods = Ui::box(body, "payment-options");

    Wt::WPushButton* card = Ui::button(methods, "Банковской картой", "payment-method surface payment-card");
    Wt::WPushButton* qr = Ui::button(methods, "QR-кодом", "payment-method surface payment-qr");

    card->setIcon(Wt::WLink("images/card.svg"));
    qr->setIcon(Wt::WLink("images/qr-icon.svg"));

    card->clicked().connect([this]() {selectMethod(true); });
    qr->clicked().connect([this]() {selectMethod(false); });

    confirmation = Ui::box(body, "payment-confirmation surface");
    instruction = Ui::text(confirmation, "", "section-title");
    Ui::text(confirmation, "Учебная имитация: деньги не списываются.", "section-caption");

    Wt::WContainerWidget* actions = Ui::box(confirmation, "button-row");

    confirm_button = Ui::button(actions, "Подтвердить оплату");
    decline_button = Ui::button(actions, "Имитировать отказ", "secondary-button");
    cancel_button = Ui::button(confirmation, "Выбрать другой способ", "secondary-button");

    confirm_button->clicked().connect([this]() { payment_requested.emit(card_selected, true); });
    decline_button->clicked().connect([this]() { payment_requested.emit(card_selected, false); });
    cancel_button->clicked().connect([this]() { resetMethod(); });
    error = Ui::text(body, "", "page-error");
    error->hide();

    Ui::text(body, "Демонстрационный режим - Без реальных банковских операций", "payment-notice");
    back_button = Ui::button(body, "Вернуться к оформлению", "secondary-button payment-back");
    back_button->clicked().connect([this]() { back_requested.emit(); });

    resetMethod();
}

void PaymentPage::selectMethod(bool card)
{
    card_selected = card;
    instruction->setText(Ui::utf8(card ? "Приложите карту (имитация)" : "Оплата по QR (имитация)"));
    setError("");
    methods->hide();
    confirmation->show();
}

void PaymentPage::resetMethod()
{
    methods->show();
    confirmation->hide();
    setError("");
}

void PaymentPage::showQuote(const Quote& quote)
{
    amount->setText(Ui::utf8(Ui::money(quote.total)));
    setBusy(false);
    resetMethod();
}

void PaymentPage::setError(const std::string& message) {Ui::message(error, message);}

void PaymentPage::setBusy(bool busy)
{
    confirm_button->setDisabled(busy);
    decline_button->setDisabled(busy);
    cancel_button->setDisabled(busy);
    back_button->setDisabled(busy);
}

Wt::Signal<>& PaymentPage::backRequested() {return back_requested; }
Wt::Signal<bool, bool>& PaymentPage::paymentRequested() { return payment_requested;}
