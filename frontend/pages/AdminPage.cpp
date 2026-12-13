#include "AdminPage.h"
#include <exception>
#include <stdexcept>
#include <algorithm>
#include <QString>
#include <Wt/WLineEdit.h>
#include <Wt/WComboBox.h>
#include <Wt/WAnchor.h>
#include "../utils/Ui.h"

namespace
{
    /// \brief Checks for a nonempty string of ASCII digits.
    /// \param value Input string.
    /// \return True if all characters are digits.
    bool digitsOnly(const std::string& value)
    {
        return !value.empty() && value.find_first_not_of("0123456789") == std::string::npos;
    }

    /// \brief Reads a nonnegative integer from a string.
    /// \param value Input string.
    /// \param positive True to reject zero.
    /// \return Parsed integer.
    /// \throw std::runtime_error If the input is invalid or out of range.
    int parseInteger(const std::string& value, bool positive)
    {
        if (!digitsOnly(value))
            throw std::runtime_error("Введите целое неотрицательное число.");

        int result;

        try
        {
            result = std::stoi(value);
        }

        catch (const std::out_of_range&)
        {
            throw std::runtime_error("Слишком большое целое число.");
        }

        if (positive && result == 0)
            throw std::runtime_error("ID должен быть больше нуля.");

        return result;
    }


    /// \brief Converts a positive price in rubles to kopecks.
    /// \param value Price with an optional decimal point or comma and up to two decimal digits.
    /// \return Price in kopecks.
    /// \throw std::runtime_error If the price is invalid or too large.
    long long parsePrice(std::string value)
    {
        std::replace(value.begin(), value.end(), ',', '.');
        std::size_t separator = value.find('.');
        std::string rubles = value.substr(0, separator);
        std::string kopecks = separator == std::string::npos ? "00" : value.substr(separator + 1);

        if (!digitsOnly(rubles) || !digitsOnly(kopecks) || kopecks.size() > 2)
            throw std::runtime_error("Введите цену в рублях, например 89,99 (не более двух знаков после запятой).");

        if (kopecks.size() == 1)
            kopecks += '0';

        long long price;

        try
        {
            price = std::stoll(rubles + kopecks);
        }

        catch (const std::out_of_range&)
        {
            throw std::runtime_error("Слишком большая цена.");
        }

        if (price <= 0)
            throw std::runtime_error("Цена должна быть больше нуля.");

        return price;
    }

    /// \brief Formats a price for the admin input field.
    /// \param price Price in kopecks.
    /// \return Price in rubles with a decimal comma.
    std::string priceText(long long price)
    {
        std::string fraction = std::to_string(price % 100);

        if (fraction.size() == 1)
            fraction = "0" + fraction;

        return std::to_string(price / 100) + "," + fraction;
    }

    /// \brief Reads text from an input field and removes surrounding whitespace.
    /// \param field Input widget.
    /// \return Trimmed UTF-8 text.
    std::string trimmed(Wt::WLineEdit* field)
    {
        return QString::fromStdString(field->text().toUTF8()).trimmed().toStdString();
    }

    /// \brief Creates a labeled form cell.
    /// \param form Parent form container.
    /// \param label Field label.
    /// \return New form cell.
    Wt::WContainerWidget* formField(Wt::WContainerWidget* form, const std::string& label)
    {
        Wt::WContainerWidget* cell = Ui::box(form, "admin-form-field");
        Ui::text(cell, label, "text-secondary");
        return cell;
    }

    /// \brief Creates a labeled input field.
    /// \param form Parent form container.
    /// \param label Field label.
    /// \param placeholder Placeholder text.
    /// \return New input field.
    Wt::WLineEdit* addField(Wt::WContainerWidget* form, const std::string& label, const std::string& placeholder)
    {
        Wt::WLineEdit* field = formField(form, label)->addNew<Wt::WLineEdit>();
        field->addStyleClass("field");
        field->setPlaceholderText(Ui::utf8(placeholder));
        return field;
    }
}

AdminPage::AdminPage(BackendSession& backend_session, const std::string& admin_password) : backend(backend_session), password(admin_password)
{
    addStyleClass("admin-screen admin-locked shop-screen");
    Ui::header(this, "Административная панель");

    Wt::WContainerWidget* body = Ui::box(this, "page-body admin-page");
    Ui::text(body, "Управление ассортиментом", "page-title");
    Ui::text(body, "Локальный учебный режим", "section-caption");

    status = Ui::text(body, "", "page-error");
    status->hide();

    login_panel = Ui::box(body, "admin-login surface");
    password_field = login_panel->addNew<Wt::WLineEdit>();
    password_field->setEchoMode(Wt::EchoMode::Password);
    password_field->setPlaceholderText(Ui::utf8("Пароль администратора"));
    password_field->addStyleClass("field");

    Wt::WPushButton* enter = Ui::button(login_panel, "Войти");
    enter->clicked().connect(this, &AdminPage::login);
    password_field->enterPressed().connect(this, &AdminPage::login);

    if (password.empty())
    {
        password_field->setDisabled(true);
        enter->setDisabled(true);
        setStatus("Администрирование отключено: задайте NSU_MARKET_ADMIN_PASSWORD перед запуском.");
    }

    content = Ui::box(body, "admin-content");
    Wt::WContainerWidget* actions = Ui::box(content, "page-actions");
    Wt::WPushButton* add = Ui::button(actions, "+ Добавить товар");
    Wt::WPushButton* reload = Ui::button(actions, "Обновить", "secondary-button");
    Wt::WPushButton* exit = Ui::button(actions, "Выйти", "secondary-button");

    createAddForm();
    add->clicked().connect([this]()
        {
            if (authenticated)
            {
                add_panel->show();
                setStatus("");
            }
        });

    reload->clicked().connect(this, &AdminPage::refresh);
    exit->clicked().connect(this, &AdminPage::logout);

    list = Ui::box(content, "admin-list surface");
    content->hide();
    Wt::WAnchor* home = body->addNew<Wt::WAnchor>(Wt::WLink("/"), Ui::utf8("Вернуться к кассе"));
    home->addStyleClass("secondary-button admin-home");
}

void AdminPage::setStatus(const std::string& message, bool success)
{
    status->removeStyleClass("page-error");
    status->removeStyleClass("admin-success");
    status->addStyleClass(success ? "admin-success" : "page-error");
    Ui::message(status, message);
}

void AdminPage::login()
{
    if (password.empty() || failed_attempts >= 5)
        return;

    bool accepted = password_field->text().toUTF8() == password;
    password_field->setText("");

    if (!accepted)
    {
        ++failed_attempts;
        setStatus(failed_attempts >= 5 ? "Слишком много попыток в этой сессии." : "Неверный пароль.");
        return;
    }

    authenticated = true;
    failed_attempts = 0;
    removeStyleClass("admin-locked");
    login_panel->hide();
    content->show();
    refresh();
}

void AdminPage::logout()
{
    authenticated = false;
    addStyleClass("admin-locked");
    list->clear();
    add_panel->hide();
    content->hide();
    login_panel->show();
    setStatus("");
}

void AdminPage::createAddForm()
{
    add_panel = Ui::box(content, "admin-add-panel surface");
    Ui::text(add_panel, "Новый товар", "section-title");
    Wt::WContainerWidget* form = Ui::box(add_panel, "admin-form-grid");

    Wt::WLineEdit* id = addField(form, "ID товара", "107");
    Wt::WLineEdit* name = addField(form, "Название", "Йогурт натуральный, 150 г");
    Wt::WComboBox* category = formField(form, "Категория")->addNew<Wt::WComboBox>();
    category->addStyleClass("field");

    for (const char* value : { "Молочные продукты", "Хлеб и выпечка", "Овощи и фрукты", "Напитки", "Бакалея", "Сладости и снеки" })
        category->addItem(Ui::utf8(value));

    category->setCurrentIndex(0);

    Wt::WLineEdit* barcode = addField(form, "Штрихкод", "2000000001074");
    Wt::WLineEdit* price = addField(form, "Цена, ₽", "79,99");
    Wt::WLineEdit* quantity = addField(form, "Начальный остаток, шт.", "30");
    Wt::WContainerWidget* actions = Ui::box(add_panel, "admin-form-actions");
    Wt::WPushButton* cancel = Ui::button(actions, "Отмена", "secondary-button");
    Wt::WPushButton* save = Ui::button(actions, "Добавить товар");

    cancel->clicked().connect([this]() { add_panel->hide(); });
    save->clicked().connect([this, id, name, category, barcode, price, quantity]()
        {
            if (!authenticated)
                return;

            int product_id;

            try
            {
                product_id = parseInteger(trimmed(id), true);
                std::string product_name = trimmed(name);
                std::string product_barcode = trimmed(barcode);
                if (product_name.empty() || product_barcode.empty())
                    throw std::runtime_error("Укажите название и штрихкод товара.");
                long long product_price = parsePrice(trimmed(price));
                int stock = parseInteger(trimmed(quantity), false);
                Product product(product_id, product_name, category->currentText().toUTF8(), product_price, product_barcode);
                backend.addCatalogProduct(product, stock);
            }

            catch (const std::exception& e)
            {
                setStatus(std::string("Не удалось добавить товар: ") + e.what());
                return;
            }

            id->setText("");
            name->setText("");
            barcode->setText("");
            price->setText("");
            quantity->setText("");
            category->setCurrentIndex(0);
            add_panel->hide();

            try
            {
                renderProducts();
                setStatus("Товар добавлен: № " + std::to_string(product_id), true);
            }

            catch (const std::exception& e)
            {
                setStatus(std::string("Товар сохранён, но список не обновился. Нажмите «Обновить»: ") + e.what());
            }
        });
    add_panel->hide();
}

void AdminPage::refresh()
{
    if (!authenticated)
        return;

    try
    {
        renderProducts();
        setStatus("");
    }

    catch (const std::exception& e)
    {
        setStatus(std::string("Ошибка: ") + e.what());
    }
}

void AdminPage::renderProducts()
{
    std::vector<CatalogItem> products = backend.searchProducts();
    list->clear();

    Wt::WContainerWidget* heading = Ui::box(list, "admin-row admin-table-heading");
    Ui::text(heading, "ID");
    Ui::text(heading, "Товар");
    Ui::text(heading, "Цена, ₽");
    Ui::text(heading, "Остаток, шт.");

    for (const CatalogItem& item : products)
    {
        const Product& product = item.product;
        int id = product.getId();

        Wt::WContainerWidget* row = Ui::box(list, "admin-row");
        Ui::text(row, std::to_string(id), "admin-product-id");
        Wt::WContainerWidget* description = Ui::box(row, "admin-product-description");
        Ui::text(description, product.getName(), "admin-product-name");
        Ui::text(description, product.getCategory(), "text-secondary");

        Wt::WContainerWidget* price_cell = Ui::box(row, "admin-editor");
        Ui::text(price_cell, "Цена, ₽", "admin-mobile-label");
        Wt::WLineEdit* price = price_cell->addNew<Wt::WLineEdit>(Ui::utf8(priceText(product.getPrice())));

        price->addStyleClass("field admin-price");
        Wt::WPushButton* save_price = Ui::button(price_cell, "Сохранить цену", "secondary-button admin-save");

        save_price->clicked().connect([this, id, price]()
            {
                if (!authenticated)
                    return;

                try
                {
                    long long value = parsePrice(trimmed(price));
                    backend.updateProductPrice(id, value);
                    price->setText(Ui::utf8(priceText(value)));
                    setStatus("Цена сохранена: товар № " + std::to_string(id), true);
                }

                catch (const std::exception& e)
                {
                    setStatus(std::string("Ошибка изменения цены: ") + e.what());
                }
            });

        Wt::WContainerWidget* stock_cell = Ui::box(row, "admin-editor");
        Ui::text(stock_cell, "Остаток, шт.", "admin-mobile-label");
        Wt::WLineEdit* quantity = stock_cell->addNew<Wt::WLineEdit>(Ui::utf8(std::to_string(item.stock)));
        quantity->addStyleClass("field admin-quantity");
        Wt::WPushButton* save_stock = Ui::button(stock_cell, "Сохранить остаток", "secondary-button admin-save");
        save_stock->clicked().connect([this, id, quantity]()

            {
                if (!authenticated)
                    return;
                try
                {
                    int stock = parseInteger(trimmed(quantity), false);
                    backend.setStock(id, stock);
                    quantity->setText(Ui::utf8(std::to_string(stock)));
                    setStatus("Остаток сохранён: товар № " + std::to_string(id), true);
                }
                catch (const std::exception& e)
                {
                    setStatus(std::string("Ошибка изменения остатка: ") + e.what());
                }
            });
    }
}
