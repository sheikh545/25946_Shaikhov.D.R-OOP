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

/*!
 * \brief Manages a Wt application session.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Creates the checkout screens or the admin page and connects user actions to the backend.
 */
class ShopApplication : public Wt::WApplication
{

    /// \brief Backend session.
    BackendSession backend;

    /// \brief Container for checkout screens.
    Wt::WStackedWidget* pages = nullptr;
    /// \brief Welcome screen.
    WelcomePage* welcome_page = nullptr;
    /// \brief Product catalog screen.
    CatalogPage* catalog_page = nullptr;
    /// \brief Order review screen.
    OrderPage* order_page = nullptr;
    /// \brief Payment screen.
    PaymentPage* payment_page = nullptr;
    /// \brief Purchase completion screen.
    SuccessPage* success_page = nullptr;
    /// \brief Receipt screen.
    ReceiptPage* receipt_page = nullptr;

    /// \brief Quote confirmed before payment.
    Quote expected_quote{};

    /// \brief Receipt of the latest completed purchase, if available.
    std::optional<Receipt> last_receipt;

    /// \brief PDF resource for the current receipt.
    std::shared_ptr<Wt::WMemoryResource> pdf;

    /// \brief Whether a payment request is being processed.
    bool payment_in_progress = false;

    /// \brief Creates checkout screens and connects their signals.
    void createPages();
    /// \brief Clears the previous purchase and opens the catalog from the welcome screen.
    void startPurchase();
    /// \brief Clears the cart and returns from the catalog to the welcome screen.
    void cancelPurchase();
    /// \brief Refreshes the catalog and returns to it from the order screen.
    void showCatalog();
    /// \brief Refreshes the order screen and opens it from the catalog or payment screen.
    void showOrder();
    /// \brief Stores the displayed quote and opens the payment screen for a nonempty purchase.
    void showPayment();
    /// \brief Processes a payment request and shows the result.
    /// \details Prevents repeated payment requests. Creates a PDF after the purchase is saved.
    /// \param card True for card payment, false for QR payment.
    /// \param approved True to simulate approval, false to simulate refusal.
    void pay(bool card, bool approved);
    /// \brief Opens the receipt screen after a successful purchase.
    void showReceipt();
    /// \brief Clears the receipt and returns to the welcome screen.
    void finishPurchase();
    /// \brief Clears receipt widgets and releases the receipt and PDF resource.
    void clearReceipt();

public:
    /// \brief Creates the application for a browser session.
    /// \param environment Wt session environment.
    /// \param database_path SQLite file path.
    /// \param admin_password Admin password or an empty string to disable admin login.
    ShopApplication(const Wt::WEnvironment& environment, const std::string& database_path, const std::string& admin_password = "");
};
