#include "WelcomePage.h"

#include <Wt/WText.h>
#include <Wt/WImage.h>
#include <Wt/WLink.h>
#include <Wt/WPushButton.h>
#include <Wt/WString.h>

WelcomePage::WelcomePage()
{
    addStyleClass("welcome-page");

    Wt::WContainerWidget* layout = addNew<Wt::WContainerWidget>();

    layout->addStyleClass("welcome-layout");

    // Brand

    Wt::WContainerWidget* brand = layout->addNew<Wt::WContainerWidget>();

    brand->addStyleClass("welcome-brand");

    Wt::WImage* logo = brand->addNew<Wt::WImage>( Wt::WLink("images/logo.png"));

    logo->setAlternateText("NSU Market");
    logo->addStyleClass("welcome-logo");

    Wt::WText* subtitle = brand->addNew<Wt::WText>(Wt::WString::fromUTF8("КАМПУСНЫЙ МАГАЗИН"));

    subtitle->addStyleClass("welcome-subtitle");
    subtitle->setInline(false);

    // Main content

    Wt::WContainerWidget* content = layout->addNew<Wt::WContainerWidget>();

    content->addStyleClass("welcome-content");

    Wt::WText* title = content->addNew<Wt::WText>(Wt::WString::fromUTF8("Добрый день!"));

    title->addStyleClass("welcome-title");
    title->setInline(false);

    Wt::WText* description = content->addNew<Wt::WText>(Wt::WString::fromUTF8("Добро пожаловать в кассу самообслуживания"));

    description->addStyleClass("welcome-description");
    description->setInline(false);

    Wt::WPushButton* start_button =content->addNew<Wt::WPushButton>(Wt::WString::fromUTF8("Начать покупки"));

    start_button->addStyleClass("primary-button");
    start_button->addStyleClass("welcome-start-button");

    error_text = content->addNew<Wt::WText>();

    error_text->addStyleClass("welcome-error");
    error_text->setTextFormat(Wt::TextFormat::Plain);
    error_text->hide();

    start_button->clicked().connect([this]() { start_requested.emit(); });

    // Footer

    Wt::WText* footer = layout->addNew<Wt::WText>(Wt::WString::fromUTF8("Новосибирский государственный университет"));

    footer->addStyleClass("welcome-footer");
    footer->setInline(false);
}

Wt::Signal<>& WelcomePage::startRequested()
{
    return start_requested;
}

void WelcomePage::setError(const std::string& message)
{
    error_text->setText(Wt::WString::fromUTF8(message));

    if (message.empty())
    {
        error_text->hide();
    }
    else
    {
        error_text->show();
    }
}