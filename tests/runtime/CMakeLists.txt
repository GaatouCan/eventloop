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
    add_custom_command(
            TARGET runtime_tests
            POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:runtime_tests>
            $<TARGET_FILE_DIR:runtime_tests>
            COMMAND_EXPAND_LISTS
    )

    add_custom_command(
            TARGET runtime_tests
            POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${THIRD_LIBRARY_DIR}/mimalloc/bin/mimalloc-redirect.dll"
            $<TARGET_FILE_DIR:runtime_tests>
    )
endif ()

include(GoogleTest)
gtest_discover_tests(runtime_tests
    PROPERTIES TIMEOUT 15
)
