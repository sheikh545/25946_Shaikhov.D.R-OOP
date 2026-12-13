#pragma once
#include <functional>
#include <Wt/WContainerWidget.h>
#include <Wt/WSignal.h>
#include "../BackendSession.h"

namespace Wt
{
    class WLineEdit;
    class WCheckBox;
    class WPushButton;
    class WText;
}

/*!
 * \brief Displays the order before payment.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Shows cart items, discount controls and the current purchase total.
 */
class OrderPage : public Wt::WContainerWidget
{

    /// \brief Backend session.
    BackendSession& backend;

    /// \brief Order item list.
    Wt::WContainerWidget* items;
    /// \brief Container for amounts and discounts.
    Wt::WContainerWidget* totals;
    /// \brief Promo code input.
    Wt::WLineEdit* promo;
    /// \brief Button to apply a promo code.
    Wt::WPushButton* apply;
    /// \brief Button to remove a promo code.
    Wt::WPushButton* remove;
    /// \brief Button to open the payment screen.
    Wt::WPushButton* pay;
    /// \brief Loyalty card checkbox.
    Wt::WCheckBox* loyalty;
    /// \brief Promo code status message.
    Wt::WText* promo_status;
    /// \brief Error message.
    Wt::WText* error;

    /// \brief Quote currently displayed to the customer.
    Quote displayed_quote{};

    /// \brief Signal to return to the catalog.
    Wt::Signal<> back_requested;
    /// \brief Signal to open the payment screen.
    Wt::Signal<> payment_requested;

    /// \brief Runs a discount action and refreshes the order.
    /// \param action Operation to run.
    /// \note Tries to refresh the order even if the operation fails.
    void perform(const std::function<void()>& action);

public:

    /// \brief Creates the order screen.
    /// \param backend Backend session.
    explicit OrderPage(BackendSession& backend);
    /// \brief Updates items, totals and discount controls from the backend.
    void refresh();
    /// \brief Shows an error message.
    /// \param message Error text or an empty string to hide it.
    void setError(const std::string& message);

    /// \brief Returns the quote shown to the customer.
    /// \return Copy of the displayed quote.
    Quote displayedQuote() const;

    /// \brief Provides the back request signal.
    /// \return Signal to return to the catalog.
    Wt::Signal<>& backRequested();
    /// \brief Provides the payment request signal.
    /// \return Signal to open the payment screen.
    Wt::Signal<>& paymentRequested();
};
