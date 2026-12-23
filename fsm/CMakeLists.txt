cmake_minimum_required(VERSION 3.16)
project(SPARK-1_fsm LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(SPARK-1_fsm STATIC
    src/fsm.c
    src/fsm_util.c
    src/fsm_standby.c
    src/fsm_preflight.c
    src/fsm_debug.c
    src/fsm_ascent.c
    src/fsm_coasting.c
    src/fsm_apogee.c
    src/fsm_descend.c
    src/fsm_touchdown.c
)

target_include_directories(SPARK-1_fsm
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(SPARK-1_fsm PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
        -std=c99
    )
endif()

# Test suite (test/) is intentionally deferred until the test framework is chosen.
