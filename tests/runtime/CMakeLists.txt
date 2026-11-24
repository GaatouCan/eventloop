add_executable(runtime_tests
    RuntimeTest.cpp
)

target_link_libraries(runtime_tests PRIVATE
    mimalloc
    uranus::runtime
    GTest::gtest_main
)

if (APPLE OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_libraries(runtime_tests PRIVATE Threads::Threads)
endif ()

if (WIN32)
    # FindOpenSSL exposes the import libraries, so its DLL directories need a separate PATH entry.
    cmake_path(GET OPENSSL_INCLUDE_DIR PARENT_PATH openssl_root)
    set_property(TARGET runtime_tests PROPERTY TEST_LAUNCHER
        "${CMAKE_COMMAND}" -E env
        --modify "PATH=path_list_prepend:${openssl_root}"
        --modify "PATH=path_list_prepend:${openssl_root}/bin"
        --modify "PATH=path_list_prepend:$<JOIN:$<TARGET_RUNTIME_DLL_DIRS:runtime_tests>,$<SEMICOLON>>"
        --
    )
endif ()

include(GoogleTest)
gtest_discover_tests(runtime_tests
    PROPERTIES TIMEOUT 15
)
