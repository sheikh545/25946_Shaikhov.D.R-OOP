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

class ReceiptPage : public Wt::WContainerWidget
{
    Wt::WContainerWidget* paper;
    Wt::WAnchor* download;
    Wt::Signal<> back_requested;
    Wt::Signal<> finish_requested;

public:

    ReceiptPage();

    void showReceipt(const Receipt& receipt, const std::shared_ptr<Wt::WMemoryResource>& pdf);
    void clearReceipt();

    Wt::Signal<>& backRequested();
    Wt::Signal<>& finishRequested();
};
