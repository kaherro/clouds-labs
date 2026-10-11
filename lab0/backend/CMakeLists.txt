cmake_minimum_required(VERSION 3.16)
project(wishlist-backend LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(PQXX REQUIRED IMPORTED_TARGET libpqxx)

include(FetchContent)

FetchContent_Declare(nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(nlohmann_json)

FetchContent_Declare(asio
    GIT_REPOSITORY https://github.com/chriskohlhoff/asio.git
    GIT_TAG asio-1-30-2
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(asio)
set(ASIO_INCLUDE_DIR ${asio_SOURCE_DIR}/asio/include CACHE PATH "" FORCE)

FetchContent_Declare(Crow
    GIT_REPOSITORY https://github.com/CrowCpp/Crow.git
    GIT_TAG v1.2.0
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(Crow)

get_filename_component(FRONTEND_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../frontend" ABSOLUTE)

add_executable(wishlist_backend main.cpp)
target_compile_definitions(wishlist_backend PRIVATE FRONTEND_DIR="${FRONTEND_DIR}")
target_link_libraries(wishlist_backend PRIVATE
    Crow::Crow
    nlohmann_json::nlohmann_json
    PkgConfig::PQXX
    Threads::Threads)
