#include "ShopApplication.h"
#include <exception>
#include <Wt/WEnvironment.h>
#include <Wt/WStackedWidget.h>
#include <Wt/WMemoryResource.h>
#include "pages/WelcomePage.h"
#include "pages/CatalogPage.h"
#include "pages/OrderPage.h"
#include "pages/PaymentPage.h"
#include "pages/SuccessPage.h"
#include "pages/ReceiptPage.h"
#include "pages/AdminPage.h"
#include "utils/ReceiptPdfExporter.h"
#include "utils/Ui.h"

ShopApplication::ShopApplication(const Wt::WEnvironment& environment, const std::string& database_path, const std::string& admin_password) : Wt::WApplication(environment), backend(database_path)
{
    setTitle("NSU Market");

    for (const char* file : { "main", "welcome", "catalog", "order", "payment", "success", "receipt", "admin", "adaptive" })
    {
        useStyleSheet(Wt::WLink(std::string("css/") + file + ".css"));
    }

    root()->addStyleClass("app-shell");

    const std::string* admin = environment.getParameter("admin");

    if (admin && *admin == "1")
    {
        root()->addNew<AdminPage>(backend, admin_password);
        return;
    }

    pages = root()->addNew<Wt::WStackedWidget>();
    pages->addStyleClass("page-stack");

    createPages();
    pages->setCurrentWidget(welcome_page);
}

void ShopApplication::createPages()
{
    welcome_page = pages->addNew<WelcomePage>();
    catalog_page = pages->addNew<CatalogPage>(backend);
    order_page = pages->addNew<OrderPage>(backend);
    payment_page = pages->addNew<PaymentPage>();
    success_page = pages->addNew<SuccessPage>();
    receipt_page = pages->addNew<ReceiptPage>();

    welcome_page->startRequested().connect(this, &ShopApplication::startPurchase);
    catalog_page->backRequested().connect(this, &ShopApplication::cancelPurchase);
    catalog_page->orderRequested().connect(this, &ShopApplication::showOrder);
    order_page->backRequested().connect(this, &ShopApplication::showCatalog);
    order_page->paymentRequested().connect(this, &ShopApplication::showPayment);
    payment_page->backRequested().connect(this, &ShopApplication::showOrder);
    payment_page->paymentRequested().connect(this, &ShopApplication::pay);

    success_page->receiptRequested().connect(this, &ShopApplication::showReceipt);
    success_page->finishRequested().connect(this, &ShopApplication::finishPurchase);
    receipt_page->backRequested().connect([this]() { pages->setCurrentWidget(success_page); });
    receipt_page->finishRequested().connect(this, &ShopApplication::finishPurchase);
}

void ShopApplication::startPurchase()
{
    if (pages->currentWidget() != welcome_page)
        return;
    try
    {
        backend.clearCart();
        clearReceipt();
        catalog_page->refresh(true);
        welcome_page->setError("");
        pages->setCurrentWidget(catalog_page);
    }
    catch (const std::exception& e)
    {
        welcome_page->setError(std::string("Ошибка начала покупки: ") + e.what());
    }
}

void ShopApplication::cancelPurchase()
{
    if (pages->currentWidget() != catalog_page)
        return;
    try
    {
        backend.clearCart();
        clearReceipt();
        welcome_page->setError("");
        pages->setCurrentWidget(welcome_page);
    }
    catch (const std::exception& e)
    {
        catalog_page->setError(e.what());
    }
}

void ShopApplication::showCatalog()
{
    if (pages->currentWidget() != order_page)
        return;
    try
    {
        catalog_page->refresh();
        pages->setCurrentWidget(catalog_page);
    }
    catch (const std::exception& e)
    {
        order_page->setError(e.what());
    }
}

void ShopApplication::showOrder()
{
    Wt::WWidget* current = pages->currentWidget();

    if (current != catalog_page && current != payment_page)
        return;

    try
    {
        order_page->refresh();
        pages->setCurrentWidget(order_page);
    }

    catch (const std::exception& e)
    {
        if (current == payment_page)
            payment_page->setError(e.what());
        else
            catalog_page->setError(e.what());
    }
}

void ShopApplication::showPayment()
{
    if (pages->currentWidget() != order_page)
        return;

    expected_quote = order_page->displayedQuote();

    if (expected_quote.subtotal <= 0)
        return;

    payment_page->showQuote(expected_quote);
    pages->setCurrentWidget(payment_page);
}

void ShopApplication::pay(bool card, bool approved)
{
    if (pages->currentWidget() != payment_page || payment_in_progress || last_receipt.has_value())
        return;

    payment_in_progress = true;
    payment_page->setBusy(true);

    try
    {
        last_receipt.emplace(backend.completePurchase(card, approved, expected_quote));
    }

    catch (const std::exception& e)
    {
        payment_in_progress = false;
        payment_page->setBusy(false);
        payment_page->setError(std::string("Оплата не выполнена: ") + e.what());
        return;
    }


    pages->setCurrentWidget(success_page);
    payment_in_progress = false;
    success_page->showReceipt(*last_receipt, nullptr);

    try
    {
        std::vector<unsigned char> data = ReceiptPdfExporter::create(*last_receipt);
        pdf = std::make_shared<Wt::WMemoryResource>("application/pdf");
        pdf->setData(data);
        pdf->suggestFileName(Ui::utf8("receipt-" + std::to_string(last_receipt->getId()) + ".pdf"));
        success_page->showReceipt(*last_receipt, pdf);
    }

    catch (const std::exception& e)
    {
        pdf.reset();
        success_page->setError(std::string("Покупка сохранена, но PDF не сформирован: ") + e.what());
    }
}

void ShopApplication::showReceipt()
{
    if (pages->currentWidget() != success_page || !last_receipt)
        return;

    receipt_page->showReceipt(*last_receipt, pdf);
    pages->setCurrentWidget(receipt_page);
}

void ShopApplication::clearReceipt()
{
    success_page->clearReceipt();
    receipt_page->clearReceipt();

    pdf.reset();
    last_receipt.reset();
}

void ShopApplication::finishPurchase()
{
    if (pages->currentWidget() != success_page && pages->currentWidget() != receipt_page)
        return;

    clearReceipt();
    welcome_page->setError("");
    pages->setCurrentWidget(welcome_page);
}
