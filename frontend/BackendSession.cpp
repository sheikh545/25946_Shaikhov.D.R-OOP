#include "BackendSession.h"
#include <exception>
#include "Database.h"
#include "Inventory.h"
#include "Checkout.h"
#include "CardPayment.h"
#include "QRPayment.h"
#include "QuantityDiscount.h"
#include <QString>

BackendSession::BackendSession(const std::string& database_path)
{
    std::promise<void> ready;
    std::future<void> initialized = ready.get_future();
    worker = std::thread(&BackendSession::run, this, database_path, std::move(ready));

    try
    {
        initialized.get();
    }

    catch (...)
    {
        worker.join();
        throw;
    }
}

BackendSession::~BackendSession()
{
    {
        std::lock_guard<std::mutex> lock(mutex);
        stopping = true;
    }

    condition.notify_one();

    if (worker.joinable())
        worker.join();
}

void BackendSession::run(const std::string& database_path, std::promise<void> ready)
{
    std::unique_ptr<Database> database;
    std::unique_ptr<Inventory> inventory;
    std::unique_ptr<Checkout> checkout;

    try
    {
        database = std::make_unique<Database>(database_path);
        inventory = std::make_unique<Inventory>(*database);
        checkout = std::make_unique<Checkout>(*inventory);
    }

    catch (...)
    {
        ready.set_exception(std::current_exception());
        return;
    }

    ready.set_value();

    while (true)
    {
        Task task;
        {
            std::unique_lock<std::mutex> lock(mutex);
            condition.wait(lock, [this]() { return stopping || !tasks.empty(); });

            if (stopping && tasks.empty())
                break;

            task = std::move(tasks.front());

            tasks.pop();
        }
        task(*checkout, *inventory);
    }
}

std::vector<CatalogItem> BackendSession::searchProducts(const std::string& query, const std::string& category)
{
    return execute<std::vector<CatalogItem>>([query, category](Checkout& checkout, Inventory& inventory)

        {
            std::vector<CatalogItem> result;

            QString needle = QString::fromStdString(query).trimmed();

            for (const Product& product : checkout.searchProducts("", category))
            {

                if (needle.isEmpty() || QString::fromStdString(product.getName()).contains(needle, Qt::CaseInsensitive) || QString::fromStdString(product.getBarcode()).contains(needle))
                    result.push_back({ product, inventory.getStock(product.getId()) });
            }

            return result;
        });
}

CartSnapshot BackendSession::getCart()
{
    return execute<CartSnapshot>([](Checkout& checkout, Inventory&)
        {
            QuantityDiscount rule(1, "Quantity discount");
            return CartSnapshot{ checkout.getCart().getItems(), checkout.calculateQuote(), rule.isApplicable(checkout.getCart()) };
        });
}

Quote BackendSession::calculateQuote()
{
    return execute<Quote>([](Checkout& checkout, Inventory&) { return checkout.calculateQuote(); });
}

void BackendSession::addProduct(int id, int quantity)
{
    execute<void>([id, quantity](Checkout& checkout, Inventory&) { checkout.addProduct(id, quantity); });
}

void BackendSession::addBarcode(const std::string& barcode)
{
    execute<void>([barcode](Checkout& checkout, Inventory&) { checkout.addBarcode(QString::fromStdString(barcode).trimmed().toStdString(), 1); });
}

void BackendSession::changeQuantity(int id, int quantity)
{
    execute<void>([id, quantity](Checkout& checkout, Inventory&) { checkout.changeQuantity(id, quantity); });
}

void BackendSession::removeProduct(int id)
{
    execute<void>([id](Checkout& checkout, Inventory&) { checkout.removeProduct(id); });
}

void BackendSession::clearCart()
{
    execute<void>([](Checkout& checkout, Inventory&) { checkout.clearCart(); });
}

void BackendSession::applyPromoCode(const std::string& code)
{
    execute<void>([code](Checkout& checkout, Inventory&) { checkout.applyPromoCode(code); });
}

void BackendSession::removePromoCode()
{
    execute<void>([](Checkout& checkout, Inventory&) { checkout.removePromoCode(); });
}

void BackendSession::setLoyaltyCard(bool active)
{
    execute<void>([active](Checkout& checkout, Inventory&)
        {
            if (active)
                checkout.activateLoyaltyCard();
            else
                checkout.deactivateLoyaltyCard();
        });
}

Receipt BackendSession::completePurchase(bool card, bool approved, const Quote& expected)
{
    return execute<Receipt>([card, approved, expected](Checkout& checkout, Inventory&)
        {
            if (card)
            {
                CardPayment payment(approved);
                return checkout.completePurchase(payment, expected);
            }
            QRPayment payment(approved);
            return checkout.completePurchase(payment, expected);
        });
}

void BackendSession::setStock(int id, int quantity)
{
    execute<void>([id, quantity](Checkout&, Inventory& inventory) { inventory.setStock(id, quantity); });
}

void BackendSession::addCatalogProduct(const Product& product, int quantity)
{
    execute<void>([product, quantity](Checkout&, Inventory& inventory)
        {
            inventory.addProduct(product, quantity);
        });
}

void BackendSession::updateProductPrice(int id, long long price)
{
    execute<void>([id, price](Checkout&, Inventory& inventory)
        {
            Product product = inventory.getProduct(id);
            product.setPrice(price);
            inventory.updateProduct(product);
        });
}
