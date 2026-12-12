#include <iostream>

#include <QCoreApplication>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);

    int result = 0;

    {
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", "qt_check");

        db.setDatabaseName(":memory:");

        if (!db.open())
        {
            std::cout << "Database error: " << db.lastError().text().toStdString() << '\n';

            result = 1;
        }
        else
        {
            std::cout << "Database opened successfully\n";

            QSqlQuery query(db);

            if (query.exec("SELECT sqlite_version()") && query.next())
            {
                std::cout << "SQLite version: " << query.value(0).toString().toStdString() << '\n';
            }
            else
            {
                std::cout << "Query error: " << query.lastError().text().toStdString() << '\n';

                result = 1;
            }
        }
    }

    QSqlDatabase::removeDatabase("qt_check");

    return result;
}