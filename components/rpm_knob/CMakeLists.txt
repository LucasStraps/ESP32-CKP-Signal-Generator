# ESP-IDF component. rpm_knob_map.c is plain C with no ESP-IDF headers: the
# PC tests in test/ compile it directly with the host compiler.
idf_component_register(SRCS "rpm_knob_map.c"
                       INCLUDE_DIRS "include")
