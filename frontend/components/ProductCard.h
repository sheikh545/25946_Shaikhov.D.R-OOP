#pragma once
#include <Wt/WContainerWidget.h>
#include <Wt/WSignal.h>
#include "../BackendSession.h"

class ProductCard : public Wt::WContainerWidget
{

    Wt::Signal<int> add_requested;

public:

    explicit ProductCard(const CatalogItem& item);
    Wt::Signal<int>& addRequested();
};
