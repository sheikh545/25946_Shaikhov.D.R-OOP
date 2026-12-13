#pragma once
#include <memory>
#include <Wt/WContainerWidget.h>
#include <Wt/WSignal.h>
#include "Receipt.h"

namespace Wt
{
    class WAnchor;
    class WMemoryResource;
}

/*!
 * \brief Displays a completed purchase receipt.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Shows purchased items, totals, discounts and payment method, with a PDF download when available.
 */
class ReceiptPage : public Wt::WContainerWidget
{
    /// \brief Receipt content container.
    Wt::WContainerWidget* paper;
    /// \brief PDF download link.
    Wt::WAnchor* download;
    /// \brief Signal to return to the success screen.
    Wt::Signal<> back_requested;
    /// \brief Signal to finish the purchase.
    Wt::Signal<> finish_requested;

public:

    /// \brief Creates the receipt screen.
    ReceiptPage();

    /// \brief Displays the receipt and sets the PDF download link.
    /// \param receipt Completed purchase receipt.
    /// \param pdf PDF resource or an empty pointer if unavailable.
    void showReceipt(const Receipt& receipt, const std::shared_ptr<Wt::WMemoryResource>& pdf);
    /// \brief Clears receipt content and hides the download link.
    void clearReceipt();

    /// \brief Provides the back request signal.
    /// \return Signal to return to the success screen.
    Wt::Signal<>& backRequested();
    /// \brief Provides the finish request signal.
    /// \return Signal to finish the purchase.
    Wt::Signal<>& finishRequested();
};
