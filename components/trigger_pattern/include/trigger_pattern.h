/*
 * Trigger pattern module: the description of one engine's CKP and CMP over
 * an engine cycle, and its conversion into a waveform.
 *
 * Plain C, no ESP-IDF dependency, so it can be tested on a PC.
 */
#ifndef TRIGGER_PATTERN_H
#define TRIGGER_PATTERN_H

#include <stdint.h>

#define TRIGGER_PATTERN_MAX_CMP_EDGES 16

/*
 * Field order matches v1 so existing one-line patterns still compile:
 *   {"Name", total_teeth, missing_teeth, {CMP edges...}, cmp_edge_count}
 */
typedef struct {
    const char *name;
    int total_teeth;   /* teeth per revolution (N), missing teeth included */
    int missing_teeth; /* teeth missing in the gap (M) */
    int cmp_edges[TRIGGER_PATTERN_MAX_CMP_EDGES]; /* tooth positions 1..2N */
    int cmp_edge_count;
} trigger_pattern_t;

/*
 * Step period in timer ticks for the given RPM and timer frequency:
 * tick_hz * 30 / (rpm * total_teeth). One step is half a tooth position.
 * Returns 0 for rpm 0 (Stopped); saturates at UINT32_MAX.
 */
uint32_t trigger_pattern_step_period_ticks(const trigger_pattern_t *pattern,
                                           uint32_t rpm, uint32_t tick_hz);

#endif /* TRIGGER_PATTERN_H */
