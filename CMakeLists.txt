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

# Phase 0 deliberately builds only a console scaffold. The Win32 window,
# Screen Model, Runtime, renderer, and CRT compositor belong to later phases.
add_executable(c79-crt src/main.c)
c79crt_enable_warnings(c79-crt)

include(CTest)

if(BUILD_TESTING)
    add_executable(c79crt_c11_contract_test tests/test_c11_contract.c)
    c79crt_enable_warnings(c79crt_c11_contract_test)

    add_test(
        NAME c79crt.c11_environment_contract
        COMMAND c79crt_c11_contract_test
    )
endif()
