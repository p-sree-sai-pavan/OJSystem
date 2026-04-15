cmake_minimum_required(VERSION 3.16)
project(online_judge CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PostgreSQL REQUIRED)

# nlohmann/json (header-only, via FetchContent)
include(FetchContent)
FetchContent_Declare(json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)
FetchContent_MakeAvailable(json)

# libpqxx
find_library(PQXX_LIB pqxx REQUIRED)
find_library(PQ_LIB   pq   REQUIRED)

file(GLOB_RECURSE SOURCES "src/*.cpp")

add_executable(oj ${SOURCES})

target_include_directories(oj PRIVATE
    src/
    ${PostgreSQL_INCLUDE_DIRS}
)

target_link_libraries(oj PRIVATE
    ${PQXX_LIB} ${PQ_LIB} ${PostgreSQL_LIBRARIES}
    nlohmann_json::nlohmann_json
    pthread ssl crypto
)