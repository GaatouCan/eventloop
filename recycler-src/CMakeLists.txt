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

set_target_properties(recycler PROPERTIES
        VERSION ${PROJECT_VERSION}
        SOVERSION ${PROJECT_VERSION_MAJOR}
)

if (WIN32)
    set(URANUS_MODULE_NAME recycler)
    configure_file(
            ${CMAKE_CURRENT_SOURCE_DIR}/../cmake/uranus-version.rc.in
            ${CMAKE_CURRENT_BINARY_DIR}/recycler-version.rc
            @ONLY
    )
    target_sources(recycler PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/recycler-version.rc)
endif ()

generate_export_header(recycler
        EXPORT_MACRO_NAME RECYCLER_API
        EXPORT_FILE_NAME ${CMAKE_CURRENT_SOURCE_DIR}/include/recycler/recycler.export.h
)

target_compile_definitions(recycler PRIVATE recycler_EXPORTS)
target_include_directories(recycler
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include/recycler
        PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        PUBLIC $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

#if (APPLE AND CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
#    target_compile_options(recycler PUBLIC -fexperimental-library)
#    target_link_options(recycler PUBLIC -fexperimental-library)
#endif ()

target_link_libraries(recycler PUBLIC common)
target_link_libraries(recycler PUBLIC spdlog::spdlog)

set_target_properties(recycler PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output)
set_target_properties(recycler PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output)
set_target_properties(recycler PROPERTIES ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output/lib)

install(TARGETS recycler
        EXPORT uranusTargets
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.inl"
)
