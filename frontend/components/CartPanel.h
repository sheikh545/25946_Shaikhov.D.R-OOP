#pragma once
#include <Wt/WContainerWidget.h>
#include <Wt/WSignal.h>
#include "../BackendSession.h"

namespace Wt
{
    class WPushButton;
    class WText;
}

/*!
 * \brief Displays the shopping cart.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Shows items, quantities and totals. Sends user requests through Wt signals.
 */
class CartPanel : public Wt::WContainerWidget
{
    /// \brief Container for cart items.
    Wt::WContainerWidget* list;
    /// \brief Container for totals.
    Wt::WContainerWidget* totals;
    /// \brief Button to open the order screen.
    Wt::WPushButton* next;
    /// \brief Button to clear the cart.
    Wt::WPushButton* clear_button;
    /// \brief Signal carrying the product ID and new quantity.
    Wt::Signal<int, int> quantity_requested;
    /// \brief Signal carrying the ID of a product to remove.
    Wt::Signal<int> remove_requested;
    /// \brief Signal to clear the cart.
    Wt::Signal<> clear_requested;
    /// \brief Signal to open the order screen.
    Wt::Signal<> order_requested;

public:
    /// \brief Creates the cart panel and its controls.
    CartPanel();

    /// \brief Updates the cart items, totals and button states.
    /// \param snapshot Current cart state.
    void refresh(const CartSnapshot& snapshot);

    /// \brief Provides the quantity request signal.
    /// \return Signal with the product ID and new quantity.
    Wt::Signal<int, int>& quantityRequested();
    /// \brief Provides the remove request signal.
    /// \return Signal with the product ID.
    Wt::Signal<int>& removeRequested();
    /// \brief Provides the clear request signal.
    /// \return Signal to clear the cart.
    Wt::Signal<>& clearRequested();
    /// \brief Provides the order request signal.
    /// \return Signal to open the order screen.
    Wt::Signal<>& orderRequested();
};
