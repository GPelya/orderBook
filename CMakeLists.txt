cmake_minimum_required(VERSION 3.20)
project(orderBook)

find_package(Boost REQUIRED COMPONENTS container)
find_package(absl REQUIRED)


set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-O3 -g -Wall -Wextra -Werror -march=native -fno-omit-frame-pointer)

add_executable(orderBook src/main.cpp)
add_executable(client src/client/client.cpp)
add_executable(server src/server/server.cpp)

target_include_directories(orderBook PRIVATE src)
target_include_directories(client PRIVATE src)
target_include_directories(server PRIVATE src)

target_link_libraries(orderBook PRIVATE Boost::container absl::flat_hash_map)
target_link_libraries(client PRIVATE Boost::container)

option(BUILD_TESTING "Build the tests" ON)

if(BUILD_TESTING)
  add_subdirectory(test)
endif()
