# PC test project for the trigger pattern module.
# Builds the module with the host C compiler, without ESP-IDF.
cmake_minimum_required(VERSION 3.16)
project(trigger_pattern_tests C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(TRIGGER_PATTERN_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../components/trigger_pattern)

add_executable(trigger_pattern_tests
    test_trigger_pattern.c
    ${TRIGGER_PATTERN_DIR}/trigger_pattern.c
    ${TRIGGER_PATTERN_DIR}/trigger_pattern_catalogue.c
)
target_include_directories(trigger_pattern_tests PRIVATE ${TRIGGER_PATTERN_DIR}/include)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(trigger_pattern_tests PRIVATE -Wall -Wextra -Werror -pedantic)
endif()

enable_testing()
add_test(NAME trigger_pattern_tests COMMAND trigger_pattern_tests)
