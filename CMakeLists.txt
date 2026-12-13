cmake_minimum_required(VERSION 3.16)
project(TaskManagerCPP VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Без явного типа сборка шла без оптимизаций: тесты и замеры с InsertionSort на 50 000 задач
# работали в десятки раз дольше. Release по умолчанию, Debug можно задать явно.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

find_package(Threads REQUIRED)

include(FetchContent)

FetchContent_Declare(
    json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)
FetchContent_Declare(
    httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG v0.15.3
)
FetchContent_Declare(
    doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG v2.4.11
)

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
FetchContent_MakeAvailable(json httplib doctest)

add_library(task_core STATIC
    backend/src/TaskManager.cpp
    backend/src/Algorithms.cpp
    backend/src/DependencyGraph.cpp
    backend/src/Benchmark.cpp
    backend/src/Statistics.cpp
    backend/src/Server.cpp
)

target_include_directories(task_core PUBLIC backend/include)
target_link_libraries(task_core PUBLIC
    nlohmann_json::nlohmann_json
    httplib::httplib
    Threads::Threads
)

if(MSVC)
    target_compile_options(task_core PRIVATE /W4)
else()
    target_compile_options(task_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(task_server backend/src/main.cpp)
target_link_libraries(task_server PRIVATE task_core)

add_executable(task_tests
    tests/test_task_manager.cpp
    tests/test_algorithms.cpp
    tests/test_dependency_graph.cpp
    tests/test_benchmark.cpp
    tests/test_statistics.cpp
    tests/test_server.cpp
)
target_link_libraries(task_tests PRIVATE task_core doctest::doctest)
