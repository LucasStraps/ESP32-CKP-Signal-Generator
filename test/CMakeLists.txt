# PC test project for the pure C modules (trigger pattern, RPM knob mapping).
# Builds them with the host C compiler, without ESP-IDF.
cmake_minimum_required(VERSION 3.16)
project(ckp_generator_tests C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(TRIGGER_PATTERN_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../components/trigger_pattern)
set(RPM_KNOB_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../components/rpm_knob)

add_executable(trigger_pattern_tests
    test_trigger_pattern.c
    ${TRIGGER_PATTERN_DIR}/trigger_pattern.c
    ${TRIGGER_PATTERN_DIR}/trigger_pattern_catalogue.c
)
target_include_directories(trigger_pattern_tests PRIVATE ${TRIGGER_PATTERN_DIR}/include)

add_executable(rpm_knob_map_tests
    test_rpm_knob_map.c
    ${RPM_KNOB_DIR}/rpm_knob_map.c
)
target_include_directories(rpm_knob_map_tests PRIVATE ${RPM_KNOB_DIR}/include)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(trigger_pattern_tests PRIVATE -Wall -Wextra -Werror -pedantic)
    target_compile_options(rpm_knob_map_tests PRIVATE -Wall -Wextra -Werror -pedantic)
endif()

enable_testing()
add_test(NAME trigger_pattern_tests COMMAND trigger_pattern_tests)
add_test(NAME rpm_knob_map_tests COMMAND rpm_knob_map_tests)
