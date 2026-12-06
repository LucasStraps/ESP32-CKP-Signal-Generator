/*
 * ESP32 CKP Signal Generator.
 *
 * The operator flow, in one loop and with no extra tasks:
 *   choose a trigger pattern on the Operator panel
 *   -> generate it, the RPM following the RPM knob
 *   -> any button press stops the outputs and goes back to the menu.
 *
 * At boot every trigger pattern in the catalogue is validated; invalid ones
 * are logged with their name and the reason, and left out of the menu.
 * Nothing is saved: the generator always boots into the menu.
 */
#include <stdlib.h>

#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "operator_panel.h"
#include "rpm_knob.h"
#include "sdkconfig.h"
#include "signal_generator.h"
#include "trigger_pattern.h"
#include "trigger_pattern_catalogue.h"

/* How often the RPM knob is read and the running screen refreshed while
 * generating. Both are multiples of the button period, which paces the loop. */
#define RPM_KNOB_PERIOD_MS 50
#define RUNNING_SCREEN_PERIOD_MS 300

_Static_assert(CONFIG_CKP_GPIO < 32 && CONFIG_CMP_GPIO < 32,
               "CKP and CMP must be below GPIO 32 (one register write)");
_Static_assert(CONFIG_CKP_GPIO != CONFIG_CMP_GPIO,
               "CKP and CMP must be different GPIOs");
_Static_assert(RPM_KNOB_PERIOD_MS % OPERATOR_PANEL_BUTTON_PERIOD_MS == 0 &&
                   RUNNING_SCREEN_PERIOD_MS % OPERATOR_PANEL_BUTTON_PERIOD_MS == 0,
               "periods must be multiples of the button period");

static const char *TAG = "main";

/* The valid trigger patterns, in catalogue order, and their menu names. */
static const trigger_pattern_t **s_patterns;
static const char **s_names;

/* Validates the catalogue, logging every invalid entry, and keeps the valid
 * ones for the menu. Returns how many are valid. */
static int collect_valid_trigger_patterns(void)
{
    s_patterns = calloc(trigger_pattern_catalogue_count, sizeof(*s_patterns));
    s_names = calloc(trigger_pattern_catalogue_count, sizeof(*s_names));
    if (s_patterns == NULL || s_names == NULL) {
        ESP_ERROR_CHECK(ESP_ERR_NO_MEM);
    }

    int count = 0;
    for (int i = 0; i < trigger_pattern_catalogue_count; i++) {
        const trigger_pattern_t *pattern = &trigger_pattern_catalogue[i];
        const trigger_pattern_error_t error = trigger_pattern_validate(pattern);
        if (error != TRIGGER_PATTERN_OK) {
            ESP_LOGE(TAG, "trigger pattern \"%s\" rejected: %s", trigger_pattern_name(pattern),
                     trigger_pattern_error_message(error));
            continue;
        }
        ESP_LOGI(TAG, "trigger pattern \"%s\" ok", trigger_pattern_name(pattern));
        s_patterns[count] = pattern;
        s_names[count] = trigger_pattern_name(pattern);
        count++;
    }
    return count;
}

/* Reads the RPM knob and passes a changed RPM to the signal generator.
 * Returns the knob RPM now asked for; the RPM actually generated (after the
 * trigger pattern's RPM limit) is signal_generator_rpm(). */
static uint32_t follow_rpm_knob(uint32_t rpm)
{
    uint32_t knob_rpm;
    if (rpm_knob_read(&knob_rpm) != ESP_OK || knob_rpm == rpm) {
        return rpm; /* a failed read keeps the current RPM; it is already logged */
    }
    ESP_ERROR_CHECK(signal_generator_set_rpm(knob_rpm));
    if (knob_rpm == 0) {
        ESP_LOGI(TAG, "Stopped");
    } else if (rpm == 0) {
        ESP_LOGI(TAG, "resuming at %u rpm", (unsigned)signal_generator_rpm());
    }
    return knob_rpm;
}

/* Generates the trigger pattern until any button is pressed, then drives
 * both outputs low. */
static void generate_until_button_pressed(int index)
{
    uint32_t rpm;
    if (rpm_knob_read(&rpm) != ESP_OK) {
        rpm = 0; /* start Stopped; the next read sets the RPM */
    }
    ESP_ERROR_CHECK(signal_generator_start(s_patterns[index], rpm));
    operator_panel_show_running_screen(s_names[index], signal_generator_rpm());

    int ms_since_knob = 0;
    int ms_since_screen = 0;
    TickType_t last_wake = xTaskGetTickCount();
    while (!operator_panel_button_pressed()) {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(OPERATOR_PANEL_BUTTON_PERIOD_MS));
        ms_since_knob += OPERATOR_PANEL_BUTTON_PERIOD_MS;
        ms_since_screen += OPERATOR_PANEL_BUTTON_PERIOD_MS;
        if (ms_since_knob >= RPM_KNOB_PERIOD_MS) {
            ms_since_knob = 0;
            rpm = follow_rpm_knob(rpm);
        }
        if (ms_since_screen >= RUNNING_SCREEN_PERIOD_MS) {
            ms_since_screen = 0;
            operator_panel_show_running_screen(s_names[index], signal_generator_rpm());
        }
    }

    ESP_ERROR_CHECK(signal_generator_stop());
    ESP_LOGI(TAG, "outputs stopped; back to the menu");
}

void app_main(void)
{
    const operator_panel_config_t panel = {
        .up_gpio = CONFIG_BUTTON_UP_GPIO,
        .down_gpio = CONFIG_BUTTON_DOWN_GPIO,
        .confirm_gpio = CONFIG_BUTTON_CONFIRM_GPIO,
        .lcd = {
            .sda_gpio = CONFIG_LCD_SDA_GPIO,
            .scl_gpio = CONFIG_LCD_SCL_GPIO,
            .i2c_address = CONFIG_LCD_I2C_ADDRESS,
        },
    };
    ESP_ERROR_CHECK(signal_generator_init(CONFIG_CKP_GPIO, CONFIG_CMP_GPIO));
    ESP_ERROR_CHECK(operator_panel_init(&panel));
    ESP_ERROR_CHECK(rpm_knob_init(CONFIG_RPM_KNOB_ADC2_CHANNEL, CONFIG_MAX_RPM));

    const int count = collect_valid_trigger_patterns();
    if (count == 0) {
        ESP_LOGE(TAG, "no valid trigger pattern; outputs stay low");
        operator_panel_show_message("No valid trigger", "pattern; see log");
        return;
    }

    for (;;) {
        const int chosen = operator_panel_choose_trigger_pattern(s_names, count);
        generate_until_button_pressed(chosen);
    }
}
