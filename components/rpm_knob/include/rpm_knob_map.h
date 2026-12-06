/*
 * RPM knob mapping: turns an averaged ADC reading of the RPM knob into an
 * engine speed.
 *
 *  - The bottom ~2% of the knob travel is Stopped (0 rpm).
 *  - Above it the RPM rises linearly up to the maximum RPM at full travel,
 *    rounded to 10 rpm, never below 10 rpm and never above the maximum
 *    (a maximum that is not a multiple of 10 gives its multiple of 10
 *    below at full travel).
 *  - Hysteresis keeps the RPM steady when the reading wobbles: a new RPM is
 *    taken only once the reading has moved a full 10 rpm away from the
 *    current one, and leaving Stopped needs a reading clearly above the
 *    Stopped zone.
 *
 * Plain C, no ESP-IDF dependency, so it can be tested on a PC.
 */
#ifndef RPM_KNOB_MAP_H
#define RPM_KNOB_MAP_H

#include <stdint.h>

/* Full-scale reading of the 12-bit ADC. */
#define RPM_KNOB_RAW_MAX 4095

/* Readings at or below this are Stopped: 2% of the knob travel. */
#define RPM_KNOB_STOPPED_RAW_MAX (RPM_KNOB_RAW_MAX * 2 / 100)

/* Leaving Stopped needs a reading above this. */
#define RPM_KNOB_LEAVE_STOPPED_RAW (RPM_KNOB_STOPPED_RAW_MAX + 8)

#define RPM_KNOB_RPM_STEP 10

typedef struct {
    uint32_t max_rpm;
    uint32_t rpm; /* current RPM; 0 is Stopped */
} rpm_knob_map_t;

/* Starts Stopped. max_rpm must be at least 10. */
void rpm_knob_map_init(rpm_knob_map_t *map, uint32_t max_rpm);

/*
 * Feeds one averaged reading (0..RPM_KNOB_RAW_MAX; values outside are
 * clamped) and returns the RPM to generate: 0 for Stopped, otherwise a
 * multiple of 10 between 10 and the maximum RPM.
 */
uint32_t rpm_knob_map_update(rpm_knob_map_t *map, int raw);

#endif /* RPM_KNOB_MAP_H */
