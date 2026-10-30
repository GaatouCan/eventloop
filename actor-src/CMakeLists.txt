file(GLOB_RECURSE ACTOR_SOURCE_FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/*.h
        ${CMAKE_CURRENT_SOURCE_DIR}/*.inl
        ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

if (MSVC)
    foreach(file ${ACTOR_SOURCE_FILES})
        get_filename_component(PARENT_DIR "${file}" DIRECTORY)
        string(REPLACE "${CMAKE_CURRENT_SOURCE_DIR}" "" GROUP "${PARENT_DIR}")
        string(REPLACE "/" "\\" GROUP "${GROUP}")
        set(GROUP "${GROUP}")
        source_group("${GROUP}" FILES "${file}")
    endforeach()
endif ()

add_library(actor SHARED ${ACTOR_SOURCE_FILES})
add_library(uranus::actor ALIAS actor)

generate_export_header(actor
        EXPORT_MACRO_NAME ACTOR_API
        EXPORT_FILE_NAME ${CMAKE_CURRENT_SOURCE_DIR}/include/actor/actor.export.h
)

target_compile_definitions(actor PRIVATE actor_EXPORTS)
target_include_directories(actor
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include/actor
        PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        PUBLIC $<INSTALL_INTERFACE:include>
)

target_link_libraries(actor PUBLIC recycler)
target_link_libraries(actor PUBLIC network)
target_link_libraries(actor PUBLIC eventloop)
target_link_libraries(actor PUBLIC spdlog::spdlog)

set_target_properties(actor PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output)
set_target_properties(actor PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output)
set_target_properties(actor PROPERTIES ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/output/lib)