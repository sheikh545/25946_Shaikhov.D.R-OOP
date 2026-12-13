cmake_minimum_required(VERSION 3.14 FATAL_ERROR)

project(AutomatedCheckout LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Sql)

function(copy_qt_libraries target)
    if(WIN32)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:Qt6::Core>" "$<TARGET_FILE_DIR:${target}>"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:Qt6::Sql>" "$<TARGET_FILE_DIR:${target}>"
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${target}>/sqldrivers"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:Qt6::QSQLiteDriverPlugin>" "$<TARGET_FILE_DIR:${target}>/sqldrivers"
            VERBATIM
        )
    endif()
endfunction()

add_library(shop_core STATIC core/Product.cpp core/CartItem.cpp core/Inventory.cpp core/Cart.cpp discounts/Discount.cpp discounts/QuantityDiscount.cpp discounts/PromoCodeDiscount.cpp discounts/LoyaltyCardDiscount.cpp
            payments/Payment.cpp payments/QRPayment.cpp payments/CardPayment.cpp checkout/Checkout.cpp checkout/Receipt.cpp database/Database.cpp)

if(MSVC)
    target_compile_options(shop_core PUBLIC /utf-8)
endif()

target_include_directories(shop_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core ${CMAKE_CURRENT_SOURCE_DIR}/discounts ${CMAKE_CURRENT_SOURCE_DIR}/payments ${CMAKE_CURRENT_SOURCE_DIR}/checkout ${CMAKE_CURRENT_SOURCE_DIR}/database)

target_link_libraries(shop_core PUBLIC Qt6::Core Qt6::Sql)

add_executable(result main.cpp)

target_link_libraries(result PRIVATE shop_core)

copy_qt_libraries(result)

option(BUILD_TESTS "Build GoogleTests" ON)

if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

option(BUILD_FRONTEND "Build Wt frontend" OFF)

if(BUILD_FRONTEND)
    find_package(wt CONFIG REQUIRED)
    find_package(Threads REQUIRED)
    find_package(Qt6 REQUIRED COMPONENTS Gui)

    add_executable(nsu_market frontend/main.cpp frontend/ShopApplication.cpp frontend/BackendSession.cpp frontend/pages/WelcomePage.cpp frontend/pages/CatalogPage.cpp frontend/pages/OrderPage.cpp frontend/pages/PaymentPage.cpp 
        frontend/pages/SuccessPage.cpp frontend/pages/ReceiptPage.cpp frontend/pages/AdminPage.cpp frontend/components/ProductCard.cpp frontend/components/CartPanel.cpp frontend/utils/ReceiptPdfExporter.cpp)

    target_link_libraries(nsu_market PRIVATE shop_core Wt::Wt Wt::HTTP Threads::Threads Qt6::Gui)
    target_compile_definitions(nsu_market PRIVATE QT_NO_KEYWORDS)
    copy_qt_libraries(nsu_market)

    if(WIN32)
        add_custom_command(TARGET nsu_market POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:Qt6::Gui>" "$<TARGET_FILE_DIR:nsu_market>" VERBATIM )
        if(TARGET Qt6::QWindowsIntegrationPlugin)
            add_custom_command(TARGET nsu_market POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:nsu_market>/platforms"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:Qt6::QWindowsIntegrationPlugin>" "$<TARGET_FILE_DIR:nsu_market>/platforms"
                VERBATIM
            )
        endif()
    endif()
endif()
