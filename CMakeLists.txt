cmake_minimum_required(VERSION 3.20)

project(
    c79_crt_front
    VERSION 0.1.0
    DESCRIPTION "C79 semantic CRT terminal frontend"
    LANGUAGES C
)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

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
    src/core/display.c
    src/core/opcode_queue.c
    src/core/runtime.c
    src/core/screen.c
    src/core/status.c
    src/profiles/exidy_profile.c
)
target_include_directories(c79crt_core
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)
c79crt_enable_warnings(c79crt_core)

add_executable(c79-crt src/main.c)
target_link_libraries(c79-crt PRIVATE c79crt_core)
c79crt_enable_warnings(c79-crt)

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
endif()
