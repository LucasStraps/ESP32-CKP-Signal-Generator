/*
 * HD44780 character LCD on a PCF8574 I2C backpack.
 *
 * Standard backpack mapping: P0 = RS, P1 = RW, P2 = E, P3 = backlight,
 * P4..P7 = D4..D7. The display runs in 4-bit mode and every nibble is sent
 * in one I2C transfer (data, data with E high, data with E low). Uses the
 * ESP-IDF I2C master driver.
 *
 * Not thread-safe: use one display from one task.
 */
#ifndef HD44780_H
#define HD44780_H

#include <stdint.h>

#include "esp_err.h"

typedef struct {
    int sda_gpio;
    int scl_gpio;
    uint8_t i2c_address; /* 7-bit address of the backpack, often 0x27 or 0x3F */
    uint8_t columns;     /* e.g. 16 */
    uint8_t rows;        /* 1..4 */
} hd44780_config_t;

typedef struct hd44780 *hd44780_handle_t;

/* Opens the I2C bus, initialises the display (cleared, cursor off,
 * backlight on) and returns its handle. */
esp_err_t hd44780_init(const hd44780_config_t *config, hd44780_handle_t *lcd);

/* Blanks the display and moves the cursor home. */
esp_err_t hd44780_clear(hd44780_handle_t lcd);

/* Moves the cursor to a column and row, both counted from 0. */
esp_err_t hd44780_set_cursor(hd44780_handle_t lcd, uint8_t column, uint8_t row);

/* Writes text at the cursor. */
esp_err_t hd44780_write(hd44780_handle_t lcd, const char *text);

/* Writes exactly `width` characters at the cursor: text truncated to the
 * width or padded with spaces, so old text never shows through. */
esp_err_t hd44780_write_padded(hd44780_handle_t lcd, const char *text, uint8_t width);

#endif /* HD44780_H */
