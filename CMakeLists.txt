cmake_minimum_required(VERSION 3.20)

project(
    c79_crt_front
    VERSION 2.0.0
    DESCRIPTION "C79 semantic CRT terminal frontend"
    LANGUAGES C
)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

include(GNUInstallDirs)

option(C79CRT_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(C79CRT_BUILD_LEARNING "Build the learning laboratory programs" ON)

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
    src/core/audio.c
    src/core/display.c
    src/core/input_line.c
    src/core/opcode_queue.c
    src/core/pipe_protocol.c
    src/core/pipe_v3_protocol.c
    src/core/runtime.c
    src/core/screen.c
    src/core/status.c
    src/profiles/exidy_profile.c
    src/scenes/boot_scene.c
    src/scenes/exidy_boot_scene.c
    src/scenes/reference_session.c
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
    PRIVATE user32 gdi32 winmm c79crt_pipe_v3_transport
)
c79crt_enable_warnings(c79crt_app)

set(C79CRT_SDK_CLIENT_SOURCES
    src/core/status.c
    src/ipc/win32_pipe_client.c
    src/ipc/win32_pipe_v3_client.c
)

add_library(c79crt_device_static STATIC
    src/api/device.c
    ${C79CRT_SDK_CLIENT_SOURCES}
)
target_include_directories(c79crt_device_static
    PUBLIC ${PROJECT_SOURCE_DIR}/include
)
target_link_libraries(c79crt_device_static PUBLIC c79crt_app)
set_target_properties(c79crt_device_static PROPERTIES
    OUTPUT_NAME "c79crt-static"
)
c79crt_enable_warnings(c79crt_device_static)

add_library(c79crt_device SHARED
    src/api/device.c
    ${C79CRT_SDK_CLIENT_SOURCES}
)
target_include_directories(c79crt_device
    PUBLIC ${PROJECT_SOURCE_DIR}/include
)
target_link_libraries(c79crt_device PRIVATE c79crt_app)
set_target_properties(c79crt_device PROPERTIES
    OUTPUT_NAME "c79crt"
    PREFIX ""
    WINDOWS_EXPORT_ALL_SYMBOLS TRUE
)
c79crt_enable_warnings(c79crt_device)

add_library(c79crt_ipc_client STATIC
    src/ipc/win32_pipe_client.c
)
target_include_directories(c79crt_ipc_client
    PUBLIC ${PROJECT_SOURCE_DIR}/include
)
target_link_libraries(c79crt_ipc_client PUBLIC c79crt_core)
c79crt_enable_warnings(c79crt_ipc_client)

add_library(c79crt_pipe_v3_transport STATIC
    src/ipc/win32_pipe_v3_client.c
    src/ipc/win32_pipe_v3_server.c
)
target_include_directories(c79crt_pipe_v3_transport
    PUBLIC ${PROJECT_SOURCE_DIR}/include
    PRIVATE ${PROJECT_SOURCE_DIR}/src/ipc
)
target_link_libraries(c79crt_pipe_v3_transport
    PUBLIC c79crt_core
    PRIVATE advapi32
)
c79crt_enable_warnings(c79crt_pipe_v3_transport)

add_executable(c79-crt WIN32 src/main.c)
target_link_libraries(c79-crt PRIVATE c79crt_app shell32)
c79crt_enable_warnings(c79-crt)
add_custom_command(TARGET c79-crt POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:c79-crt>/assets/audio"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${PROJECT_SOURCE_DIR}/assets/audio"
        "$<TARGET_FILE_DIR:c79-crt>/assets/audio"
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

add_executable(c79crt-v3-demo-host examples/v3_demo_host.c)
target_link_libraries(
    c79crt-v3-demo-host PRIVATE c79crt_pipe_v3_transport
)
c79crt_enable_warnings(c79crt-v3-demo-host)

include(CTest)

find_package(Python3 COMPONENTS Interpreter QUIET)
find_program(DOTNET_EXECUTABLE dotnet)
find_program(POWERSHELL_EXECUTABLE NAMES pwsh powershell)

if(BUILD_TESTING)
    add_executable(c79crt_c11_contract_test tests/test_c11_contract.c)
    target_include_directories(
        c79crt_c11_contract_test PRIVATE ${PROJECT_SOURCE_DIR}/include
    )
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

    add_executable(
        c79crt_reference_session_test tests/test_reference_session.c
    )
    target_link_libraries(c79crt_reference_session_test PRIVATE c79crt_core)
    c79crt_enable_warnings(c79crt_reference_session_test)
    add_test(
        NAME c79crt.reference_session
        COMMAND c79crt_reference_session_test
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

    add_executable(
        c79crt_pipe_v3_protocol_test tests/test_pipe_v3_protocol.c
    )
    target_link_libraries(c79crt_pipe_v3_protocol_test PRIVATE c79crt_core)
    c79crt_enable_warnings(c79crt_pipe_v3_protocol_test)
    add_test(
        NAME c79crt.pipe_v3_protocol
        COMMAND c79crt_pipe_v3_protocol_test
    )

    add_executable(
        c79crt_pipe_v3_transport_test tests/test_pipe_v3_transport.c
    )
    target_include_directories(c79crt_pipe_v3_transport_test
        PRIVATE ${PROJECT_SOURCE_DIR}/src/ipc
    )
    target_link_libraries(
        c79crt_pipe_v3_transport_test PRIVATE c79crt_pipe_v3_transport
    )
    c79crt_enable_warnings(c79crt_pipe_v3_transport_test)
    add_test(
        NAME c79crt.pipe_v3_transport
        COMMAND c79crt_pipe_v3_transport_test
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
            ${PROJECT_SOURCE_DIR}/assets/audio
    )

    add_executable(c79crt_device_api_test tests/test_device_api.c)
    target_link_libraries(c79crt_device_api_test PRIVATE c79crt_device_static)
    c79crt_enable_warnings(c79crt_device_api_test)
    add_test(NAME c79crt.device_api COMMAND c79crt_device_api_test)

    add_executable(c79crt_sdk_link_test tests/test_sdk_link.c)
    target_link_libraries(c79crt_sdk_link_test PRIVATE c79crt_device)
    c79crt_enable_warnings(c79crt_sdk_link_test)
    add_test(NAME c79crt.sdk_link_surface COMMAND c79crt_sdk_link_test)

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

    if(Python3_Interpreter_FOUND)
        add_test(
            NAME c79crt.example_python_codec
            COMMAND ${Python3_EXECUTABLE}
                ${PROJECT_SOURCE_DIR}/examples/python/c79crt_v3.py
                --self-test
        )
        if(POWERSHELL_EXECUTABLE)
            add_test(
                NAME c79crt.example_python_e2e
                COMMAND ${POWERSHELL_EXECUTABLE}
                    -NoProfile -ExecutionPolicy Bypass
                    -File ${PROJECT_SOURCE_DIR}/tests/run_language_e2e.ps1
                    -Terminal $<TARGET_FILE:c79-crt>
                    -Client python
                    -Python ${Python3_EXECUTABLE}
                    -PythonScript
                        ${PROJECT_SOURCE_DIR}/examples/python/c79crt_v3.py
            )
            set_tests_properties(
                c79crt.example_python_e2e PROPERTIES RUN_SERIAL TRUE
            )
        endif()
    endif()

    if(DOTNET_EXECUTABLE)
        add_test(
            NAME c79crt.example_csharp_codec
            COMMAND ${DOTNET_EXECUTABLE} run
                --project
                ${PROJECT_SOURCE_DIR}/examples/csharp/C79CRT.V3.Example.csproj
                -- --self-test
        )
        if(POWERSHELL_EXECUTABLE)
            add_test(
                NAME c79crt.example_csharp_e2e
                COMMAND ${POWERSHELL_EXECUTABLE}
                    -NoProfile -ExecutionPolicy Bypass
                    -File ${PROJECT_SOURCE_DIR}/tests/run_language_e2e.ps1
                    -Terminal $<TARGET_FILE:c79-crt>
                    -Client csharp
                    -Dotnet ${DOTNET_EXECUTABLE}
                    -CSharpProject
                        ${PROJECT_SOURCE_DIR}/examples/csharp/C79CRT.V3.Example.csproj
            )
            set_tests_properties(
                c79crt.example_csharp_e2e PROPERTIES RUN_SERIAL TRUE
            )
        endif()
    endif()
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

add_executable(c79crt-audio-pack tools/audio_pack.c)
c79crt_enable_warnings(c79crt-audio-pack)

add_executable(c79crt-font-viewer tools/font_viewer.c)
target_link_libraries(c79crt-font-viewer PRIVATE c79crt_render)
c79crt_enable_warnings(c79crt-font-viewer)

add_executable(c79crt-protocol-monitor tools/protocol_monitor.c)
target_link_libraries(
    c79crt-protocol-monitor PRIVATE c79crt_pipe_v3_transport
)
c79crt_enable_warnings(c79crt-protocol-monitor)

add_executable(c79crt-audio-check tools/audio_check.c)
c79crt_enable_warnings(c79crt-audio-check)

add_executable(c79crt-benchmark tools/benchmark.c)
target_link_libraries(c79crt-benchmark PRIVATE c79crt_render)
c79crt_enable_warnings(c79crt-benchmark)

if(C79CRT_BUILD_LEARNING)
    # Fixed, read-only bridge from real lesson materials to the v3 CRT device.
    # It is deliberately separate from the CRT core and accepts no commands.
    add_executable(c79crt-learning-host learning/learning_host.c)
    target_link_libraries(
        c79crt-learning-host PRIVATE c79crt_pipe_v3_transport
    )
    c79crt_enable_warnings(c79crt-learning-host)

    add_executable(c79crt-lab-screen learning/lab_screen.c)
    target_link_libraries(c79crt-lab-screen PRIVATE c79crt_core)
    c79crt_enable_warnings(c79crt-lab-screen)

    add_executable(c79crt-lab-opcode learning/lab_opcode.c)
    target_link_libraries(c79crt-lab-opcode PRIVATE c79crt_core)
    c79crt_enable_warnings(c79crt-lab-opcode)

    add_executable(c79crt-lab-runtime learning/lab_runtime.c)
    target_link_libraries(c79crt-lab-runtime PRIVATE c79crt_core)
    c79crt_enable_warnings(c79crt-lab-runtime)

    add_executable(c79crt-lab-font learning/lab_font.c)
    target_link_libraries(c79crt-lab-font PRIVATE c79crt_render)
    c79crt_enable_warnings(c79crt-lab-font)

    add_executable(c79crt-lab-render learning/lab_render.c)
    target_link_libraries(c79crt-lab-render PRIVATE c79crt_render)
    c79crt_enable_warnings(c79crt-lab-render)

    add_executable(c79crt-lab-crt learning/lab_crt.c)
    target_link_libraries(c79crt-lab-crt PRIVATE c79crt_render)
    c79crt_enable_warnings(c79crt-lab-crt)

    add_executable(c79crt-lab-dll learning/lab_dll.c)
    target_include_directories(
        c79crt-lab-dll PRIVATE ${PROJECT_SOURCE_DIR}/include
    )
    add_dependencies(c79crt-lab-dll c79crt_plugin)
    c79crt_enable_warnings(c79crt-lab-dll)

    add_executable(c79crt-lab-pipe learning/lab_pipe.c)
    target_link_libraries(c79crt-lab-pipe PRIVATE c79crt_core)
    c79crt_enable_warnings(c79crt-lab-pipe)

    if(BUILD_TESTING)
        add_test(NAME c79crt.lab_screen COMMAND c79crt-lab-screen)
        add_test(NAME c79crt.lab_opcode COMMAND c79crt-lab-opcode)
        add_test(NAME c79crt.lab_runtime COMMAND c79crt-lab-runtime)
        add_test(NAME c79crt.lab_font COMMAND c79crt-lab-font A)
        add_test(
            NAME c79crt.lab_render
            COMMAND c79crt-lab-render
                ${CMAKE_BINARY_DIR}/lab-render.bmp
        )
        add_test(
            NAME c79crt.lab_crt
            COMMAND c79crt-lab-crt ${CMAKE_BINARY_DIR}/lab-crt.bmp
        )
        add_test(
            NAME c79crt.lab_dll
            COMMAND c79crt-lab-dll $<TARGET_FILE:c79crt_plugin>
        )
        add_test(NAME c79crt.lab_pipe COMMAND c79crt-lab-pipe)
        add_test(
            NAME c79crt.learning_screen_host
            COMMAND c79crt-learning-host --verify-local
        )
        set_tests_properties(c79crt.learning_screen_host PROPERTIES
            WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        )
        add_test(
            NAME c79crt.learning_opcode_host
            COMMAND c79crt-learning-host --verify-local --lesson opcode
        )
        set_tests_properties(c79crt.learning_opcode_host PROPERTIES
            WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        )
        add_test(
            NAME c79crt.learning_runtime_host
            COMMAND c79crt-learning-host --verify-local --lesson runtime
        )
        set_tests_properties(c79crt.learning_runtime_host PROPERTIES
            WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        )
        add_test(
            NAME c79crt.learning_font_host
            COMMAND c79crt-learning-host --verify-local --lesson font
        )
        set_tests_properties(c79crt.learning_font_host PROPERTIES
            WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        )
        add_test(
            NAME c79crt.learning_render_host
            COMMAND c79crt-learning-host --verify-local --lesson render
        )
        set_tests_properties(c79crt.learning_render_host PROPERTIES
            WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        )
        add_test(
            NAME c79crt.learning_crt_host
            COMMAND c79crt-learning-host --verify-local --lesson crt
        )
        set_tests_properties(c79crt.learning_crt_host PROPERTIES
            WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        )
        add_test(
            NAME c79crt.learning_dll_host
            COMMAND c79crt-learning-host --verify-local --lesson dll
        )
        set_tests_properties(c79crt.learning_dll_host PROPERTIES
            WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        )
        add_test(
            NAME c79crt.learning_pipe_host
            COMMAND c79crt-learning-host --verify-local --lesson pipe
        )
        set_tests_properties(c79crt.learning_pipe_host PROPERTIES
            WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        )
    endif()
endif()

set(C79CRT_INSTALL_TARGETS
        c79-crt
        c79crt_device
        c79crt_device_static
        c79crt_plugin
        c79crt-plugin-host
        c79crt-pipe-send
        c79crt-v3-demo-host
        c79d
        c79crt-snapshot
        c79crt-golden
        c79crt-audio-pack
        c79crt-font-viewer
        c79crt-protocol-monitor
        c79crt-audio-check
        c79crt-benchmark
)
if(C79CRT_BUILD_LEARNING)
    list(APPEND C79CRT_INSTALL_TARGETS
        c79crt-lab-screen
        c79crt-lab-opcode
        c79crt-lab-runtime
        c79crt-lab-font
        c79crt-lab-render
        c79crt-lab-crt
        c79crt-lab-dll
        c79crt-lab-pipe
    )
endif()
install(
    TARGETS ${C79CRT_INSTALL_TARGETS}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_BINDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
install(
    DIRECTORY include/c79crt
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    FILES_MATCHING PATTERN "*.h"
)
install(FILES plugin/c79crt.plugin.json DESTINATION plugin)
install(DIRECTORY assets/audio DESTINATION assets)
install(FILES README.md CHANGELOG.md LICENSE DESTINATION .)
install(DIRECTORY docs/ DESTINATION docs)
install(DIRECTORY learning/ DESTINATION learning)
install(
    DIRECTORY examples/
    DESTINATION examples
    PATTERN "bin" EXCLUDE
    PATTERN "obj" EXCLUDE
)

set(CPACK_GENERATOR "ZIP")
set(CPACK_PACKAGE_NAME "C79CRT")
set(CPACK_PACKAGE_VENDOR "REDrighthand05")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_FILE_NAME "C79CRT-${PROJECT_VERSION}-authentic-win64")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
include(CPack)
