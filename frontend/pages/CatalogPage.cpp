#include "CatalogPage.h"
#include <algorithm>
#include <exception>
#include <Wt/WLineEdit.h>
#include "../components/ProductCard.h"
#include "../components/CartPanel.h"
#include "../utils/Ui.h"

namespace
{
    /// \brief Catalog categories, starting with the empty filter for all products.
    const std::vector<std::string> category_names = { "", "Молочные продукты", "Хлеб и выпечка", "Овощи и фрукты", "Напитки", "Бакалея", "Сладости и снеки" };
    /// \brief Maximum number of products per page.
    constexpr std::size_t page_size = 6;
}

CatalogPage::CatalogPage(BackendSession& backend) : backend(backend)
{
    addStyleClass("shop-screen");

    Ui::header(this, "01. Выбор товаров");

    Wt::WContainerWidget* body = Ui::box(this, "page-body");
    Wt::WContainerWidget* layout = Ui::box(body, "catalog-layout");
    Wt::WContainerWidget* left = Ui::box(layout, "catalog-main");
    Wt::WContainerWidget* heading = Ui::box(left, "catalog-heading");

    Ui::text(heading, "Выберите товары", "page-title");

    Wt::WContainerWidget* search_row = Ui::box(left, "catalog-search");
    search = search_row->addNew<Wt::WLineEdit>();
    search->addStyleClass("field");
    search->setPlaceholderText(Ui::utf8("Название или штрихкод"));

    Wt::WPushButton* find = Ui::button(search_row, "Найти", "secondary-button barcode-button");
    Wt::WPushButton* barcode = Ui::button(search_row, "Добавить по коду", "primary-button barcode-button");

    find->clicked().connect([this]() { page_index = 0; perform([this]() { loadProducts(); }); });
    search->enterPressed().connect([this]() { page_index = 0; perform([this]() { loadProducts(); }); });

    barcode->clicked().connect([this]() {perform([this]() {this->backend.addBarcode(search->text().toUTF8());});});

    Wt::WContainerWidget* category_list = Ui::box(left, "category-list");

    for (std::size_t i = 0; i < category_names.size(); ++i)
    {
        Wt::WPushButton* button = Ui::button(category_list, i == 0 ? "Все товары" : category_names[i], "category-button");
        categories.push_back(button);
        button->clicked().connect([this, i]() { chooseCategory(i); });
    }

    categories.front()->addStyleClass("is-active");
    error = Ui::text(left, "", "page-error");
    error->hide();
    grid = Ui::box(left, "product-grid");
    pagination = Ui::box(left, "catalog-pagination");

    cart = layout->addNew<CartPanel>();

    cart->quantityRequested().connect([this](int id, int quantity) {perform([this, id, quantity](){this->backend.changeQuantity(id, quantity);});});
    cart->removeRequested().connect([this](int id){perform([this, id](){this->backend.removeProduct(id);});});
    cart->clearRequested().connect([this](){perform([this](){this->backend.clearCart();});});
    cart->orderRequested().connect([this](){order_requested.emit();}); 
}

void CatalogPage::perform(const std::function<void()>& action)
{
    try
    {
        action();
        updateCart();
        Ui::message(error, "");
    }

    catch (const std::exception& e)
    {
        Ui::message(error, std::string("Не удалось выполнить действие: ") + e.what());
    }
}

void CatalogPage::chooseCategory(std::size_t index)
{
    category = category_names.at(index);

    for (std::size_t i = 0; i < categories.size(); ++i)
    {
        if (i == index)
            categories[i]->addStyleClass("is-active");
        else
            categories[i]->removeStyleClass("is-active");
    }

    page_index = 0;
    perform([this]() { loadProducts(); });
}

void CatalogPage::loadProducts()
{
    products = backend.searchProducts(search->text().toUTF8(), category);
    renderProducts();
}

void CatalogPage::renderProducts()
{
    grid->clear();
    pagination->clear();
    std::size_t pages = (products.size() + page_size - 1) / page_size;

    if (pages == 0)
    {
        page_index = 0;
        Ui::text(grid, "Товары не найдены", "empty-state");
        return;
    }

    page_index = std::min(page_index, pages - 1);
    std::size_t end = std::min(products.size(), (page_index + 1) * page_size);

    for (std::size_t i = page_index * page_size; i < end; ++i)
    {
        ProductCard* card = grid->addNew<ProductCard>(products[i]);
        card->addRequested().connect([this](int id) { perform([this, id]() { backend.addProduct(id); }); });
    }

    Wt::WContainerWidget* controls = Ui::box(pagination, "pagination-pages");

    for (std::size_t i = 0; i < pages; ++i)
    {
        Wt::WPushButton* button = Ui::button(controls, std::to_string(i + 1), i == page_index ? "page-number is-active" : "page-number");
        button->clicked().connect([this, i]() { page_index = i; renderProducts(); });
    }
}

void CatalogPage::updateCart() { cart->refresh(backend.getCart()); }

void CatalogPage::refresh(bool reset_filters)
{
    if (reset_filters)
    {
        search->setText("");
        category.clear();
        page_index = 0;
        for (Wt::WPushButton* button : categories)
            button->removeStyleClass("is-active");
        categories.front()->addStyleClass("is-active");
    }

    loadProducts();
    updateCart();

    Ui::message(error, "");
}

void CatalogPage::setError(const std::string& message) { Ui::message(error, message); }

Wt::Signal<>& CatalogPage::backRequested() { return back_requested; }
Wt::Signal<>& CatalogPage::orderRequested() { return order_requested; }
