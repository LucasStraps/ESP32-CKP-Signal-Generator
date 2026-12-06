#include "trigger_pattern.h"

trigger_pattern_error_t trigger_pattern_validate(const trigger_pattern_t *pattern)
{
    (void)pattern;
    return TRIGGER_PATTERN_OK;
}

const char *trigger_pattern_error_message(trigger_pattern_error_t error)
{
    (void)error;
    return "";
}

uint32_t trigger_pattern_step_period_ticks(const trigger_pattern_t *pattern,
                                           uint32_t rpm, uint32_t tick_hz)
{
    if (rpm == 0 || pattern->total_teeth <= 0) {
        return 0;
    }
    /* One revolution takes 60 / rpm seconds and has 2 * N steps, so a step
     * lasts tick_hz * 60 / (rpm * 2N) = tick_hz * 30 / (rpm * N) ticks.
     * 64-bit arithmetic: tick_hz * 30 and rpm * N both fit without overflow. */
    uint64_t numerator = (uint64_t)tick_hz * 30u;
    uint64_t denominator = (uint64_t)rpm * (uint64_t)pattern->total_teeth;
    uint64_t ticks = numerator / denominator;
    return ticks > UINT32_MAX ? UINT32_MAX : (uint32_t)ticks;
}
