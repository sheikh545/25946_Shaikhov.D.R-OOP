#pragma once
#include <string>
#include <Wt/WContainerWidget.h>
#include <Wt/WSignal.h>
#include "Quote.h"

namespace Wt
{
    class WText;
    class WPushButton;
}

/*!
 * \brief Displays the simulated payment screen.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Lets the customer choose card or QR payment and simulate approval or refusal.
 */
class PaymentPage : public Wt::WContainerWidget
{

    /// \brief Amount to pay.
    Wt::WText* amount;
    /// \brief Error message.
    Wt::WText* error;
    /// \brief Instructions for the selected payment method.
    Wt::WText* instruction;
    /// \brief Payment method selection container.
    Wt::WContainerWidget* methods;
    /// \brief Payment confirmation container.
    Wt::WContainerWidget* confirmation;
    /// \brief Button to simulate approval.
    Wt::WPushButton* confirm_button;
    /// \brief Button to simulate refusal.
    Wt::WPushButton* decline_button;
    /// \brief Button to choose another method.
    Wt::WPushButton* cancel_button;
    /// \brief Button to return to the order screen.
    Wt::WPushButton* back_button;

    /// \brief True for card payment, false for QR payment.
    bool card_selected = true;

    /// \brief Signal to return to the order screen.
    Wt::Signal<> back_requested;
    /// \brief Signal carrying the payment method and approval flags.
    Wt::Signal<bool, bool> payment_requested;

    /// \brief Shows confirmation for the selected method.
    /// \param card True for card payment, false for QR payment.
    void selectMethod(bool card);
    /// \brief Returns to payment method selection and clears errors.
    void resetMethod();

public:

    /// \brief Creates the payment screen.
    PaymentPage();

    /// \brief Displays the amount to pay and resets method selection.
    /// \param quote Confirmed purchase quote.
    void showQuote(const Quote& quote);
    /// \brief Shows an error message.
    /// \param message Error text or an empty string to hide it.
    void setError(const std::string& message);
    /// \brief Changes the enabled state of confirmation and navigation buttons.
    /// \param busy True while processing a payment, false otherwise.
    void setBusy(bool busy);

    /// \brief Provides the back request signal.
    /// \return Signal to return to the order screen.
    Wt::Signal<>& backRequested();
    /// \brief Provides the payment request signal.
    /// \return Signal with two flags: card payment and approval.
    Wt::Signal<bool, bool>& paymentRequested();
};
