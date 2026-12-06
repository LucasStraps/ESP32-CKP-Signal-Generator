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

/* The trigger pattern's name for menus and logs: "(unnamed)" if it has
 * none. Never NULL. */
const char *trigger_pattern_name(const trigger_pattern_t *pattern);

/* Readable English message for a validation result. Never NULL. */
const char *trigger_pattern_error_message(trigger_pattern_error_t error);

/*
 * Waveform: one engine cycle (2N tooth positions) is split into 4N steps,
 * one per half tooth position. Step 2(p-1) is the first half of tooth
 * position p, step 2(p-1)+1 the second half. Each step is one byte holding
 * the CKP and CMP levels for that step:
 *  - tooth position 1 is the first tooth after the gap;
 *  - a tooth is high for the first half of its tooth position, low after;
 *  - the gap (positions N-M+1..N and 2N-M+1..2N) is low throughout;
 *  - CMP is low at the start of the engine cycle and changes level at the
 *    start of each tooth position listed as a CMP edge.
 */
#define TRIGGER_STEP_CKP 0x01u
#define TRIGGER_STEP_CMP 0x02u
#define TRIGGER_PATTERN_MAX_STEPS (4 * TRIGGER_PATTERN_MAX_TOTAL_TEETH)

/* Number of steps in one engine cycle: 4 x total teeth. */
int trigger_pattern_step_count(const trigger_pattern_t *pattern);

/*
 * Fills steps[0 .. step_count-1] with the waveform of one engine cycle.
 * The buffer must hold trigger_pattern_step_count() bytes
 * (TRIGGER_PATTERN_MAX_STEPS is always enough). If the trigger pattern is
 * invalid, nothing is written and the validation error is returned.
 */
trigger_pattern_error_t trigger_pattern_build_steps(const trigger_pattern_t *pattern,
                                                    uint8_t *steps);

/*
 * Step period in timer ticks for the given RPM and timer frequency:
 * tick_hz * 30 / (rpm * total_teeth). One step is half a tooth position.
 * Returns 0 for rpm 0 (Stopped); saturates at UINT32_MAX.
 */
uint32_t trigger_pattern_step_period_ticks(const trigger_pattern_t *pattern,
                                           uint32_t rpm, uint32_t tick_hz);

/*
 * Fastest RPM whose step period is still at least min_step_ticks: the
 * signal generator clamps faster RPMs to this value. Returns 0 if even
 * 1 rpm is too fast; saturates at UINT32_MAX.
 */
uint32_t trigger_pattern_max_rpm(const trigger_pattern_t *pattern,
                                 uint32_t tick_hz, uint32_t min_step_ticks);

#endif /* TRIGGER_PATTERN_H */
