file(GLOB_RECURSE RUNTIME_SOURCE_FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/include/*.h
        ${CMAKE_CURRENT_SOURCE_DIR}/include/*.inl
        ${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp)

if (MSVC)
    foreach(file ${RUNTIME_SOURCE_FILES})
        get_filename_component(PARENT_DIR "${file}" DIRECTORY)
        string(REPLACE "${CMAKE_CURRENT_SOURCE_DIR}" "" GROUP "${PARENT_DIR}")
        string(REPLACE "/" "\\" GROUP "${GROUP}")
        set(GROUP "${GROUP}")
        source_group("${GROUP}" FILES "${file}")
    endforeach()
endif ()

add_library(runtime SHARED ${RUNTIME_SOURCE_FILES})
add_library(uranus::runtime ALIAS runtime)

set_target_properties(runtime PROPERTIES
        VERSION ${PROJECT_VERSION}
        SOVERSION ${PROJECT_VERSION_MAJOR}
)

if (WIN32)
    set(URANUS_MODULE_NAME runtime)
    configure_file(
            ${CMAKE_CURRENT_SOURCE_DIR}/../cmake/uranus-version.rc.in
            ${CMAKE_CURRENT_BINARY_DIR}/runtime-version.rc
            @ONLY
    )
    target_sources(runtime PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/runtime-version.rc)
elseif (UNIX AND NOT APPLE)
    set(CMAKE_INSTALL_RPATH "$ORIGIN")
    set(CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE)
endif ()

generate_export_header(runtime
        EXPORT_MACRO_NAME RUNTIME_API
        EXPORT_FILE_NAME ${CMAKE_CURRENT_SOURCE_DIR}/include/runtime/runtime.export.h
)

target_compile_features(runtime INTERFACE cxx_std_20)
target_include_directories(runtime
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include/runtime
        PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        PUBLIC $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_link_libraries(runtime PUBLIC actor)
target_link_libraries(runtime PUBLIC spdlog::spdlog)
target_link_libraries(runtime PUBLIC yaml-cpp::yaml-cpp)
target_link_libraries(runtime PUBLIC absl::flags absl::flags_parse)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    # GCC 编译器
    target_compile_options(runtime PUBLIC $<$<CXX_COMPILER_ID:GNU>:--param=destructive-interference-size=64>)
endif()

set_target_properties(runtime PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output)
set_target_properties(runtime PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output)
set_target_properties(runtime PROPERTIES ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output/lib)

install(TARGETS runtime
        EXPORT uranusTargets
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
        FILES_MATCHING PATTERN "*.h" PATTERN "*.inl"
)

set(URANUS_INSTALL_CMAKEDIR ${CMAKE_INSTALL_LIBDIR}/cmake/uranus)
configure_package_config_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/../cmake/uranusConfig.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/uranusConfig.cmake
        INSTALL_DESTINATION ${URANUS_INSTALL_CMAKEDIR}
)
install(EXPORT uranusTargets
        NAMESPACE uranus::
        DESTINATION ${URANUS_INSTALL_CMAKEDIR}
)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/uranusConfig.cmake
        DESTINATION ${URANUS_INSTALL_CMAKEDIR}
)