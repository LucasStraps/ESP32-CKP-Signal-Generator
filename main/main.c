/*
 * ESP32 CKP Signal Generator.
 *
 * At boot every trigger pattern in the catalogue is validated; invalid ones
 * are logged with their name and the reason, and left out. The first valid
 * trigger pattern is then generated, its RPM following the RPM knob from
 * Stopped up to the maximum RPM.
 */
#include <stddef.h>

#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "rpm_knob.h"
#include "sdkconfig.h"
#include "signal_generator.h"
#include "trigger_pattern.h"
#include "trigger_pattern_catalogue.h"

/* How often the main loop reads the RPM knob. */
#define RPM_KNOB_PERIOD_MS 50

_Static_assert(CONFIG_CKP_GPIO < 32 && CONFIG_CMP_GPIO < 32,
               "CKP and CMP must be below GPIO 32 (one register write)");
_Static_assert(CONFIG_CKP_GPIO != CONFIG_CMP_GPIO,
               "CKP and CMP must be different GPIOs");

static const char *TAG = "main";

static const char *name_of(const trigger_pattern_t *pattern)
{
    return pattern->name ? pattern->name : "(unnamed)";
}

/* Validates the catalogue, logging every invalid entry. Returns the first
 * valid trigger pattern, or NULL if there is none. */
static const trigger_pattern_t *first_valid_trigger_pattern(void)
{
    const trigger_pattern_t *first_valid = NULL;
    for (int i = 0; i < trigger_pattern_catalogue_count; i++) {
        const trigger_pattern_t *pattern = &trigger_pattern_catalogue[i];
        const trigger_pattern_error_t error = trigger_pattern_validate(pattern);
        if (error != TRIGGER_PATTERN_OK) {
            ESP_LOGE(TAG, "trigger pattern \"%s\" rejected: %s", name_of(pattern),
                     trigger_pattern_error_message(error));
            continue;
        }
        ESP_LOGI(TAG, "trigger pattern \"%s\" ok", name_of(pattern));
        if (first_valid == NULL) {
            first_valid = pattern;
        }
    }
    return first_valid;
}

void app_main(void)
{
    ESP_ERROR_CHECK(signal_generator_init(CONFIG_CKP_GPIO, CONFIG_CMP_GPIO));
    ESP_ERROR_CHECK(rpm_knob_init(CONFIG_RPM_KNOB_ADC2_CHANNEL, CONFIG_MAX_RPM));

    const trigger_pattern_t *pattern = first_valid_trigger_pattern();
    if (pattern == NULL) {
        ESP_LOGE(TAG, "no valid trigger pattern; outputs stay low");
        return;
    }

    uint32_t rpm;
    ESP_ERROR_CHECK(rpm_knob_read(&rpm));
    ESP_ERROR_CHECK(signal_generator_start(pattern, rpm));

    TickType_t last_wake = xTaskGetTickCount();
    for (;;) {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(RPM_KNOB_PERIOD_MS));
        uint32_t knob_rpm;
        if (rpm_knob_read(&knob_rpm) != ESP_OK) {
            continue; /* keep the current RPM; the error is already logged */
        }
        if (knob_rpm != rpm) {
            if (knob_rpm == 0) {
                ESP_LOGI(TAG, "Stopped");
            } else if (rpm == 0) {
                ESP_LOGI(TAG, "resuming at %u rpm", (unsigned)knob_rpm);
            }
            rpm = knob_rpm;
            ESP_ERROR_CHECK(signal_generator_set_rpm(rpm));
        }
    }
}
