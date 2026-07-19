cmake_minimum_required(VERSION 3.20)

project(
    c79_crt_front
    VERSION 1.0.0
    DESCRIPTION "C79 semantic CRT terminal frontend"
    LANGUAGES C
)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

include(GNUInstallDirs)

option(C79CRT_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

function(c79crt_enable_warnings target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4)
        if(C79CRT_WARNINGS_AS_ERRORS)
            target_compile_options(${target_name} PRIVATE /WX)
        endif()
    elseif(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
        if(C79CRT_WARNINGS_AS_ERRORS)
            target_compile_options(${target_name} PRIVATE -Werror)
        endif()
    endif()
endfunction()

add_library(c79crt_core STATIC
    src/adapter/c79_adapter.c
    src/core/display.c
    src/core/input_line.c
    src/core/opcode_queue.c
    src/core/pipe_protocol.c
    src/core/runtime.c
    src/core/screen.c
    src/core/status.c
    src/profiles/exidy_profile.c
    src/scenes/boot_scene.c
    src/scenes/exidy_boot_scene.c
)
target_include_directories(c79crt_core
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
        ${PROJECT_SOURCE_DIR}/src/scenes
)
c79crt_enable_warnings(c79crt_core)

add_library(c79crt_render STATIC
    src/font/bitmap_font.c
    src/font/exidy_font.c
    src/render/bmp_writer.c
    src/render/crt_compositor.c
    src/render/software_renderer.c
)
target_include_directories(c79crt_render
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)
target_link_libraries(c79crt_render PUBLIC c79crt_core)
c79crt_enable_warnings(c79crt_render)

add_library(c79crt_app STATIC
    src/app/terminal_app.c
    src/ipc/win32_pipe_server.c
    src/platform/win32_platform.c
    src/shell/test_shell.c
)
target_include_directories(c79crt_app
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
    PRIVATE
        ${PROJECT_SOURCE_DIR}/src/platform
        ${PROJECT_SOURCE_DIR}/src/ipc
        ${PROJECT_SOURCE_DIR}/src/shell
)
target_link_libraries(c79crt_app
    PUBLIC c79crt_render
    PRIVATE user32 gdi32 winmm
)
c79crt_enable_warnings(c79crt_app)

add_library(c79crt_ipc_client STATIC
    src/ipc/win32_pipe_client.c
)
target_include_directories(c79crt_ipc_client
    PUBLIC ${PROJECT_SOURCE_DIR}/include
)
target_link_libraries(c79crt_ipc_client PUBLIC c79crt_core)
c79crt_enable_warnings(c79crt_ipc_client)

add_executable(c79-crt WIN32 src/main.c)
target_link_libraries(c79-crt PRIVATE c79crt_app)
c79crt_enable_warnings(c79-crt)
add_custom_command(TARGET c79-crt POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:c79-crt>/assets/audio"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${PROJECT_SOURCE_DIR}/assets/audio/confirm_beep.wav"
        "$<TARGET_FILE_DIR:c79-crt>/assets/audio/confirm_beep.wav"
)

add_library(c79crt_plugin SHARED src/plugin/plugin_entry.c)
target_link_libraries(c79crt_plugin PRIVATE c79crt_app)
target_compile_definitions(c79crt_plugin PRIVATE C79CRT_PLUGIN_BUILD)
set_target_properties(c79crt_plugin PROPERTIES
    OUTPUT_NAME "c79crt-plugin"
    PREFIX ""
)
c79crt_enable_warnings(c79crt_plugin)

add_executable(c79crt-plugin-host examples/plugin_host.c)
target_include_directories(c79crt-plugin-host
    PRIVATE ${PROJECT_SOURCE_DIR}/include
)
c79crt_enable_warnings(c79crt-plugin-host)

add_executable(c79crt-pipe-send examples/pipe_send.c)
target_link_libraries(c79crt-pipe-send PRIVATE c79crt_ipc_client)
c79crt_enable_warnings(c79crt-pipe-send)

add_executable(c79d src/host/c79d.c)
target_link_libraries(c79d PRIVATE c79crt_ipc_client)
c79crt_enable_warnings(c79d)

include(CTest)

if(BUILD_TESTING)
    add_executable(c79crt_c11_contract_test tests/test_c11_contract.c)
    c79crt_enable_warnings(c79crt_c11_contract_test)

    add_test(
        NAME c79crt.c11_environment_contract
        COMMAND c79crt_c11_contract_test
    )

    add_executable(c79crt_screen_test tests/test_screen.c)
    target_link_libraries(c79crt_screen_test PRIVATE c79crt_core)
    c79crt_enable_warnings(c79crt_screen_test)

    add_test(
        NAME c79crt.screen_model
        COMMAND c79crt_screen_test
    )

    add_executable(c79crt_opcode_queue_test tests/test_opcode_queue.c)
    target_link_libraries(c79crt_opcode_queue_test PRIVATE c79crt_core)
    c79crt_enable_warnings(c79crt_opcode_queue_test)
    add_test(
        NAME c79crt.opcode_queue
        COMMAND c79crt_opcode_queue_test
    )

    add_executable(c79crt_runtime_test tests/test_runtime.c)
    target_link_libraries(c79crt_runtime_test PRIVATE c79crt_core)
    c79crt_enable_warnings(c79crt_runtime_test)
    add_test(
        NAME c79crt.runtime
        COMMAND c79crt_runtime_test
    )

    add_executable(c79crt_boot_scene_test tests/test_boot_scene.c)
    target_link_libraries(c79crt_boot_scene_test PRIVATE c79crt_core)
    c79crt_enable_warnings(c79crt_boot_scene_test)
    add_test(
        NAME c79crt.boot_scene
        COMMAND c79crt_boot_scene_test
    )

    add_executable(c79crt_render_test tests/test_render.c)
    target_link_libraries(c79crt_render_test PRIVATE c79crt_render)
    c79crt_enable_warnings(c79crt_render_test)
    add_test(
        NAME c79crt.render
        COMMAND c79crt_render_test
    )

    add_executable(c79crt_plugin_load_test tests/test_plugin_load.c)
    target_include_directories(c79crt_plugin_load_test
        PRIVATE ${PROJECT_SOURCE_DIR}/include
    )
    add_dependencies(c79crt_plugin_load_test c79crt_plugin)
    c79crt_enable_warnings(c79crt_plugin_load_test)
    add_test(
        NAME c79crt.plugin_abi
        COMMAND c79crt_plugin_load_test $<TARGET_FILE:c79crt_plugin>
    )

    add_executable(c79crt_pipe_protocol_test tests/test_pipe_protocol.c)
    target_link_libraries(c79crt_pipe_protocol_test PRIVATE c79crt_core)
    c79crt_enable_warnings(c79crt_pipe_protocol_test)
    add_test(
        NAME c79crt.pipe_protocol
        COMMAND c79crt_pipe_protocol_test
    )

    add_executable(c79crt_input_profile_test tests/test_input_profile.c)
    target_link_libraries(c79crt_input_profile_test PRIVATE c79crt_core)
    c79crt_enable_warnings(c79crt_input_profile_test)
    add_test(
        NAME c79crt.input_and_profile
        COMMAND c79crt_input_profile_test
    )

    add_executable(c79crt_font_audio_test tests/test_font_audio.c)
    target_link_libraries(c79crt_font_audio_test PRIVATE c79crt_render)
    c79crt_enable_warnings(c79crt_font_audio_test)
    add_test(
        NAME c79crt.font_and_audio
        COMMAND c79crt_font_audio_test
            ${PROJECT_SOURCE_DIR}/assets/audio/confirm_beep.wav
    )

    add_executable(
        c79crt_golden_test
        tests/test_golden.c
        tests/golden_scenes.c
    )
    target_include_directories(c79crt_golden_test
        PRIVATE ${PROJECT_SOURCE_DIR}/tests
    )
    target_link_libraries(c79crt_golden_test PRIVATE c79crt_render)
    c79crt_enable_warnings(c79crt_golden_test)
    add_test(
        NAME c79crt.golden_images
        COMMAND c79crt_golden_test ${PROJECT_SOURCE_DIR}/tests/golden
    )
endif()

add_executable(c79crt-snapshot tools/snapshot.c)
target_link_libraries(c79crt-snapshot PRIVATE c79crt_render)
c79crt_enable_warnings(c79crt-snapshot)

add_executable(
    c79crt-golden
    tools/golden.c
    tests/golden_scenes.c
)
target_include_directories(c79crt-golden
    PRIVATE ${PROJECT_SOURCE_DIR}/tests
)
target_link_libraries(c79crt-golden PRIVATE c79crt_render)
c79crt_enable_warnings(c79crt-golden)

install(
    TARGETS
        c79-crt
        c79crt_plugin
        c79crt-plugin-host
        c79crt-pipe-send
        c79d
        c79crt-snapshot
        c79crt-golden
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(
    DIRECTORY include/c79crt
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    FILES_MATCHING PATTERN "*.h"
)
install(FILES plugin/c79crt.plugin.json DESTINATION plugin)
install(FILES README.md DESTINATION .)
install(
    DIRECTORY docs/
    DESTINATION docs
    PATTERN "learning" EXCLUDE
)

set(CPACK_GENERATOR "ZIP")
set(CPACK_PACKAGE_NAME "C79CRT")
set(CPACK_PACKAGE_VENDOR "REDrighthand05")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_FILE_NAME "C79CRT-${PROJECT_VERSION}-win64")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
include(CPack)
