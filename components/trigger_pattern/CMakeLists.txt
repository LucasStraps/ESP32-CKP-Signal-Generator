# ESP-IDF component. Plain C with no ESP-IDF headers: the PC tests in test/
# compile these sources directly with the host compiler.
idf_component_register(SRCS "trigger_pattern.c" "trigger_pattern_catalogue.c"
                       INCLUDE_DIRS "include")
