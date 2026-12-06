#include "hd44780.h"

#include <stdbool.h>
#include <stdlib.h>

#include "driver/i2c_master.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hd44780_text.h"

/* PCF8574 backpack pins. */
#define PIN_RS 0x01
#define PIN_E 0x04
#define PIN_BACKLIGHT 0x08

/* HD44780 instructions. */
#define CMD_CLEAR 0x01
#define CMD_ENTRY_MODE_INCREMENT 0x06
#define CMD_DISPLAY_OFF 0x08
#define CMD_DISPLAY_ON_CURSOR_OFF 0x0C
#define CMD_FUNCTION_4BIT_2LINE_5X8 0x28
#define CMD_SET_DDRAM_ADDRESS 0x80

#define MAX_COLUMNS 40
#define MAX_ROWS 4
#define I2C_SPEED_HZ 100000
#define I2C_TIMEOUT_MS 50

static const char *TAG = "hd44780";

struct hd44780 {
    i2c_master_bus_handle_t bus;
    i2c_master_dev_handle_t device;
    uint8_t columns;
    uint8_t rows;
};

/* Sends the upper four bits of `nibble` to D4..D7 with one I2C transfer
 * that pulses E. `rs` selects data (true) or instruction (false). */
static esp_err_t send_nibble(hd44780_handle_t lcd, uint8_t nibble, bool rs)
{
    const uint8_t bits = (uint8_t)((nibble & 0xF0) | PIN_BACKLIGHT | (rs ? PIN_RS : 0));
    const uint8_t pulse[3] = {bits, (uint8_t)(bits | PIN_E), bits};
    return i2c_master_transmit(lcd->device, pulse, sizeof(pulse), I2C_TIMEOUT_MS);
}

/* Sends one byte as two nibbles. Each transfer lasts longer than the
 * 37 us an instruction or data write needs, so no extra wait is needed. */
static esp_err_t send_byte(hd44780_handle_t lcd, uint8_t value, bool rs)
{
    ESP_RETURN_ON_ERROR(send_nibble(lcd, value, rs), TAG, "I2C write failed");
    return send_nibble(lcd, (uint8_t)(value << 4), rs);
}

static esp_err_t command(hd44780_handle_t lcd, uint8_t instruction)
{
    return send_byte(lcd, instruction, false);
}

/* Datasheet initialisation by instruction, ending in 4-bit mode. */
static esp_err_t init_display(hd44780_handle_t lcd)
{
    vTaskDelay(pdMS_TO_TICKS(50)); /* more than 40 ms after power-up */
    ESP_RETURN_ON_ERROR(send_nibble(lcd, 0x30, false), TAG, "LCD not answering");
    esp_rom_delay_us(4500);
    ESP_RETURN_ON_ERROR(send_nibble(lcd, 0x30, false), TAG, "init failed");
    esp_rom_delay_us(150);
    ESP_RETURN_ON_ERROR(send_nibble(lcd, 0x30, false), TAG, "init failed");
    ESP_RETURN_ON_ERROR(send_nibble(lcd, 0x20, false), TAG, "init failed");

    ESP_RETURN_ON_ERROR(command(lcd, CMD_FUNCTION_4BIT_2LINE_5X8), TAG, "init failed");
    ESP_RETURN_ON_ERROR(command(lcd, CMD_DISPLAY_OFF), TAG, "init failed");
    ESP_RETURN_ON_ERROR(hd44780_clear(lcd), TAG, "init failed");
    ESP_RETURN_ON_ERROR(command(lcd, CMD_ENTRY_MODE_INCREMENT), TAG, "init failed");
    return command(lcd, CMD_DISPLAY_ON_CURSOR_OFF);
}

static void release(hd44780_handle_t lcd)
{
    if (lcd->device != NULL) {
        i2c_master_bus_rm_device(lcd->device);
    }
    if (lcd->bus != NULL) {
        i2c_del_master_bus(lcd->bus);
    }
    free(lcd);
}

esp_err_t hd44780_init(const hd44780_config_t *config, hd44780_handle_t *out)
{
    ESP_RETURN_ON_FALSE(config != NULL && out != NULL, ESP_ERR_INVALID_ARG, TAG,
                        "no config or output");
    ESP_RETURN_ON_FALSE(config->columns >= 1 && config->columns <= MAX_COLUMNS &&
                            config->rows >= 1 && config->rows <= MAX_ROWS,
                        ESP_ERR_INVALID_ARG, TAG, "unsupported size %ux%u",
                        config->columns, config->rows);

    hd44780_handle_t lcd = calloc(1, sizeof(*lcd));
    ESP_RETURN_ON_FALSE(lcd != NULL, ESP_ERR_NO_MEM, TAG, "out of memory");
    lcd->columns = config->columns;
    lcd->rows = config->rows;

    const i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = config->sda_gpio,
        .scl_io_num = config->scl_gpio,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    const i2c_device_config_t device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = config->i2c_address,
        .scl_speed_hz = I2C_SPEED_HZ,
    };

    esp_err_t err = i2c_new_master_bus(&bus_config, &lcd->bus);
    if (err == ESP_OK) {
        err = i2c_master_bus_add_device(lcd->bus, &device_config, &lcd->device);
    }
    if (err == ESP_OK) {
        err = init_display(lcd);
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "LCD at I2C address 0x%02x (SDA %d, SCL %d) failed: %s",
                 config->i2c_address, config->sda_gpio, config->scl_gpio,
                 esp_err_to_name(err));
        release(lcd);
        return err;
    }

    *out = lcd;
    return ESP_OK;
}

esp_err_t hd44780_clear(hd44780_handle_t lcd)
{
    ESP_RETURN_ON_ERROR(command(lcd, CMD_CLEAR), TAG, "clear failed");
    esp_rom_delay_us(2000); /* clear takes up to 1.52 ms */
    return ESP_OK;
}

esp_err_t hd44780_set_cursor(hd44780_handle_t lcd, uint8_t column, uint8_t row)
{
    ESP_RETURN_ON_FALSE(column < lcd->columns && row < lcd->rows, ESP_ERR_INVALID_ARG,
                        TAG, "cursor %u,%u off screen", column, row);
    /* Rows 2 and 3 continue rows 0 and 1 in display memory. */
    const uint8_t row_start[MAX_ROWS] = {0x00, 0x40, lcd->columns,
                                         (uint8_t)(0x40 + lcd->columns)};
    return command(lcd, (uint8_t)(CMD_SET_DDRAM_ADDRESS | (row_start[row] + column)));
}

esp_err_t hd44780_write(hd44780_handle_t lcd, const char *text)
{
    for (; text != NULL && *text != '\0'; text++) {
        ESP_RETURN_ON_ERROR(send_byte(lcd, (uint8_t)*text, true), TAG, "write failed");
    }
    return ESP_OK;
}

esp_err_t hd44780_write_padded(hd44780_handle_t lcd, const char *text, uint8_t width)
{
    char field[MAX_COLUMNS + 1];
    hd44780_text_fit(field, text, width < lcd->columns ? width : lcd->columns);
    return hd44780_write(lcd, field);
}
