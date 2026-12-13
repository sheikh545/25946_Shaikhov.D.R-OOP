#pragma once
#include <string>
#include <Wt/WContainerWidget.h>
#include "../BackendSession.h"

namespace Wt
{
    class WText;
    class WLineEdit;
}

/*!
 * \brief Manages the store catalog in admin mode.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Allows an authenticated administrator to add products and change prices and stock.
 */
class AdminPage : public Wt::WContainerWidget
{

    /// \brief Backend used for catalog operations.
    BackendSession& backend;
    /// \brief Configured admin password.
    std::string password;

    /// \brief Whether the administrator is logged in.
    bool authenticated = false;
    /// \brief Number of failed login attempts in this session.
    int failed_attempts = 0;

    /// \brief Login form container.
    Wt::WContainerWidget* login_panel;
    /// \brief Admin controls and catalog container.
    Wt::WContainerWidget* content;
    /// \brief Product list container.
    Wt::WContainerWidget* list;
    /// \brief New product form container.
    Wt::WContainerWidget* add_panel;
    /// \brief Status and error message.
    Wt::WText* status;
    /// \brief Password input.
    Wt::WLineEdit* password_field;

    /// \brief Checks the password and opens the admin controls.
    void login();
    /// \brief Ends admin access and shows the login form.
    void logout();
    /// \brief Reloads the product list if the administrator is logged in.
    void refresh();
    /// \brief Builds the product list and price and stock editors.
    void renderProducts();
    /// \brief Creates the form and handlers for adding a product.
    void createAddForm();
    /// \brief Displays a status message.
    /// \param message Status text or an empty string to hide it.
    /// \param success True for success styling, false for error styling.
    void setStatus(const std::string& message, bool success = false);

public:

    /// \brief Creates the admin page.
    /// \param backend Backend session used for catalog operations.
    /// \param password Admin password or an empty string to disable login.
    AdminPage(BackendSession& backend, const std::string& password);
};
