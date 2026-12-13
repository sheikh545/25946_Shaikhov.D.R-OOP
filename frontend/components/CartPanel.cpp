#include "CartPanel.h"
#include <limits>
#include "../utils/Ui.h"

CartPanel::CartPanel()
{
    addStyleClass("cart-panel surface");
    Wt::WContainerWidget* header = Ui::box(this, "cart-header");

    Ui::text(header, "Ваши покупки", "section-title");
    clear_button = Ui::button(header, "Очистить", "cart-remove");

    clear_button->clicked().connect([this]() { clear_requested.emit(); });
    list = Ui::box(this, "cart-list");

    Wt::WContainerWidget* summary = Ui::box(this, "cart-summary");
    totals = Ui::box(summary, "cart-totals");

    next = Ui::button(summary, "К оформлению");
    next->clicked().connect([this]() { order_requested.emit(); });
    next->setDisabled(true);
}

void CartPanel::refresh(const CartSnapshot& snapshot)
{
    list->clear();
    totals->clear();
    long long units = 0;

    for (const CartItem& item : snapshot.items)
    {
        const Product& product = item.getProduct();
        int id = product.getId();
        int quantity = item.getQuantity();
        units += quantity;

        Wt::WContainerWidget* row = Ui::box(list, "cart-item");
        Ui::image(row, Ui::productImage(id), product.getName(), "cart-image");
        Wt::WContainerWidget* detail = Ui::box(row, "cart-detail");
        Ui::text(detail, product.getName(), "cart-name");
        Ui::text(detail, Ui::money(product.getPrice()) + " / шт.", "cart-unit");
        Wt::WContainerWidget* bottom = Ui::box(detail, "cart-item-bottom");
        Wt::WContainerWidget* control = Ui::box(bottom, "quantity-control");
        Wt::WPushButton* minus = Ui::button(control, "−", "quantity-button");
        Ui::text(control, std::to_string(quantity), "", false);
        Wt::WPushButton* plus = Ui::button(control, "+", "quantity-button");

        plus->setDisabled(quantity == std::numeric_limits<int>::max());
        minus->clicked().connect([this, id, quantity]()

        {
            if (quantity == 1)
                remove_requested.emit(id);
            else
                quantity_requested.emit(id, quantity - 1);
        });

        plus->clicked().connect([this, id, quantity]()
        {
            if (quantity < std::numeric_limits<int>::max())
                quantity_requested.emit(id, quantity + 1);
        });

        Ui::text(bottom, Ui::money(product.getPrice() * quantity), "price", false);
        Wt::WPushButton* remove = Ui::button(detail, "Удалить", "cart-remove");

        remove->clicked().connect([this, id]() { remove_requested.emit(id); });
    }

    if (snapshot.items.empty())
        Ui::text(list, "Корзина пока пуста. Добавьте товары из каталога.", "empty-state");

    Ui::text(totals, std::to_string(units) + " ед. товара", "text-secondary");
    Ui::amount(totals, "Без скидок", snapshot.quote.subtotal);
    Ui::amount(totals, "Скидки", snapshot.quote.totalDiscount, true);
    Ui::total(totals, snapshot.quote);

    next->setDisabled(snapshot.items.empty());
    clear_button->setDisabled(snapshot.items.empty());
}

Wt::Signal<int, int>& CartPanel::quantityRequested() { return quantity_requested; }
Wt::Signal<int>& CartPanel::removeRequested() { return remove_requested; }
Wt::Signal<>& CartPanel::clearRequested() { return clear_requested; }
Wt::Signal<>& CartPanel::orderRequested() { return order_requested; }
