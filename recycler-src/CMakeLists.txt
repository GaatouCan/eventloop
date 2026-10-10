file(GLOB_RECURSE RECYCLER_SOURCE_FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/*.h
        ${CMAKE_CURRENT_SOURCE_DIR}/*.inl
        ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

if (MSVC)
    foreach(file ${RECYCLER_SOURCE_FILES})
        get_filename_component(PARENT_DIR "${file}" DIRECTORY)
        string(REPLACE "${CMAKE_CURRENT_SOURCE_DIR}" "" GROUP "${PARENT_DIR}")
        string(REPLACE "/" "\\" GROUP "${GROUP}")
        set(GROUP "${GROUP}")
        source_group("${GROUP}" FILES "${file}")
    endforeach()
endif ()

add_library(recycler SHARED ${RECYCLER_SOURCE_FILES})
add_library(uranus::recycler ALIAS recycler)

generate_export_header(recycler
        EXPORT_MACRO_NAME RECYCLER_API
        EXPORT_FILE_NAME ${CMAKE_CURRENT_SOURCE_DIR}/include/recycler/recycler.export.h
)

target_compile_definitions(recycler PRIVATE recycler_EXPORTS)
target_include_directories(recycler
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include/recycler
        PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        PUBLIC $<INSTALL_INTERFACE:include>
)

if (APPLE AND CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
    target_compile_options(recycler PUBLIC -fexperimental-library)
    target_link_options(recycler PUBLIC -fexperimental-library)
endif ()

target_compile_definitions(recycler PUBLIC RECYCLER_SPDLOG_ACTIVE=1)

target_link_libraries(recycler PUBLIC common)

#if (APPLE OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
#    target_link_libraries(eventloop PRIVATE Threads::Threads)
#endif ()

set_target_properties(recycler PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output)
set_target_properties(recycler PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output)
set_target_properties(recycler PROPERTIES ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output/lib)
