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

class CatalogPage : public Wt::WContainerWidget
{

    BackendSession& backend;
    Wt::WLineEdit* search;
    Wt::WText* error;
    Wt::WContainerWidget* grid;
    Wt::WContainerWidget* pagination;

    CartPanel* cart;
    std::vector<CatalogItem> products;
    std::vector<Wt::WPushButton*> categories;
    std::string category;
    std::size_t page_index = 0;

    Wt::Signal<> back_requested;
    Wt::Signal<> order_requested;

    void loadProducts();
    void renderProducts();
    void updateCart();
    void perform(const std::function<void()>& action);
    void chooseCategory(std::size_t index);

public:

    explicit CatalogPage(BackendSession& backend);
    void refresh(bool reset_filters = false);
    void setError(const std::string& message);

    Wt::Signal<>& backRequested();
    Wt::Signal<>& orderRequested();
};
