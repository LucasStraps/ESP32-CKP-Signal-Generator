/*
 * Trigger pattern module: the description of one engine's CKP and CMP over
 * an engine cycle, and its conversion into a waveform.
 *
 * Plain C, no ESP-IDF dependency, so it can be tested on a PC.
 */
#ifndef TRIGGER_PATTERN_H
#define TRIGGER_PATTERN_H

#include <stdint.h>

#define TRIGGER_PATTERN_MAX_TOTAL_TEETH 250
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

typedef enum {
    TRIGGER_PATTERN_OK = 0,
    TRIGGER_PATTERN_ERR_TOTAL_TEETH,          /* not 1..250 */
    TRIGGER_PATTERN_ERR_MISSING_TEETH,        /* not 0..total teeth - 1 */
    TRIGGER_PATTERN_ERR_TOO_MANY_CMP_EDGES,   /* more than 16 */
    TRIGGER_PATTERN_ERR_CMP_EDGE_COUNT,       /* count does not match the list */
    TRIGGER_PATTERN_ERR_ODD_CMP_EDGE_COUNT,   /* CMP would flip phase each cycle */
    TRIGGER_PATTERN_ERR_CMP_EDGE_OUT_OF_RANGE, /* not a tooth position 1..2N */
    TRIGGER_PATTERN_ERR_CMP_EDGE_REPEATED,
} trigger_pattern_error_t;

/*
 * Checks a trigger pattern. Rules, in the order they are checked:
 * total teeth 1..250; missing teeth 0..total teeth - 1; at most 16 CMP edges;
 * the CMP edge list (the non-zero entries, which must come first) has exactly
 * cmp_edge_count entries; that count is even; every CMP edge is a tooth
 * position 1..2N; no CMP edge is repeated.
 */
trigger_pattern_error_t trigger_pattern_validate(const trigger_pattern_t *pattern);

/* Readable English message for a validation result. Never NULL. */
const char *trigger_pattern_error_message(trigger_pattern_error_t error);

/*
 * Step period in timer ticks for the given RPM and timer frequency:
 * tick_hz * 30 / (rpm * total_teeth). One step is half a tooth position.
 * Returns 0 for rpm 0 (Stopped); saturates at UINT32_MAX.
 */
uint32_t trigger_pattern_step_period_ticks(const trigger_pattern_t *pattern,
                                           uint32_t rpm, uint32_t tick_hz);

#endif /* TRIGGER_PATTERN_H */
