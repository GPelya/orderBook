# To be used to test the code
cmake_minimum_required(VERSION 3.14)

project(OrderBookTest)

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_MakeAvailable(googletest)

add_executable(
  OrderBookTest
  main.cpp
  test.cpp
)

target_link_libraries(
  OrderBookTest
  GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(OrderBookTest)
