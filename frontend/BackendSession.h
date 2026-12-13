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

/*!
 * \brief Stores a catalog entry.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Contains a product and its available stock.
 */
struct CatalogItem
{
    /// \brief Product data.
    Product product;
    /// \brief Available stock in units.
    int stock;
};

/*!
 * \brief Stores the current cart state.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Contains copies of the cart items, the quote and the quantity discount status.
 */
struct CartSnapshot
{
    /// \brief Cart items.
    std::vector<CartItem> items;
    /// \brief Current amounts and discounts.
    Quote quote;
    /// \brief Whether the quantity discount is available.
    bool quantity_discount_applies;
};

/*!
 * \brief Connects the frontend to the backend.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Runs backend operations in a separate worker thread. Each session owns its cart and database connection.
 */
class BackendSession
{
    /// \brief Task executed with the checkout and inventory.
    using Task = std::function<void(Checkout&, Inventory&)>;

    /// \brief Protects the task queue and stop flag.
    std::mutex mutex;
    /// \brief Notifies the worker about tasks or shutdown.
    std::condition_variable condition;
    /// \brief Pending backend tasks.
    std::queue<Task> tasks;
    /// \brief Whether shutdown has started.
    bool stopping = false;
    /// \brief Backend worker thread.
    std::thread worker;

    /// \brief Runs the backend task loop.
    /// \details Creates and destroys the database, inventory and checkout in the worker thread.
    /// \param database_path SQLite file path.
    /// \param ready Reports initialization success or failure.
    void run(const std::string& database_path, std::promise<void> ready);

    /// \brief Queues a backend operation and waits for its result.
    /// \tparam Result Return type of the operation.
    /// \tparam Function Callable type.
    /// \param function Operation to execute with Checkout and Inventory.
    /// \return Result of the operation, if any.
    /// \throw std::runtime_error If the session is stopping.
    /// \note Exceptions from the operation are passed back to the caller through the future.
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
    /// \brief Starts the worker and waits for initialization.
    /// \param database_path SQLite file path.
    /// \note Initialization errors are passed back to the caller.
    explicit BackendSession(const std::string& database_path);

    /// \brief Stops the worker after pending tasks and joins the thread.
    ~BackendSession();

    /// \brief Copy construction is disabled.
    BackendSession(const BackendSession&) = delete;
    /// \brief Copy assignment is disabled.
    BackendSession& operator=(const BackendSession&) = delete;

    /// \brief Searches the catalog and reads stock for matching products.
    /// \param query Name or barcode fragment. An empty query matches all products.
    /// \param category Category filter or an empty string for all categories.
    /// \return Matching products with stock.
    /// \note Product name matching is case insensitive.
    std::vector<CatalogItem> searchProducts(const std::string& query = "", const std::string& category = "");

    /// \brief Reads the current cart and discount state.
    /// \return Cart items, quote and quantity discount status.
    CartSnapshot getCart();

    /// \brief Calculates the current purchase amounts.
    /// \return Quote with amounts in kopecks.
    Quote calculateQuote();

    /// \brief Adds a product to the cart.
    /// \param id Product ID.
    /// \param quantity Number of units to add.
    void addProduct(int id, int quantity = 1);
    /// \brief Adds one unit of a product by barcode.
    /// \param barcode Product barcode. Leading and trailing whitespace is removed.
    void addBarcode(const std::string& barcode);
    /// \brief Changes the quantity of a cart item.
    /// \param id Product ID.
    /// \param quantity New quantity in units.
    void changeQuantity(int id, int quantity);
    /// \brief Removes a product from the cart.
    /// \param id Product ID.
    void removeProduct(int id);
    /// \brief Clears the current cart through Checkout.
    void clearCart();
    /// \brief Applies a promo code through Checkout.
    /// \param code Promo code to apply.
    void applyPromoCode(const std::string& code);
    /// \brief Removes the active promo code.
    void removePromoCode();
    /// \brief Changes the loyalty card status.
    /// \param active True to activate the card, false to deactivate it.
    void setLoyaltyCard(bool active);

    /// \brief Completes a purchase with a simulated payment.
    /// \param card True for card payment, false for QR payment.
    /// \param approved True to approve the payment, false to decline it.
    /// \param expected Quote confirmed by the customer.
    /// \return Receipt of the completed purchase.
    /// \note Backend errors are passed back to the caller.
    Receipt completePurchase(bool card, bool approved, const Quote& expected);

    /// \brief Updates the stock of a product.
    /// \param id Product ID.
    /// \param quantity New stock in units.
    void setStock(int id, int quantity);
    /// \brief Adds a product to the catalog with its initial stock.
    /// \param product Product to add.
    /// \param quantity Initial stock in units.
    void addCatalogProduct(const Product& product, int quantity);
    /// \brief Updates the price of an existing product.
    /// \param id Product ID.
    /// \param price New price in kopecks.
    void updateProductPrice(int id, long long price);
};
