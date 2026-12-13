#ifndef WELCOME_PAGE_H
#define WELCOME_PAGE_H

#include <string>

#include <Wt/WContainerWidget.h>
#include <Wt/WSignal.h>

namespace Wt
{
    class WText;
}

class WelcomePage : public Wt::WContainerWidget
{
    Wt::Signal<> start_requested;
    Wt::WText* error_text;

public:
    WelcomePage();

    Wt::Signal<>& startRequested();

    void setError(const std::string& message);
};

#endif