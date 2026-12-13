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

class SuccessPage : public Wt::WContainerWidget
{
    Wt::WText* amount;
    Wt::WText* receipt_number;
    Wt::WText* error;
    Wt::WPushButton* view_button;
    Wt::WAnchor* download;
    Wt::Signal<> receipt_requested;
    Wt::Signal<> finish_requested;

public:

    SuccessPage();

    void showReceipt(const Receipt& receipt, const std::shared_ptr<Wt::WMemoryResource>& pdf);
    void clearReceipt();
    void setError(const std::string& message);

    Wt::Signal<>& receiptRequested();
    Wt::Signal<>& finishRequested();
};
