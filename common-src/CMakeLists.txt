file(GLOB_RECURSE COMMON_SOURCE_FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/*.h
        ${CMAKE_CURRENT_SOURCE_DIR}/*.inl
        ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

if (MSVC)
    foreach(file ${COMMON_SOURCE_FILES})
        get_filename_component(PARENT_DIR "${file}" DIRECTORY)
        string(REPLACE "${CMAKE_CURRENT_SOURCE_DIR}" "" GROUP "${PARENT_DIR}")
        string(REPLACE "/" "\\" GROUP "${GROUP}")
        set(GROUP "${GROUP}")
        source_group("${GROUP}" FILES "${file}")
    endforeach()
endif ()

add_library(common SHARED ${COMMON_SOURCE_FILES})
add_library(uranus::common ALIAS common)

set_target_properties(common PROPERTIES
        VERSION ${PROJECT_VERSION}
        SOVERSION ${PROJECT_VERSION_MAJOR}
)

if (WIN32)
    set(URANUS_MODULE_NAME common)
    configure_file(
            ${CMAKE_CURRENT_SOURCE_DIR}/../cmake/uranus-version.rc.in
            ${CMAKE_CURRENT_BINARY_DIR}/common-version.rc
            @ONLY
    )
    target_sources(common PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/common-version.rc)
endif ()

generate_export_header(common
        EXPORT_MACRO_NAME COMMON_API
        EXPORT_FILE_NAME ${CMAKE_CURRENT_SOURCE_DIR}/include/common/common.export.h
)

target_compile_definitions(common PRIVATE common_EXPORTS)
if (WIN32)
    # Prevent windows.h from including Winsock 1 before Asio includes Winsock 2.
    target_compile_definitions(common PUBLIC WIN32_LEAN_AND_MEAN)
endif ()
target_include_directories(common
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include/common
        PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        PUBLIC $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_link_libraries(common PUBLIC mimalloc)
target_link_libraries(common PUBLIC spdlog::spdlog)
target_link_libraries(common PUBLIC absl::flat_hash_map)
target_link_libraries(common PUBLIC absl::cleanup)

target_compile_definitions(common PUBLIC RECYCLER_SPDLOG_ACTIVE=1)

set_target_properties(common PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output)
set_target_properties(common PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output)
set_target_properties(common PROPERTIES ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output/lib)

install(TARGETS common
        EXPORT uranusTargets
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.inl"
)
