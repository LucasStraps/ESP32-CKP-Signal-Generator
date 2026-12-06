#include "operator_panel.h"

#include <stdio.h>

#include "button_debouncer.h"
#include "driver/gpio.h"
#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "menu_index.h"

#define LCD_COLUMNS 16
#define LCD_ROWS 2

/* How long the confirmation screen stays up. */
#define CONFIRMATION_SCREEN_MS 1000

enum { BUTTON_UP, BUTTON_DOWN, BUTTON_CONFIRM, BUTTON_COUNT };

static const char *TAG = "operator_panel";

static hd44780_handle_t s_lcd;
static gpio_num_t s_button_gpio[BUTTON_COUNT];
static button_debouncer_t s_button[BUTTON_COUNT];

/* Every screen writes whole padded lines, so nothing needs clearing and old
 * text never shows through. LCD errors are logged and otherwise ignored: a glitch on the display must
 * never stop the signal generator. */
static void show_line(uint8_t row, uint8_t column, const char *text)
{
    esp_err_t err = hd44780_set_cursor(s_lcd, column, row);
    if (err == ESP_OK) {
        err = hd44780_write_padded(s_lcd, text, (uint8_t)(LCD_COLUMNS - column));
    }
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "LCD write failed: %s", esp_err_to_name(err));
    }
}

/* Reads every button once; returns a bit per button newly pressed. */
static unsigned poll_buttons(void)
{
    unsigned pressed = 0;
    for (int i = 0; i < BUTTON_COUNT; i++) {
        const bool read_pressed = gpio_get_level(s_button_gpio[i]) == 0; /* active low */
        if (button_debouncer_update(&s_button[i], read_pressed)) {
            pressed |= 1u << i;
        }
    }
    return pressed;
}

esp_err_t operator_panel_init(const operator_panel_config_t *config)
{
    ESP_RETURN_ON_FALSE(config != NULL, ESP_ERR_INVALID_ARG, TAG, "no config");
    ESP_RETURN_ON_FALSE(s_lcd == NULL, ESP_ERR_INVALID_STATE, TAG, "already initialised");

    s_button_gpio[BUTTON_UP] = (gpio_num_t)config->up_gpio;
    s_button_gpio[BUTTON_DOWN] = (gpio_num_t)config->down_gpio;
    s_button_gpio[BUTTON_CONFIRM] = (gpio_num_t)config->confirm_gpio;

    gpio_config_t button_config = {
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    for (int i = 0; i < BUTTON_COUNT; i++) {
        button_config.pin_bit_mask |= 1ULL << s_button_gpio[i];
        button_debouncer_init(&s_button[i]);
    }
    ESP_RETURN_ON_ERROR(gpio_config(&button_config), TAG, "button GPIO setup failed");

    hd44780_config_t lcd_config = config->lcd;
    lcd_config.columns = LCD_COLUMNS;
    lcd_config.rows = LCD_ROWS;
    ESP_RETURN_ON_ERROR(hd44780_init(&lcd_config, &s_lcd), TAG, "LCD setup failed");

    ESP_LOGI(TAG, "buttons up %d, down %d, confirm %d; LCD at 0x%02x", config->up_gpio,
             config->down_gpio, config->confirm_gpio, config->lcd.i2c_address);
    return ESP_OK;
}

int operator_panel_choose_trigger_pattern(const char *const names[], int count)
{
    int selected = 0;
    show_line(0, 0, "Trigger pattern:");
    show_line(1, 0, ">");
    show_line(1, 1, names[selected]);

    TickType_t last_wake = xTaskGetTickCount();
    for (;;) {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(OPERATOR_PANEL_BUTTON_PERIOD_MS));
        const unsigned pressed = poll_buttons();
        if (pressed & (1u << BUTTON_CONFIRM)) {
            break;
        }
        const int previous = selected;
        if (pressed & (1u << BUTTON_UP)) {
            selected = menu_index_up(selected, count);
        }
        if (pressed & (1u << BUTTON_DOWN)) {
            selected = menu_index_down(selected, count);
        }
        if (selected != previous) {
            show_line(1, 1, names[selected]);
        }
    }

    ESP_LOGI(TAG, "trigger pattern \"%s\" selected", names[selected]);
    show_line(0, 0, "Selected:");
    show_line(1, 0, names[selected]);
    vTaskDelay(pdMS_TO_TICKS(CONFIRMATION_SCREEN_MS));
    return selected;
}

void operator_panel_show_running_screen(const char *name, uint32_t rpm)
{
    char rpm_line[LCD_COLUMNS + 1];
    if (rpm == 0) {
        snprintf(rpm_line, sizeof(rpm_line), "Stopped");
    } else {
        snprintf(rpm_line, sizeof(rpm_line), "%u rpm", (unsigned)rpm);
    }
    show_line(0, 0, name);
    show_line(1, 0, rpm_line);
}

bool operator_panel_button_pressed(void)
{
    return poll_buttons() != 0;
}

void operator_panel_show_message(const char *line1, const char *line2)
{
    show_line(0, 0, line1);
    show_line(1, 0, line2);
}
