idf_component_register(SRCS "signal_generator.c"
                       INCLUDE_DIRS "include"
                       REQUIRES trigger_pattern
                       PRIV_REQUIRES esp_driver_gptimer esp_driver_gpio log)
