include(FetchContent)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
)

FetchContent_MakeAvailable(googletest)

add_executable(core_tests main.cpp ShopExceptionTest.cpp ProductTest.cpp CartItemTest.cpp InventoryTest.cpp CartTest.cpp DiscountTest.cpp QuantityDiscountTest.cpp PromoCodeDiscountTest.cpp LoyaltyCardDiscountTest.cpp
                PaymentResultTest.cpp PaymentTest.cpp CardPaymentTest.cpp QRPaymentTest.cpp QuoteTest.cpp ReceiptTest.cpp CheckoutTest.cpp DatabaseTest.cpp BackendIntegrationTest.cpp)

target_link_libraries(core_tests PRIVATE shop_core GTest::gtest)

copy_qt_libraries(core_tests)

include(GoogleTest)

gtest_discover_tests(core_tests)