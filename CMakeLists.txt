cmake_minimum_required(VERSION 3.20)
project(trading)

find_package(Boost REQUIRED COMPONENTS container)

include(FetchContent)
FetchContent_Declare(
  abseil
  GIT_REPOSITORY https://github.com/abseil/abseil-cpp.git
  GIT_TAG 20230125.3
)
FetchContent_MakeAvailable(abseil)


set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-O3)

add_executable(trading src/main.cpp)
add_executable(client src/client/client.cpp)
add_executable(server src/server/server.cpp)

target_include_directories(trading PRIVATE src)
target_include_directories(client PRIVATE src)
target_include_directories(server PRIVATE src)

target_link_libraries(trading PRIVATE Boost::container absl::flat_hash_map)
