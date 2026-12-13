#include <exception>
#include <iostream>
#include <memory>
#include <string>
#include <Wt/WApplication.h>
#include <Wt/WEnvironment.h>
#include <QGuiApplication>
#include <QDir>
#include <QByteArray>
#include "Database.h"
#include "ShopApplication.h"

int main(int argc, char* argv[])
{
    int qt_argc = 1;

    char* qt_argv[] = { argv[0], nullptr };

    QGuiApplication app(qt_argc, qt_argv);

    try
    {
        const std::string database_path = QDir::current().absoluteFilePath("shop.db").toStdString();

        {
            Database database(database_path);
            database.initialize();
            database.seedDefaultProducts();
            database.seedDefaultPromoCodes();
        }

        const std::string admin_password = qgetenv("NSU_MARKET_ADMIN_PASSWORD").toStdString();

        std::cout << "Database: " << database_path << '\n';

        return Wt::WRun(argc, argv, [database_path, admin_password](const Wt::WEnvironment& environment) {return std::make_unique<ShopApplication>(environment, database_path, admin_password);});
    }

    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
