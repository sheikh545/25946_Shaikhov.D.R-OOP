#pragma once
#include <memory>
#include <string>
#include <Wt/WContainerWidget.h>
#include <Wt/WSignal.h>
#include "Receipt.h"

namespace Wt
{
    class WText;
    class WAnchor;
    class WMemoryResource;
    class WPushButton;
}

/*!
 * \brief Displays the successful purchase screen.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Shows the paid amount, receipt number and receipt actions.
 */
class SuccessPage : public Wt::WContainerWidget
{
    /// \brief Paid amount.
    Wt::WText* amount;
    /// \brief Receipt number.
    Wt::WText* receipt_number;
    /// \brief Error message.
    Wt::WText* error;
    /// \brief Button to view the receipt.
    Wt::WPushButton* view_button;
    /// \brief PDF download link.
    Wt::WAnchor* download;
    /// \brief Signal to view the receipt.
    Wt::Signal<> receipt_requested;
    /// \brief Signal to finish the purchase.
    Wt::Signal<> finish_requested;

public:

    /// \brief Creates the successful purchase screen.
    SuccessPage();

    /// \brief Shows the receipt number, total and available receipt actions.
    /// \param receipt Completed purchase receipt.
    /// \param pdf PDF resource or an empty pointer if unavailable.
    void showReceipt(const Receipt& receipt, const std::shared_ptr<Wt::WMemoryResource>& pdf);
    /// \brief Clears purchase information and disables receipt actions.
    void clearReceipt();
    /// \brief Shows an error message.
    /// \param message Error text or an empty string to hide it.
    void setError(const std::string& message);

    /// \brief Provides the receipt request signal.
    /// \return Signal to view the receipt.
    Wt::Signal<>& receiptRequested();
    /// \brief Provides the finish request signal.
    /// \return Signal to finish the purchase.
    Wt::Signal<>& finishRequested();
};
