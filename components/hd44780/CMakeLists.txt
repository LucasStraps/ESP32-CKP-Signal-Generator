# ESP-IDF component: reusable HD44780 driver for a PCF8574 I2C backpack.
# hd44780_text.c is plain C with no ESP-IDF headers: the PC tests in test/
# compile it directly with the host compiler.
idf_component_register(SRCS "hd44780.c" "hd44780_text.c"
                       INCLUDE_DIRS "include"
                       REQUIRES esp_common
                       PRIV_REQUIRES esp_driver_i2c esp_rom freertos log)
