#include "OrderPage.h"
#include <exception>
#include <Wt/WLineEdit.h>
#include <Wt/WCheckBox.h>
#include "../utils/Ui.h"

OrderPage::OrderPage(BackendSession& backend) : backend(backend)
{
    addStyleClass("shop-screen");

    Ui::header(this, "02. Оформление покупки");

    Wt::WContainerWidget* body = Ui::box(this, "page-body");
    Wt::WContainerWidget* heading = Ui::box(body, "order-heading");
    Ui::text(heading, "Проверьте свои покупки", "page-title");
    Ui::text(heading, "Примените скидки перед оплатой", "section-caption");

    error = Ui::text(body, "", "page-error");
    error->hide();

    Wt::WContainerWidget* layout = Ui::box(body, "order-layout");
    Wt::WContainerWidget* left = Ui::box(layout, "order-items surface");

    Wt::WContainerWidget* items_header = Ui::box(left, "order-items-header");

    Ui::text(items_header, "Ваши товары", "section-title");

    Wt::WPushButton* back = Ui::button(items_header, "Вернуться к товарам", "secondary-button order-back");
    items = Ui::box(left, "order-product-list");

    Ui::text(left, "Чтобы изменить количество, вернитесь к каталогу.", "order-note");
    Wt::WContainerWidget* side = Ui::box(layout, "order-side");
    Wt::WContainerWidget* discounts = Ui::box(side, "order-discounts surface");
    Ui::text(discounts, "Ваши скидки", "section-title");
    Wt::WContainerWidget* promo_row = Ui::box(discounts, "promo-row");

    promo = promo_row->addNew<Wt::WLineEdit>();
    promo->addStyleClass("field");
    promo->setPlaceholderText(Ui::utf8("Введите промокод"));

    apply = Ui::button(promo_row, "Применить");
    remove = Ui::button(discounts, "Убрать промокод", "secondary-button promo-remove");
    promo_status = Ui::text(discounts, "", "promo-status");
    loyalty = discounts->addNew<Wt::WCheckBox>(Ui::utf8("Дисконтная карта −5%"));
    loyalty->addStyleClass("loyalty-option");

    Ui::text(discounts, "Максимальная общая скидка - 25%. Промокод и количественная скидка несовместимы.", "discount-note");
    Wt::WContainerWidget* total_panel = Ui::box(side, "order-totals surface");
    Ui::text(total_panel, "Итог покупки", "section-title");
    totals = Ui::box(total_panel, "order-totals-content");
    pay = Ui::button(total_panel, "Перейти к оплате");
    pay->setDisabled(true);

    back->clicked().connect([this](){back_requested.emit();});

    apply->clicked().connect([this](){perform([this](){this->backend.applyPromoCode(promo->text().toUTF8());});});
    promo->enterPressed().connect([this](){perform([this](){this->backend.applyPromoCode(promo->text().toUTF8());});});
    remove->clicked().connect([this](){perform([this](){this->backend.removePromoCode();});});
    loyalty->changed().connect([this](){perform([this](){this->backend.setLoyaltyCard(loyalty->isChecked());});});
    pay->clicked().connect([this](){payment_requested.emit();});
}

void OrderPage::refresh()
{
    CartSnapshot snapshot = backend.getCart();
    displayed_quote = snapshot.quote;
    items->clear();
    totals->clear();

    for (const CartItem& item : snapshot.items)
    {
        const Product& product = item.getProduct();
        Wt::WContainerWidget* row = Ui::box(items, "order-product-row");
        Wt::WContainerWidget* detail = Ui::box(row, "order-product");
        Ui::image(detail, Ui::productImage(product.getId()), product.getName(), "order-image");
        Wt::WContainerWidget* name = Ui::box(detail, "order-product-detail");
        Ui::text(name, product.getName(), "order-product-name");
        Ui::text(name, Ui::money(product.getPrice()) + " × " + std::to_string(item.getQuantity()), "text-secondary");
        Ui::text(row, Ui::money(product.getPrice() * item.getQuantity()), "price", false);
    }

    if (snapshot.items.empty())
        Ui::text(items, "Корзина пуста", "empty-state");

    bool quantity_applies = snapshot.quantity_discount_applies;

    promo->setText(Ui::utf8(displayed_quote.promoCode));
    promo->setDisabled(quantity_applies || snapshot.items.empty());
    apply->setDisabled(quantity_applies || snapshot.items.empty());
    remove->setDisabled(displayed_quote.promoCode.empty());
    loyalty->setChecked(displayed_quote.loyaltyCardActive);

    Ui::message(promo_status, quantity_applies ? "Действует количественная скидка: промокод недоступен." : (displayed_quote.promoCode.empty() ? "" : "Промокод применён: " + displayed_quote.promoCode));

    Ui::quoteDetails(totals, displayed_quote);
    pay->setDisabled(snapshot.items.empty());
    setError("");
}

void OrderPage::perform(const std::function<void()>& action)
{
    try
    {
        action();
        refresh();
    }

    catch (const std::exception& e)
    {
        std::string message = e.what();
        try { refresh(); } catch (...) { pay->setDisabled(true); }
        setError("Не удалось применить изменение: " + message);
    }
}

void OrderPage::setError(const std::string& message) {Ui::message(error, message);}
Quote OrderPage::displayedQuote() const {return displayed_quote;}

Wt::Signal<>& OrderPage::backRequested() {return back_requested;}
Wt::Signal<>& OrderPage::paymentRequested() {return payment_requested;}
