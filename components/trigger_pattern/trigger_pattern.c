#include "trigger_pattern.h"

trigger_pattern_error_t trigger_pattern_validate(const trigger_pattern_t *pattern)
{
    const int n = pattern->total_teeth;
    if (n < 1 || n > TRIGGER_PATTERN_MAX_TOTAL_TEETH) {
        return TRIGGER_PATTERN_ERR_TOTAL_TEETH;
    }
    if (pattern->missing_teeth < 0 || pattern->missing_teeth >= n) {
        return TRIGGER_PATTERN_ERR_MISSING_TEETH;
    }

    const int count = pattern->cmp_edge_count;
    if (count > TRIGGER_PATTERN_MAX_CMP_EDGES) {
        return TRIGGER_PATTERN_ERR_TOO_MANY_CMP_EDGES;
    }
    /* The list is the leading non-zero entries; anything after the first zero
     * must be zero too (unused slots of a v1-style initialiser). */
    int listed = 0;
    while (listed < TRIGGER_PATTERN_MAX_CMP_EDGES &&
           pattern->cmp_edges[listed] != 0) {
        listed++;
    }
    for (int i = listed; i < TRIGGER_PATTERN_MAX_CMP_EDGES; i++) {
        if (pattern->cmp_edges[i] != 0) {
            return TRIGGER_PATTERN_ERR_CMP_EDGE_COUNT;
        }
    }
    if (count != listed) {
        return TRIGGER_PATTERN_ERR_CMP_EDGE_COUNT;
    }
    if (count % 2 != 0) {
        return TRIGGER_PATTERN_ERR_ODD_CMP_EDGE_COUNT;
    }
    for (int i = 0; i < count; i++) {
        if (pattern->cmp_edges[i] < 1 || pattern->cmp_edges[i] > 2 * n) {
            return TRIGGER_PATTERN_ERR_CMP_EDGE_OUT_OF_RANGE;
        }
    }
    for (int i = 0; i < count; i++) {
        for (int j = i + 1; j < count; j++) {
            if (pattern->cmp_edges[i] == pattern->cmp_edges[j]) {
                return TRIGGER_PATTERN_ERR_CMP_EDGE_REPEATED;
            }
        }
    }
    return TRIGGER_PATTERN_OK;
}

const char *trigger_pattern_name(const trigger_pattern_t *pattern)
{
    return pattern->name ? pattern->name : "(unnamed)";
}

const char *trigger_pattern_error_message(trigger_pattern_error_t error)
{
    switch (error) {
    case TRIGGER_PATTERN_OK:
        return "ok";
    case TRIGGER_PATTERN_ERR_TOTAL_TEETH:
        return "total teeth must be 1..250";
    case TRIGGER_PATTERN_ERR_MISSING_TEETH:
        return "missing teeth must be 0..total teeth - 1";
    case TRIGGER_PATTERN_ERR_TOO_MANY_CMP_EDGES:
        return "more than 16 CMP edges";
    case TRIGGER_PATTERN_ERR_CMP_EDGE_COUNT:
        return "CMP edge count does not match the CMP edge list";
    case TRIGGER_PATTERN_ERR_ODD_CMP_EDGE_COUNT:
        return "CMP edge count must be even";
    case TRIGGER_PATTERN_ERR_CMP_EDGE_OUT_OF_RANGE:
        return "CMP edge outside tooth positions 1..2N";
    case TRIGGER_PATTERN_ERR_CMP_EDGE_REPEATED:
        return "CMP edge repeated";
    }
    return "unknown trigger pattern error";
}

int trigger_pattern_step_count(const trigger_pattern_t *pattern)
{
    return 4 * pattern->total_teeth;
}

static int is_cmp_edge(const trigger_pattern_t *pattern, int tooth_position)
{
    for (int i = 0; i < pattern->cmp_edge_count; i++) {
        if (pattern->cmp_edges[i] == tooth_position) {
            return 1;
        }
    }
    return 0;
}

trigger_pattern_error_t trigger_pattern_build_steps(const trigger_pattern_t *pattern,
                                                    uint8_t *steps)
{
    trigger_pattern_error_t error = trigger_pattern_validate(pattern);
    if (error != TRIGGER_PATTERN_OK) {
        return error;
    }

    const int n = pattern->total_teeth;
    const int real_teeth = n - pattern->missing_teeth;
    uint8_t cmp = 0;

    for (int position = 1; position <= 2 * n; position++) {
        if (is_cmp_edge(pattern, position)) {
            cmp ^= TRIGGER_STEP_CMP;
        }
        /* Position within its revolution, 1..N; the gap is the last M. */
        const int in_revolution = (position - 1) % n + 1;
        const uint8_t ckp = in_revolution <= real_teeth ? TRIGGER_STEP_CKP : 0;

        steps[2 * (position - 1)] = (uint8_t)(ckp | cmp);
        steps[2 * (position - 1) + 1] = cmp;
    }
    return TRIGGER_PATTERN_OK;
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

uint32_t trigger_pattern_max_rpm(const trigger_pattern_t *pattern,
                                 uint32_t tick_hz, uint32_t min_step_ticks)
{
    if (pattern->total_teeth <= 0 || min_step_ticks == 0) {
        return UINT32_MAX;
    }
    /* Largest rpm with tick_hz * 30 / (rpm * N) >= min_step_ticks, i.e.
     * rpm <= tick_hz * 30 / (N * min_step_ticks). Rounding down keeps the
     * integer step period at or above the minimum. */
    uint64_t numerator = (uint64_t)tick_hz * 30u;
    uint64_t denominator = (uint64_t)pattern->total_teeth * min_step_ticks;
    uint64_t rpm = numerator / denominator;
    return rpm > UINT32_MAX ? UINT32_MAX : (uint32_t)rpm;
}
