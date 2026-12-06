#include "trigger_pattern.h"

uint32_t trigger_pattern_step_period_ticks(const trigger_pattern_t *pattern,
                                           uint32_t rpm, uint32_t tick_hz)
{
    (void)pattern;
    (void)rpm;
    (void)tick_hz;
    return 0;
}
