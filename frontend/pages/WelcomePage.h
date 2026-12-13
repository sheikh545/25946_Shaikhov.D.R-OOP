#ifndef WELCOME_PAGE_H
#define WELCOME_PAGE_H

#include <string>

#include <Wt/WContainerWidget.h>
#include <Wt/WSignal.h>

namespace Wt
{
    class WText;
}

/*!
 * \brief Displays the welcome screen.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Lets the customer start a new purchase.
 */
class WelcomePage : public Wt::WContainerWidget
{
    /// \brief Signal to start a purchase.
    Wt::Signal<> start_requested;
    /// \brief Error message.
    Wt::WText* error_text;

public:
    /// \brief Creates the welcome screen.
    WelcomePage();

    /// \brief Provides the start request signal.
    /// \return Signal to start a new purchase.
    Wt::Signal<>& startRequested();

    /// \brief Shows an error message.
    /// \param message Error text or an empty string to hide it.
    void setError(const std::string& message);
};

#endif