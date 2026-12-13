#pragma once
#include <memory>
#include <optional>
#include <string>
#include <Wt/WApplication.h>
#include "BackendSession.h"
namespace Wt 
{ 
    class WEnvironment; 
    class WStackedWidget; 
    class WMemoryResource; 
}

class WelcomePage;
class CatalogPage;
class OrderPage;
class PaymentPage;
class SuccessPage;
class ReceiptPage;

class ShopApplication : public Wt::WApplication
{

    BackendSession backend;

    Wt::WStackedWidget* pages = nullptr;
    WelcomePage* welcome_page = nullptr;
    CatalogPage* catalog_page = nullptr;
    OrderPage* order_page = nullptr;
    PaymentPage* payment_page = nullptr;
    SuccessPage* success_page = nullptr;
    ReceiptPage* receipt_page = nullptr;

    Quote expected_quote{};

    std::optional<Receipt> last_receipt;

    std::shared_ptr<Wt::WMemoryResource> pdf;

    bool payment_in_progress = false;

    void createPages();
    void startPurchase();
    void cancelPurchase();
    void showCatalog();
    void showOrder();
    void showPayment();
    void pay(bool card, bool approved);
    void showReceipt();
    void finishPurchase();
    void clearReceipt();

public:
    ShopApplication(const Wt::WEnvironment& environment, const std::string& database_path, const std::string& admin_password = "");
};
