add_executable(eventloop_tests
    DefaultEventLoopTest.cpp
)

target_link_libraries(eventloop_tests PRIVATE
    uranus::eventloop
    GTest::gtest_main
)

if (APPLE OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_libraries(eventloop_tests PRIVATE Threads::Threads)
endif ()

if (WIN32)
    add_custom_command(TARGET eventloop_tests POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            $<TARGET_RUNTIME_DLLS:eventloop_tests>
            $<TARGET_FILE_DIR:eventloop_tests>
        COMMAND_EXPAND_LISTS
        VERBATIM
    )
endif ()

include(GoogleTest)
gtest_discover_tests(eventloop_tests
    PROPERTIES TIMEOUT 15
)
