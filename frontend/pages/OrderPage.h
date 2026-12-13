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

class OrderPage : public Wt::WContainerWidget
{

    BackendSession& backend;

    Wt::WContainerWidget* items;
    Wt::WContainerWidget* totals;
    Wt::WLineEdit* promo;
    Wt::WPushButton* apply;
    Wt::WPushButton* remove;
    Wt::WPushButton* pay;
    Wt::WCheckBox* loyalty;
    Wt::WText* promo_status;
    Wt::WText* error;

    Quote displayed_quote{};

    Wt::Signal<> back_requested;
    Wt::Signal<> payment_requested;

    void perform(const std::function<void()>& action);

public:

    explicit OrderPage(BackendSession& backend);
    void refresh();
    void setError(const std::string& message);

    Quote displayedQuote() const;

    Wt::Signal<>& backRequested();
    Wt::Signal<>& paymentRequested();
};
