# ESP-IDF component. rpm_knob_map.c is plain C with no ESP-IDF headers: the
# PC tests in test/ compile it directly with the host compiler. rpm_knob.c is
# the ADC adapter on top of it.
idf_component_register(SRCS "rpm_knob_map.c" "rpm_knob.c"
                       INCLUDE_DIRS "include"
                       REQUIRES esp_common
                       PRIV_REQUIRES esp_adc log)
