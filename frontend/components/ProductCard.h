#pragma once
#include <Wt/WContainerWidget.h>
#include <Wt/WSignal.h>
#include "../BackendSession.h"

/*!
 * \brief Displays a catalog product.
 * \author Damir Shaikhov
 * \version 1.0
 * \date 13.12.2026
 *
 * \details Shows product information, stock and a button to add the product to the cart.
 */
class ProductCard : public Wt::WContainerWidget
{

    /// \brief Signal carrying the ID of the selected product.
    Wt::Signal<int> add_requested;

public:

    /// \brief Creates a product card.
    /// \param item Product data and stock.
    explicit ProductCard(const CatalogItem& item);
    /// \brief Provides the add product signal.
    /// \return Signal carrying the product ID.
    Wt::Signal<int>& addRequested();
};
