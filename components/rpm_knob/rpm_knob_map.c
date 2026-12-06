#include "rpm_knob_map.h"

void rpm_knob_map_init(rpm_knob_map_t *map, uint32_t max_rpm)
{
    map->max_rpm = max_rpm;
    map->rpm = 0;
}

uint32_t rpm_knob_map_update(rpm_knob_map_t *map, int raw)
{
    (void)raw;
    return map->rpm;
}
