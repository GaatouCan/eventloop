cmake_minimum_required(VERSION 4.3)
project(scheduler)

set(CMAKE_CXX_STANDARD 23)

if (MSVC)
    if (CMAKE_BUILD_TYPE STREQUAL "Debug")
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDebugDLL")  # /MDd
    else()
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")       # /MD
    endif()
endif ()

if (WIN32)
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
list(APPEND CMAKE_PREFIX_PATH ${THIRD_LIBRARY_DIR}/YAML_CPP)

include(GenerateExportHeader)

if (APPLE OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(THREADS_PREFER_PTHREAD_FLAG TRUE)
    find_package(Threads REQUIRED)
endif ()

find_package(mimalloc CONFIG REQUIRED)
find_package(asio CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(OpenSSL COMPONENTS REQUIRED)
find_package(absl CONFIG REQUIRED)
find_package(yaml-cpp CONFIG REQUIRED)

add_subdirectory(common-src)
add_subdirectory(recycler-src)
add_subdirectory(pipeline-src)
add_subdirectory(eventloop-src)
add_subdirectory(network-src)
add_subdirectory(actor-src)
add_subdirectory(runtime-src)
