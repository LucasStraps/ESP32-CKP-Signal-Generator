# ESP-IDF component: the Operator panel (LCD layouts and buttons).
# button_debouncer.c and menu_index.c are plain C with no ESP-IDF headers:
# the PC tests in test/ compile them directly with the host compiler.
idf_component_register(SRCS "operator_panel.c" "button_debouncer.c" "menu_index.c"
                       INCLUDE_DIRS "include"
                       REQUIRES hd44780 esp_common
                       PRIV_REQUIRES esp_driver_gpio freertos log)
