#include "ProductCard.h"
#include "../utils/Ui.h"

ProductCard::ProductCard(const CatalogItem& item)
{
    addStyleClass("product-card surface");

    const Product& product = item.product;
    int id = product.getId();

    Ui::image(this, Ui::productImage(id), product.getName(), "product-image");
    Ui::text(this, product.getCategory(), "product-category");
    Ui::text(this, product.getName(), "product-name");
    Wt::WContainerWidget* bottom = Ui::box(this, "product-bottom");
    Ui::text(bottom, Ui::money(product.getPrice()), "price", false);
    Wt::WPushButton* add = Ui::button(bottom, "+", "primary-button product-add");

    add->setToolTip(Ui::utf8("Добавить " + product.getName()));
    add->setDisabled(item.stock <= 0);

    Ui::text(this, item.stock > 0 ? "В наличии: " + std::to_string(item.stock) + " шт." : "Нет в наличии", "product-stock");
    add->clicked().connect([this, id]() { add_requested.emit(id); });
}

Wt::Signal<int>& ProductCard::addRequested() { return add_requested; }
