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

set_target_properties(eventloop PROPERTIES
        VERSION ${PROJECT_VERSION}
        SOVERSION ${PROJECT_VERSION_MAJOR}
)

if (WIN32)
    set(URANUS_MODULE_NAME eventloop)
    configure_file(
            ${CMAKE_CURRENT_SOURCE_DIR}/../cmake/uranus-version.rc.in
            ${CMAKE_CURRENT_BINARY_DIR}/eventloop-version.rc
            @ONLY
    )
    target_sources(eventloop PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/eventloop-version.rc)
endif ()

generate_export_header(eventloop
        EXPORT_MACRO_NAME EVENTLOOP_API
        EXPORT_FILE_NAME ${CMAKE_CURRENT_SOURCE_DIR}/include/eventloop/eventloop.export.h
)

target_compile_definitions(eventloop PRIVATE eventloop_EXPORTS)
target_include_directories(eventloop
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include/eventloop
        PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        PUBLIC $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

if (APPLE AND CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
    target_compile_options(eventloop PUBLIC -fexperimental-library)
    target_link_options(eventloop PUBLIC -fexperimental-library)
endif ()

target_link_libraries(eventloop PUBLIC common)

#if (APPLE OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
#    target_link_libraries(eventloop PRIVATE Threads::Threads)
#endif ()

set_target_properties(eventloop PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output)
set_target_properties(eventloop PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output)
set_target_properties(eventloop PROPERTIES ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output/lib)

install(TARGETS eventloop
        EXPORT uranusTargets
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.inl"
)
