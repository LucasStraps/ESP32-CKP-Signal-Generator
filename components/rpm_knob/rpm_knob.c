#include "rpm_knob.h"

#include "esp_adc/adc_oneshot.h"
#include "esp_check.h"
#include "esp_log.h"
#include "rpm_knob_map.h"

#define SAMPLES_PER_READ 16

static const char *TAG = "rpm_knob";

static adc_oneshot_unit_handle_t s_adc;
static adc_channel_t s_channel;
static rpm_knob_map_t s_map;

esp_err_t rpm_knob_init(int adc2_channel, uint32_t max_rpm)
{
    ESP_RETURN_ON_FALSE(s_adc == NULL, ESP_ERR_INVALID_STATE, TAG,
                        "already initialised");
    ESP_RETURN_ON_FALSE(max_rpm >= RPM_KNOB_RPM_STEP, ESP_ERR_INVALID_ARG, TAG,
                        "maximum RPM must be at least %d", RPM_KNOB_RPM_STEP);

    const adc_oneshot_unit_init_cfg_t unit_config = {.unit_id = ADC_UNIT_2};
    ESP_RETURN_ON_ERROR(adc_oneshot_new_unit(&unit_config, &s_adc), TAG,
                        "ADC2 unit init failed");

    s_channel = (adc_channel_t)adc2_channel;
    const adc_oneshot_chan_cfg_t channel_config = {
        .bitwidth = ADC_BITWIDTH_12,
        .atten = ADC_ATTEN_DB_12, /* full 0..3.3 V knob travel */
    };
    ESP_RETURN_ON_ERROR(adc_oneshot_config_channel(s_adc, s_channel, &channel_config),
                        TAG, "ADC2 channel %d config failed", adc2_channel);

    rpm_knob_map_init(&s_map, max_rpm);
    ESP_LOGI(TAG, "RPM knob on ADC2 channel %d, up to %u rpm", adc2_channel,
             (unsigned)max_rpm);
    return ESP_OK;
}

esp_err_t rpm_knob_read(uint32_t *rpm)
{
    ESP_RETURN_ON_FALSE(s_adc != NULL, ESP_ERR_INVALID_STATE, TAG, "not initialised");
    ESP_RETURN_ON_FALSE(rpm != NULL, ESP_ERR_INVALID_ARG, TAG, "no output");

    int sum = 0;
    for (int i = 0; i < SAMPLES_PER_READ; i++) {
        int raw;
        ESP_RETURN_ON_ERROR(adc_oneshot_read(s_adc, s_channel, &raw), TAG,
                            "ADC2 read failed");
        sum += raw;
    }
    *rpm = rpm_knob_map_update(&s_map, (sum + SAMPLES_PER_READ / 2) / SAMPLES_PER_READ);
    return ESP_OK;
}
