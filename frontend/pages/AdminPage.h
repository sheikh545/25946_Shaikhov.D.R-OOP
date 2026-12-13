#pragma once
#include <string>
#include <Wt/WContainerWidget.h>
#include "../BackendSession.h"

namespace Wt 
{ 
    class WText; 
    class WLineEdit; 
}

class AdminPage : public Wt::WContainerWidget
{

    BackendSession& backend;
    std::string password;

    bool authenticated = false;
    int failed_attempts = 0;

    Wt::WContainerWidget* login_panel;
    Wt::WContainerWidget* content;
    Wt::WContainerWidget* list;
    Wt::WContainerWidget* add_panel;
    Wt::WText* status;
    Wt::WLineEdit* password_field;

    void login();
    void logout();
    void refresh();
    void renderProducts();
    void createAddForm();
    void setStatus(const std::string& message, bool success = false);

public:

    AdminPage(BackendSession& backend, const std::string& password);
};
