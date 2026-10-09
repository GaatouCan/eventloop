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

add_library(eventloop SHARED ${EVENTLOOP_SOURCE_FILES})
add_library(uranus::eventloop ALIAS eventloop)

generate_export_header(eventloop
        EXPORT_MACRO_NAME EVENTLOOP_API
        EXPORT_FILE_NAME ${CMAKE_CURRENT_SOURCE_DIR}/include/eventloop/eventloop.export.h
)

target_compile_definitions(eventloop PRIVATE eventloop_EXPORTS)
target_include_directories(eventloop
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include/eventloop
        PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        PUBLIC $<INSTALL_INTERFACE:include>
)

if (APPLE AND CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
    target_compile_options(eventloop PUBLIC -fexperimental-library)
    target_link_options(eventloop PUBLIC -fexperimental-library)
endif ()

target_compile_definitions(eventloop PUBLIC EVENTLOOP_SPDLOG_ACTIVE=1)

target_link_libraries(eventloop PUBLIC common)
target_link_libraries(eventloop PUBLIC spdlog::spdlog)
target_link_libraries(eventloop PUBLIC absl::flat_hash_map)

#if (APPLE OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
#    target_link_libraries(eventloop PRIVATE Threads::Threads)
#endif ()

set_target_properties(eventloop PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output)
set_target_properties(eventloop PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output)
set_target_properties(eventloop PROPERTIES ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output/lib)
