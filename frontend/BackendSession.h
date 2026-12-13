#pragma once

#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <functional>
#include <future>
#include <memory>
#include <stdexcept>
#include <utility>
#include "Product.h"
#include "CartItem.h"
#include "Quote.h"
#include "Receipt.h"

class Checkout;
class Inventory;

struct CatalogItem
{
    Product product;
    int stock;
};

struct CartSnapshot
{
    std::vector<CartItem> items;
    Quote quote;
    bool quantity_discount_applies;
};

class BackendSession
{
    using Task = std::function<void(Checkout&, Inventory&)>;

    std::mutex mutex;
    std::condition_variable condition;
    std::queue<Task> tasks;
    bool stopping = false;
    std::thread worker;

    void run(const std::string& database_path, std::promise<void> ready);

    template<typename Result, typename Function>
    Result execute(Function function)
    {
        std::shared_ptr<std::packaged_task<Result(Checkout&, Inventory&)>> task = std::make_shared<std::packaged_task<Result(Checkout&, Inventory&)>>(std::move(function));
        std::future<Result> result = task->get_future();

        {
            std::lock_guard<std::mutex> lock(mutex);
            if (stopping)
                throw std::runtime_error("Backend session is stopping");

            tasks.push([task](Checkout& checkout, Inventory& inventory) { (*task)(checkout, inventory);});
        }

        condition.notify_one();
        return result.get();
    }

public:
    explicit BackendSession(const std::string& database_path);

    ~BackendSession();

    BackendSession(const BackendSession&) = delete;
    BackendSession& operator=(const BackendSession&) = delete;

    std::vector<CatalogItem> searchProducts(const std::string& query = "", const std::string& category = "");

    CartSnapshot getCart();

    Quote calculateQuote();

    void addProduct(int id, int quantity = 1);
    void addBarcode(const std::string& barcode);
    void changeQuantity(int id, int quantity);
    void removeProduct(int id);
    void clearCart();
    void applyPromoCode(const std::string& code);
    void removePromoCode();
    void setLoyaltyCard(bool active);

    Receipt completePurchase(bool card, bool approved, const Quote& expected);

    void setStock(int id, int quantity);
    void addCatalogProduct(const Product& product, int quantity);
    void updateProductPrice(int id, long long price);
};
