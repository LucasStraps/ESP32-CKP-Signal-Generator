#include "rpm_knob_map.h"

/* Readings above the Stopped zone span this many counts. */
#define RUNNING_SPAN (RPM_KNOB_RAW_MAX - RPM_KNOB_STOPPED_RAW_MAX)

void rpm_knob_map_init(rpm_knob_map_t *map, uint32_t max_rpm)
{
    map->max_rpm = max_rpm;
    map->rpm = 0;
}

uint32_t rpm_knob_map_update(rpm_knob_map_t *map, int raw)
{
    if (raw < 0) {
        raw = 0;
    } else if (raw > RPM_KNOB_RAW_MAX) {
        raw = RPM_KNOB_RAW_MAX;
    }

    const int stopped_limit = map->rpm == 0 ? RPM_KNOB_LEAVE_STOPPED_RAW
                                            : RPM_KNOB_STOPPED_RAW_MAX;
    if (raw <= stopped_limit) {
        map->rpm = 0;
        return map->rpm;
    }

    /* Exact RPM as a fraction: scaled / RUNNING_SPAN. 64-bit, so any
     * configured maximum fits. */
    const uint64_t scaled = (uint64_t)(raw - RPM_KNOB_STOPPED_RAW_MAX) * map->max_rpm;
    const uint64_t current = (uint64_t)map->rpm * RUNNING_SPAN;
    const uint64_t distance = scaled > current ? scaled - current : current - scaled;
    const uint64_t step = (uint64_t)RPM_KNOB_RPM_STEP * RUNNING_SPAN;

    /* Hysteresis: keep the current RPM until the reading is a full step
     * away from it. Leaving Stopped always takes the new reading. */
    if (map->rpm != 0 && distance < step) {
        return map->rpm;
    }

    uint32_t rpm = (uint32_t)((scaled + step / 2) / step) * RPM_KNOB_RPM_STEP;
    if (rpm > map->max_rpm) {
        /* Rounding up must not pass a maximum that is not a multiple of 10. */
        rpm = map->max_rpm / RPM_KNOB_RPM_STEP * RPM_KNOB_RPM_STEP;
    }
    if (rpm < RPM_KNOB_RPM_STEP) {
        rpm = RPM_KNOB_RPM_STEP;
    }
    map->rpm = rpm;
    return map->rpm;
}
