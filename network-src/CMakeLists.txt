file(GLOB_RECURSE NETWORK_SOURCE_FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/*.h
        ${CMAKE_CURRENT_SOURCE_DIR}/*.inl
        ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

if (MSVC)
    foreach(file ${NETWORK_SOURCE_FILES})
        get_filename_component(PARENT_DIR "${file}" DIRECTORY)
        string(REPLACE "${CMAKE_CURRENT_SOURCE_DIR}" "" GROUP "${PARENT_DIR}")
        string(REPLACE "/" "\\" GROUP "${GROUP}")
        set(GROUP "${GROUP}")
        source_group("${GROUP}" FILES "${file}")
    endforeach()
endif ()


add_library(network SHARED ${NETWORK_SOURCE_FILES})
add_library(uranus::network ALIAS network)

set_target_properties(network PROPERTIES
        VERSION ${PROJECT_VERSION}
        SOVERSION ${PROJECT_VERSION_MAJOR}
)

if (WIN32)
    set(URANUS_MODULE_NAME network)
    configure_file(
            ${CMAKE_CURRENT_SOURCE_DIR}/../cmake/uranus-version.rc.in
            ${CMAKE_CURRENT_BINARY_DIR}/network-version.rc
            @ONLY
    )
    target_sources(network PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/network-version.rc)
endif ()

generate_export_header(network
        EXPORT_MACRO_NAME NETWORK_API
        EXPORT_FILE_NAME ${CMAKE_CURRENT_SOURCE_DIR}/include/network/network.export.h
)

target_compile_definitions(network PUBLIC ASIO_STANDALONE ASIO_HAS_CO_AWAIT)
if (WIN32)
    target_compile_definitions(network PUBLIC _WIN32_WINNT=0x0A00)
endif ()

target_compile_definitions(network PUBLIC URANUS_SSL)
target_compile_definitions(network PRIVATE network_EXPORTS)
target_include_directories(network
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include/network
        PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        PUBLIC $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

if (APPLE AND CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
    target_compile_options(network PUBLIC -fexperimental-library)
    target_link_options(network PUBLIC -fexperimental-library)
endif ()

target_link_libraries(network PUBLIC common)
target_link_libraries(network PUBLIC pipeline)
target_link_libraries(network PUBLIC asio::asio)
target_link_libraries(network PUBLIC OpenSSL::SSL OpenSSL::Crypto)

set_target_properties(network PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output)
set_target_properties(network PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output)
set_target_properties(network PROPERTIES ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output/lib)

install(TARGETS network
        EXPORT uranusTargets
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.inl"
)
