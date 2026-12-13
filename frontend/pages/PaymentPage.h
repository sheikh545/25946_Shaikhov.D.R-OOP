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

class PaymentPage : public Wt::WContainerWidget
{

    Wt::WText* amount;
    Wt::WText* error;
    Wt::WText* instruction;
    Wt::WContainerWidget* methods;
    Wt::WContainerWidget* confirmation;
    Wt::WPushButton* confirm_button;
    Wt::WPushButton* decline_button;
    Wt::WPushButton* cancel_button;
    Wt::WPushButton* back_button;

    bool card_selected = true;

    Wt::Signal<> back_requested;
    Wt::Signal<bool, bool> payment_requested;

    void selectMethod(bool card);
    void resetMethod();

public:

    PaymentPage();

    void showQuote(const Quote& quote);
    void setError(const std::string& message);
    void setBusy(bool busy);

    Wt::Signal<>& backRequested();
    Wt::Signal<bool, bool>& paymentRequested();
};
