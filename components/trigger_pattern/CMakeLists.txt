# ESP-IDF component. Plain C with no ESP-IDF headers: the PC tests in test/
# compile trigger_pattern.c directly with the host compiler.
idf_component_register(SRCS "trigger_pattern.c"
                       INCLUDE_DIRS "include")
