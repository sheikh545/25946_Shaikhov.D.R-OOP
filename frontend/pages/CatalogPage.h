#pragma once
#include <functional>
#include <string>
#include <vector>
#include <Wt/WContainerWidget.h>
#include <Wt/WSignal.h>
#include "../BackendSession.h"

namespace Wt
{
    class WLineEdit;
    class WText;
    class WPushButton;
}

class CartPanel;

/*!
 * \brief Displays the product catalog and cart.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Supports product search, category filters, pagination and cart actions.
 */
class CatalogPage : public Wt::WContainerWidget
{

    /// \brief Backend session.
    BackendSession& backend;
    /// \brief Search and barcode input.
    Wt::WLineEdit* search;
    /// \brief Error message.
    Wt::WText* error;
    /// \brief Product card container.
    Wt::WContainerWidget* grid;
    /// \brief Page selection controls.
    Wt::WContainerWidget* pagination;

    /// \brief Shopping cart panel.
    CartPanel* cart;
    /// \brief Cached products matching the current filters.
    std::vector<CatalogItem> products;
    /// \brief Category buttons.
    std::vector<Wt::WPushButton*> categories;
    /// \brief Selected category or an empty string for all products.
    std::string category;
    /// \brief Current page index, starting at zero.
    std::size_t page_index = 0;

    /// \brief Signal to request a return to the welcome screen.
    Wt::Signal<> back_requested;
    /// \brief Signal to open the order screen.
    Wt::Signal<> order_requested;

    /// \brief Loads matching products from the backend and renders them.
    void loadProducts();
    /// \brief Displays the current page of up to six products and page buttons.
    void renderProducts();
    /// \brief Refreshes the cart panel with the latest backend state.
    void updateCart();
    /// \brief Runs an action and refreshes the cart on success.
    /// \param action Operation to run.
    /// \note Displays an error if the operation fails.
    void perform(const std::function<void()>& action);
    /// \brief Changes the category filter and reloads the first page.
    /// \param index Category index in the category list.
    void chooseCategory(std::size_t index);

public:

    /// \brief Creates the catalog screen.
    /// \param backend Backend session.
    explicit CatalogPage(BackendSession& backend);
    /// \brief Reloads the catalog and cart.
    /// \param reset_filters True to reset search, category and pagination.
    void refresh(bool reset_filters = false);
    /// \brief Shows an error message.
    /// \param message Error text or an empty string to hide it.
    void setError(const std::string& message);

    /// \brief Provides the back request signal.
    /// \return Signal to request a return to the welcome screen.
    Wt::Signal<>& backRequested();
    /// \brief Provides the order request signal.
    /// \return Signal to open the order screen.
    Wt::Signal<>& orderRequested();
};
