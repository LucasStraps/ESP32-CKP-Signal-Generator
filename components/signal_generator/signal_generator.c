#include "signal_generator.h"

#include <stdbool.h>
#include <stdio.h>

#include "driver/gpio.h"
#include "driver/gptimer.h"
#include "esp_attr.h"
#include "esp_check.h"
#include "esp_cpu.h"
#include "esp_log.h"
#include "soc/gpio_reg.h"
#include "soc/soc.h"

#define ALARM_INTERRUPT_PRIORITY 3

/* Shortest step the interrupt is trusted to time: 20 us. Faster RPMs are
 * clamped. */
#define MIN_STEP_TICKS (SIGNAL_GENERATOR_TICK_HZ / 50000u)

/* While Stopped the interrupt still fires every 1 ms to notice a new RPM,
 * so resuming takes at most 1 ms. */
#define STOPPED_POLL_TICKS (SIGNAL_GENERATOR_TICK_HZ / 1000u)

/* Delay from start to the first step, so the first alarm is in the future. */
#define FIRST_ALARM_TICKS 10u

static const char *TAG = "signal_generator";

/* Longest trigger pattern name kept for the logs; longer ones are cut. */
#define PATTERN_NAME_MAX 32

static gptimer_handle_t s_timer;
static int s_timer_core; /* core the alarm interrupt is allocated on */
static bool s_running;

/* Copy of the running trigger pattern, for the RPM limit and the logs. Its
 * name points at s_pattern_name, never at the caller's string, so the
 * caller's trigger pattern may go away after signal_generator_start(). */
static trigger_pattern_t s_pattern;
static char s_pattern_name[PATTERN_NAME_MAX];

static uint32_t s_rpm;           /* RPM asked for (0 = Stopped) */
static uint32_t s_generated_rpm; /* s_rpm after the RPM limit */
static bool s_clamped;           /* s_rpm is above the RPM limit */

/* GPIO_OUT_REG bits of CKP and CMP together, and the bits to set for each
 * step byte (indexed by TRIGGER_STEP_CKP | TRIGGER_STEP_CMP). */
static uint32_t s_output_mask;
static uint32_t s_step_outputs[4];

/* Read by the alarm interrupt. Steps, step count and next step only change
 * in signal_generator_start(), after gptimer_stop() has returned. That is
 * safe because the alarm interrupt is allocated on the core of the task that
 * called signal_generator_init(), and start and stop refuse to run on any
 * other core (see s_timer_core): an interrupt cannot run while the task does,
 * and one latched before the stop runs as soon as gptimer_stop() leaves its
 * critical section, before gptimer_stop() returns. The step period is one
 * word, written atomically, and 0 means Stopped. */
static uint8_t s_steps[TRIGGER_PATTERN_MAX_STEPS];
static int s_step_count;
static int s_next_step;
static uint8_t s_held_cmp; /* CMP level of the last step output */
static volatile uint32_t s_step_period_ticks;

/*
 * CKP and CMP change in one write of GPIO_OUT_REG (both pins are below 32),
 * so edges on the same tooth position happen at the same instant. The
 * read-modify-write is safe because nothing else in this firmware drives
 * GPIO outputs through GPIO_OUT_REG.
 */
static void IRAM_ATTR write_outputs(uint8_t step)
{
    const uint32_t out = REG_READ(GPIO_OUT_REG);
    REG_WRITE(GPIO_OUT_REG,
              (out & ~s_output_mask) |
                  s_step_outputs[step & (TRIGGER_STEP_CKP | TRIGGER_STEP_CMP)]);
}

/* Fires at the start of each step: output it, then schedule the next one
 * relative to this alarm, not to "now", so interrupt latency never adds up.
 * While Stopped it holds the engine cycle at the next step instead: CKP low,
 * CMP held, and checks again after STOPPED_POLL_TICKS. */
static bool IRAM_ATTR on_alarm(gptimer_handle_t timer,
                               const gptimer_alarm_event_data_t *edata,
                               void *user_ctx)
{
    (void)user_ctx;
    const uint32_t period = s_step_period_ticks;
    if (period == 0) {
        write_outputs(s_held_cmp);
    } else {
        const uint8_t step = s_steps[s_next_step];
        write_outputs(step);
        s_held_cmp = step & TRIGGER_STEP_CMP;
        if (++s_next_step >= s_step_count) {
            s_next_step = 0;
        }
    }
    const gptimer_alarm_config_t next_alarm = {
        .alarm_count = edata->alarm_value + (period ? period : STOPPED_POLL_TICKS),
    };
    gptimer_set_alarm_action(timer, &next_alarm);
    return false;
}

/* Makes the alarm interrupt generate s_pattern at the RPM (0 = Stopped).
 * RPMs whose step would be shorter than MIN_STEP_TICKS are clamped to the
 * RPM limit; entering and leaving the clamp is logged once each, not on
 * every RPM change. */
static void apply_rpm(uint32_t rpm)
{
    const uint32_t max_rpm =
        trigger_pattern_max_rpm(&s_pattern, SIGNAL_GENERATOR_TICK_HZ, MIN_STEP_TICKS);
    const bool clamped = rpm > max_rpm;
    if (clamped && !s_clamped) {
        ESP_LOGW(TAG, "%u rpm is too fast for \"%s\" (step under 20 us); clamped to %u rpm",
                 (unsigned)rpm, s_pattern.name, (unsigned)max_rpm);
    } else if (!clamped && s_clamped) {
        ESP_LOGI(TAG, "%u rpm is within the %u rpm limit; no longer clamped",
                 (unsigned)rpm, (unsigned)max_rpm);
    }
    s_clamped = clamped;
    s_rpm = rpm;
    s_generated_rpm = clamped ? max_rpm : rpm;
    s_step_period_ticks = trigger_pattern_step_period_ticks(
        &s_pattern, s_generated_rpm, SIGNAL_GENERATOR_TICK_HZ);
}

/* Start and stop touch what the alarm interrupt reads; see s_steps. */
static bool on_timer_core(void)
{
    return esp_cpu_get_core_id() == s_timer_core;
}

esp_err_t signal_generator_init(int ckp_gpio, int cmp_gpio)
{
    ESP_RETURN_ON_FALSE(s_timer == NULL, ESP_ERR_INVALID_STATE, TAG,
                        "already initialised");
    ESP_RETURN_ON_FALSE(ckp_gpio != cmp_gpio, ESP_ERR_INVALID_ARG, TAG,
                        "CKP and CMP must be different GPIOs");
    ESP_RETURN_ON_FALSE(ckp_gpio >= 0 && ckp_gpio < 32 &&
                            GPIO_IS_VALID_OUTPUT_GPIO(ckp_gpio),
                        ESP_ERR_INVALID_ARG, TAG,
                        "CKP GPIO %d is not an output GPIO below 32", ckp_gpio);
    ESP_RETURN_ON_FALSE(cmp_gpio >= 0 && cmp_gpio < 32 &&
                            GPIO_IS_VALID_OUTPUT_GPIO(cmp_gpio),
                        ESP_ERR_INVALID_ARG, TAG,
                        "CMP GPIO %d is not an output GPIO below 32", cmp_gpio);

    const uint32_t ckp_bit = 1u << ckp_gpio;
    const uint32_t cmp_bit = 1u << cmp_gpio;
    s_output_mask = ckp_bit | cmp_bit;
    s_step_outputs[0] = 0;
    s_step_outputs[TRIGGER_STEP_CKP] = ckp_bit;
    s_step_outputs[TRIGGER_STEP_CMP] = cmp_bit;
    s_step_outputs[TRIGGER_STEP_CKP | TRIGGER_STEP_CMP] = ckp_bit | cmp_bit;

    const gpio_config_t outputs = {
        .pin_bit_mask = (1ull << ckp_gpio) | (1ull << cmp_gpio),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&outputs), TAG, "GPIO config failed");
    write_outputs(0);

    const gptimer_config_t timer_config = {
        .clk_src = GPTIMER_CLK_SRC_DEFAULT,
        .direction = GPTIMER_COUNT_UP,
        .resolution_hz = SIGNAL_GENERATOR_TICK_HZ,
        .intr_priority = ALARM_INTERRUPT_PRIORITY,
    };
    ESP_RETURN_ON_ERROR(gptimer_new_timer(&timer_config, &s_timer), TAG,
                        "GPTimer create failed");
    /* The alarm interrupt is allocated on this core when the callbacks are
     * registered; start and stop must run here too (see s_steps). */
    s_timer_core = esp_cpu_get_core_id();
    const gptimer_event_callbacks_t callbacks = {.on_alarm = on_alarm};
    ESP_RETURN_ON_ERROR(gptimer_register_event_callbacks(s_timer, &callbacks, NULL),
                        TAG, "GPTimer callback failed");
    ESP_RETURN_ON_ERROR(gptimer_enable(s_timer), TAG, "GPTimer enable failed");

    ESP_LOGI(TAG, "CKP on GPIO %d, CMP on GPIO %d, alarm interrupt on core %d",
             ckp_gpio, cmp_gpio, s_timer_core);
    return ESP_OK;
}

esp_err_t signal_generator_start(const trigger_pattern_t *pattern, uint32_t rpm)
{
    ESP_RETURN_ON_FALSE(s_timer != NULL, ESP_ERR_INVALID_STATE, TAG, "not initialised");
    ESP_RETURN_ON_FALSE(on_timer_core(), ESP_ERR_INVALID_STATE, TAG,
                        "must run on core %d, like signal_generator_init()", s_timer_core);
    ESP_RETURN_ON_FALSE(pattern != NULL, ESP_ERR_INVALID_ARG, TAG, "no trigger pattern");

    if (s_running) {
        ESP_RETURN_ON_ERROR(signal_generator_stop(), TAG, "stop failed");
    }

    const trigger_pattern_error_t error = trigger_pattern_build_steps(pattern, s_steps);
    ESP_RETURN_ON_FALSE(error == TRIGGER_PATTERN_OK, ESP_ERR_INVALID_ARG, TAG,
                        "trigger pattern \"%s\" is invalid: %s",
                        trigger_pattern_name(pattern),
                        trigger_pattern_error_message(error));

    snprintf(s_pattern_name, sizeof(s_pattern_name), "%s", trigger_pattern_name(pattern));
    s_pattern = *pattern;
    s_pattern.name = s_pattern_name;
    s_step_count = trigger_pattern_step_count(&s_pattern);
    s_clamped = false;
    apply_rpm(rpm);

    /* The engine cycle starts at step 0 (CKP and CMP low until then); the
     * first alarm outputs it, or holds there if Stopped. */
    s_next_step = 0;
    s_held_cmp = 0;
    write_outputs(0);
    ESP_RETURN_ON_ERROR(gptimer_set_raw_count(s_timer, 0), TAG, "set count failed");
    const gptimer_alarm_config_t first_alarm = {.alarm_count = FIRST_ALARM_TICKS};
    ESP_RETURN_ON_ERROR(gptimer_set_alarm_action(s_timer, &first_alarm), TAG,
                        "set alarm failed");
    ESP_RETURN_ON_ERROR(gptimer_start(s_timer), TAG, "GPTimer start failed");
    s_running = true;

    ESP_LOGI(TAG, "generating \"%s\" at %u rpm (%u ticks per step)",
             s_pattern.name, (unsigned)s_generated_rpm,
             (unsigned)s_step_period_ticks);
    return ESP_OK;
}

esp_err_t signal_generator_set_rpm(uint32_t rpm)
{
    ESP_RETURN_ON_FALSE(s_running, ESP_ERR_INVALID_STATE, TAG, "not running");
    if (rpm == s_rpm) {
        return ESP_OK;
    }
    apply_rpm(rpm);
    return ESP_OK;
}

uint32_t signal_generator_rpm(void)
{
    return s_running ? s_generated_rpm : 0;
}

esp_err_t signal_generator_stop(void)
{
    ESP_RETURN_ON_FALSE(s_timer != NULL, ESP_ERR_INVALID_STATE, TAG, "not initialised");
    ESP_RETURN_ON_FALSE(on_timer_core(), ESP_ERR_INVALID_STATE, TAG,
                        "must run on core %d, like signal_generator_init()", s_timer_core);
    if (s_running) {
        ESP_RETURN_ON_ERROR(gptimer_stop(s_timer), TAG, "GPTimer stop failed");
        s_running = false;
    }
    write_outputs(0);
    return ESP_OK;
}
