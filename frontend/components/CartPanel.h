#pragma once
#include <Wt/WContainerWidget.h>
#include <Wt/WSignal.h>
#include "../BackendSession.h"

namespace Wt 
{ 
    class WPushButton; 
    class WText; 
}

class CartPanel : public Wt::WContainerWidget
{
    Wt::WContainerWidget* list;
    Wt::WContainerWidget* totals;
    Wt::WPushButton* next;
    Wt::WPushButton* clear_button;
    Wt::Signal<int, int> quantity_requested;
    Wt::Signal<int> remove_requested;
    Wt::Signal<> clear_requested;
    Wt::Signal<> order_requested;

public:
    CartPanel();

    void refresh(const CartSnapshot& snapshot);

    Wt::Signal<int, int>& quantityRequested();
    Wt::Signal<int>& removeRequested();
    Wt::Signal<>& clearRequested();
    Wt::Signal<>& orderRequested();
};
