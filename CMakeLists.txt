cmake_minimum_required(VERSION 4.3)
project(uranus VERSION 0.1.0 LANGUAGES CXX DESCRIPTION "C++ asynchronous runtime framework")

set(CMAKE_CXX_STANDARD 23)

set(URANUS_COMPANY_NAME "Uranus contributors" CACHE STRING "Company or author shown in DLL properties")
set(URANUS_COPYRIGHT "Copyright (c) 2026 Uranus contributors" CACHE STRING "Copyright shown in DLL properties")

if (MSVC)
    if (CMAKE_BUILD_TYPE STREQUAL "Debug")
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDebugDLL")  # /MDd
    else()
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")       # /MD
    endif()
endif ()

if (WIN32)
    enable_language(RC)
    option(USE_SOLUTION_FOLDERS ON)
endif ()

# Import Third Library
if (WIN32)
    set(THIRD_LIBRARY_DIR D:/library/install)
elseif (APPLE)
    set(THIRD_LIBRARY_DIR ~/Documents/library/install)
elseif (UNIX)
    set(THIRD_LIBRARY_DIR ~/文档/library/install)
endif ()

list(APPEND CMAKE_PREFIX_PATH ${THIRD_LIBRARY_DIR}/mimalloc)
list(APPEND CMAKE_PREFIX_PATH ${THIRD_LIBRARY_DIR}/spdlog)
list(APPEND CMAKE_PREFIX_PATH ${THIRD_LIBRARY_DIR}/abseil-cpp)
list(APPEND CMAKE_PREFIX_PATH ${THIRD_LIBRARY_DIR}/asio)
list(APPEND CMAKE_PREFIX_PATH ${THIRD_LIBRARY_DIR}/yaml-cpp)
list(APPEND CMAKE_PREFIX_PATH ${THIRD_LIBRARY_DIR}/nlohmann_json)
list(APPEND CMAKE_PREFIX_PATH ${THIRD_LIBRARY_DIR}/googletest)

include(GenerateExportHeader)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

if (APPLE)
    set(THREADS_PREFER_PTHREAD_FLAG TRUE)

    find_package(Threads REQUIRED)
elseif (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(THREADS_PREFER_PTHREAD_FLAG TRUE)
    set(CMAKE_INSTALL_RPATH "$ORIGIN")
    set(CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE)

    find_package(Threads REQUIRED)
endif ()

find_package(mimalloc CONFIG REQUIRED)
find_package(asio CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(OpenSSL COMPONENTS REQUIRED)
find_package(absl CONFIG REQUIRED)
find_package(yaml-cpp CONFIG REQUIRED)

include(CTest)
if (BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
endif ()

add_subdirectory(common-src)
add_subdirectory(pipeline-src)
add_subdirectory(eventloop-src)
add_subdirectory(network-src)
add_subdirectory(actor-src)
add_subdirectory(runtime-src)

if (BUILD_TESTING)
    add_subdirectory(tests/eventloop)
    add_subdirectory(tests/runtime)
endif ()

# Configure (Debug; Windows installation prefix):
# cmake -S . -B .debug_build -DCMAKE_BUILD_TYPE=Debug -DCMAKE_INSTALL_PREFIX=D:/library/install/uranus
# Build and install all libraries:
# cmake --build .debug_build --target install --config Debug
