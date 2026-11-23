add_executable(actor_tests
    ActorShellTest.cpp
)

target_link_libraries(actor_tests PRIVATE
    mimalloc
    uranus::actor
    GTest::gtest_main
)

if (APPLE OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_libraries(actor_tests PRIVATE Threads::Threads)
endif ()

if (WIN32)
    # FindOpenSSL exposes the import libraries, so its DLL directories need a separate PATH entry.
    cmake_path(GET OPENSSL_INCLUDE_DIR PARENT_PATH openssl_root)
    set_property(TARGET actor_tests PROPERTY TEST_LAUNCHER
        "${CMAKE_COMMAND}" -E env
        --modify "PATH=path_list_prepend:${openssl_root}"
        --modify "PATH=path_list_prepend:${openssl_root}/bin"
        --modify "PATH=path_list_prepend:$<JOIN:$<TARGET_RUNTIME_DLL_DIRS:actor_tests>,$<SEMICOLON>>"
        --
    )
endif ()

include(GoogleTest)
gtest_discover_tests(actor_tests
    PROPERTIES TIMEOUT 15
)
