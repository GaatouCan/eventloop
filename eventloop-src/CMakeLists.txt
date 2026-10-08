file(GLOB_RECURSE EVENTLOOP_SOURCE_FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/*.h
        ${CMAKE_CURRENT_SOURCE_DIR}/*.inl
        ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

if (MSVC)
    foreach(file ${EVENTLOOP_SOURCE_FILES})
        get_filename_component(PARENT_DIR "${file}" DIRECTORY)
        string(REPLACE "${CMAKE_CURRENT_SOURCE_DIR}" "" GROUP "${PARENT_DIR}")
        string(REPLACE "/" "\\" GROUP "${GROUP}")
        set(GROUP "${GROUP}")
        source_group("${GROUP}" FILES "${file}")
    endforeach()
endif ()

add_library(eventloop INTERFACE ${EVENTLOOP_SOURCE_FILES})
add_library(uranus::eventloop ALIAS eventloop)

if (APPLE AND CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
    target_compile_options(eventloop INTERFACE -fexperimental-library)
    target_link_options(eventloop INTERFACE -fexperimental-library)
endif ()

target_link_libraries(eventloop INTERFACE common)
target_link_libraries(eventloop INTERFACE spdlog::spdlog)
target_link_libraries(eventloop INTERFACE absl::flat_hash_map)

#if (APPLE OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
#    target_link_libraries(eventloop INTERFACE Threads::Threads)
#endif ()

target_compile_features(eventloop INTERFACE cxx_std_20)
target_include_directories(eventloop
        INTERFACE $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        INTERFACE $<INSTALL_INTERFACE:include>
)
