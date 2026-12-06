# PC test project for the pure C modules (trigger pattern, RPM knob mapping,
# HD44780 text fitting, button debouncer, menu index).
# Builds them with the host C compiler, without ESP-IDF.
cmake_minimum_required(VERSION 3.16)
project(ckp_generator_tests C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(COMPONENTS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../components)
set(TRIGGER_PATTERN_DIR ${COMPONENTS_DIR}/trigger_pattern)
set(RPM_KNOB_DIR ${COMPONENTS_DIR}/rpm_knob)
set(HD44780_DIR ${COMPONENTS_DIR}/hd44780)
set(OPERATOR_PANEL_DIR ${COMPONENTS_DIR}/operator_panel)

enable_testing()

# add_pc_test(<name> <include dir> <sources...>)
function(add_pc_test name include_dir)
    add_executable(${name} ${ARGN})
    target_include_directories(${name} PRIVATE ${include_dir})
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${name} PRIVATE -Wall -Wextra -Werror -pedantic)
    endif()
    add_test(NAME ${name} COMMAND ${name})
endfunction()

add_pc_test(trigger_pattern_tests ${TRIGGER_PATTERN_DIR}/include
    test_trigger_pattern.c
    ${TRIGGER_PATTERN_DIR}/trigger_pattern.c
    ${TRIGGER_PATTERN_DIR}/trigger_pattern_catalogue.c
)

add_pc_test(rpm_knob_map_tests ${RPM_KNOB_DIR}/include
    test_rpm_knob_map.c
    ${RPM_KNOB_DIR}/rpm_knob_map.c
)

add_pc_test(hd44780_text_tests ${HD44780_DIR}/include
    test_hd44780_text.c
    ${HD44780_DIR}/hd44780_text.c
)

add_pc_test(button_debouncer_tests ${OPERATOR_PANEL_DIR}/include
    test_button_debouncer.c
    ${OPERATOR_PANEL_DIR}/button_debouncer.c
)

add_pc_test(menu_index_tests ${OPERATOR_PANEL_DIR}/include
    test_menu_index.c
    ${OPERATOR_PANEL_DIR}/menu_index.c
)
