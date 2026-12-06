/*
 * PC tests for the trigger pattern module, through its public interface.
 */
#include <stdint.h>
#include <string.h>

#include "test_harness.h"
#include "trigger_pattern.h"
#include "trigger_pattern_catalogue.h"

#define TIMER_10_MHZ 10000000u

/* Built-in trigger patterns, looked up in the catalogue by name. */
static const trigger_pattern_t *catalogue_entry(const char *name)
{
    for (int i = 0; i < trigger_pattern_catalogue_count; i++) {
        if (strcmp(trigger_pattern_catalogue[i].name, name) == 0) {
            return &trigger_pattern_catalogue[i];
        }
    }
    return NULL;
}

static const trigger_pattern_t *vw_ea111;
static const trigger_pattern_t *fiat_fire;

/* ---- Catalogue ----------------------------------------------------------- */

static void check_same_pattern(const trigger_pattern_t *expected,
                               const trigger_pattern_t *actual)
{
    CHECK(actual != NULL);
    if (actual == NULL) {
        return;
    }
    CHECK(strcmp(expected->name, actual->name) == 0);
    CHECK_EQ_INT(expected->total_teeth, actual->total_teeth);
    CHECK_EQ_INT(expected->missing_teeth, actual->missing_teeth);
    CHECK_EQ_INT(expected->cmp_edge_count, actual->cmp_edge_count);
    for (int i = 0; i < TRIGGER_PATTERN_MAX_CMP_EDGES; i++) {
        CHECK_EQ_INT(expected->cmp_edges[i], actual->cmp_edges[i]);
    }
}

static void test_catalogue_holds_the_two_built_in_patterns_with_v1_data(void)
{
    /* v1 syncTable: {"VW 60-2", ...} and {"Fire 60-2", ...}, renamed. */
    const trigger_pattern_t v1_vw = {
        "VW EA111 60-2", 60, 2, {14, 19, 27, 49, 57, 79, 104, 110}, 8};
    const trigger_pattern_t v1_fire = {
        "Fiat Fire 60-2", 60, 2, {8, 30, 38, 59, 68, 99}, 6};

    CHECK_EQ_INT(2, trigger_pattern_catalogue_count);
    check_same_pattern(&v1_vw, &trigger_pattern_catalogue[0]);
    check_same_pattern(&v1_fire, &trigger_pattern_catalogue[1]);
}

static void test_catalogue_has_no_sync_test_entry(void)
{
    CHECK(catalogue_entry("Sync Test") == NULL);
}

static void test_every_catalogue_entry_is_valid(void)
{
    for (int i = 0; i < trigger_pattern_catalogue_count; i++) {
        trigger_pattern_error_t error =
            trigger_pattern_validate(&trigger_pattern_catalogue[i]);
        if (error != TRIGGER_PATTERN_OK) {
            printf("  %s: %s\n", trigger_pattern_catalogue[i].name,
                   trigger_pattern_error_message(error));
        }
        CHECK_EQ_INT(TRIGGER_PATTERN_OK, error);
    }
}

/* ---- Validation ---------------------------------------------------------- */

static void check_rejected(const trigger_pattern_t *pattern,
                           trigger_pattern_error_t expected)
{
    trigger_pattern_error_t actual = trigger_pattern_validate(pattern);
    CHECK_EQ_INT(expected, actual);
    const char *message = trigger_pattern_error_message(actual);
    CHECK(message != NULL && strlen(message) > 0);
}

static void test_vw_ea111_is_valid(void)
{
    CHECK_EQ_INT(TRIGGER_PATTERN_OK, trigger_pattern_validate(vw_ea111));
}

static void test_fiat_fire_is_valid(void)
{
    CHECK_EQ_INT(TRIGGER_PATTERN_OK, trigger_pattern_validate(fiat_fire));
}

static void test_pattern_with_no_cmp_edges_is_valid(void)
{
    const trigger_pattern_t crank_only = {"Crank only", 36, 1, {0}, 0};
    CHECK_EQ_INT(TRIGGER_PATTERN_OK, trigger_pattern_validate(&crank_only));
}

static void test_limits_250_teeth_and_16_cmp_edges_are_valid(void)
{
    const trigger_pattern_t big = {
        "Big", 250, 249,
        {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 500}, 16};
    CHECK_EQ_INT(TRIGGER_PATTERN_OK, trigger_pattern_validate(&big));
}

static void test_zero_teeth_is_rejected(void)
{
    const trigger_pattern_t p = {"No teeth", 0, 0, {0}, 0};
    check_rejected(&p, TRIGGER_PATTERN_ERR_TOTAL_TEETH);
}

static void test_more_than_250_teeth_is_rejected(void)
{
    const trigger_pattern_t p = {"Too many teeth", 251, 2, {1, 2}, 2};
    check_rejected(&p, TRIGGER_PATTERN_ERR_TOTAL_TEETH);
}

static void test_missing_teeth_equal_to_total_teeth_is_rejected(void)
{
    const trigger_pattern_t p = {"All missing", 4, 4, {1, 2}, 2};
    check_rejected(&p, TRIGGER_PATTERN_ERR_MISSING_TEETH);
}

static void test_more_than_16_cmp_edges_is_rejected(void)
{
    const trigger_pattern_t p = {
        "Too many edges", 60, 2,
        {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16}, 18};
    check_rejected(&p, TRIGGER_PATTERN_ERR_TOO_MANY_CMP_EDGES);
}

static void test_cmp_edge_count_larger_than_list_is_rejected(void)
{
    const trigger_pattern_t p = {"Count too big", 60, 2, {14, 19}, 4};
    check_rejected(&p, TRIGGER_PATTERN_ERR_CMP_EDGE_COUNT);
}

static void test_cmp_edge_count_smaller_than_list_is_rejected(void)
{
    const trigger_pattern_t p = {"Count too small", 60, 2, {14, 19, 27, 49}, 2};
    check_rejected(&p, TRIGGER_PATTERN_ERR_CMP_EDGE_COUNT);
}

static void test_odd_cmp_edge_count_is_rejected(void)
{
    const trigger_pattern_t p = {"Odd edges", 60, 2, {14, 19, 27}, 3};
    check_rejected(&p, TRIGGER_PATTERN_ERR_ODD_CMP_EDGE_COUNT);
}

static void test_cmp_edge_beyond_2n_is_rejected(void)
{
    const trigger_pattern_t p = {"Edge past cycle", 60, 2, {14, 121}, 2};
    check_rejected(&p, TRIGGER_PATTERN_ERR_CMP_EDGE_OUT_OF_RANGE);
}

static void test_negative_cmp_edge_is_rejected(void)
{
    const trigger_pattern_t p = {"Negative edge", 60, 2, {-3, 19}, 2};
    check_rejected(&p, TRIGGER_PATTERN_ERR_CMP_EDGE_OUT_OF_RANGE);
}

static void test_repeated_cmp_edge_is_rejected(void)
{
    const trigger_pattern_t p = {"Repeated edge", 60, 2, {14, 19, 27, 14}, 4};
    check_rejected(&p, TRIGGER_PATTERN_ERR_CMP_EDGE_REPEATED);
}

static void test_each_validation_result_has_its_own_message(void)
{
    const trigger_pattern_error_t all[] = {
        TRIGGER_PATTERN_OK,
        TRIGGER_PATTERN_ERR_TOTAL_TEETH,
        TRIGGER_PATTERN_ERR_MISSING_TEETH,
        TRIGGER_PATTERN_ERR_TOO_MANY_CMP_EDGES,
        TRIGGER_PATTERN_ERR_CMP_EDGE_COUNT,
        TRIGGER_PATTERN_ERR_ODD_CMP_EDGE_COUNT,
        TRIGGER_PATTERN_ERR_CMP_EDGE_OUT_OF_RANGE,
        TRIGGER_PATTERN_ERR_CMP_EDGE_REPEATED,
    };
    const size_t n = sizeof all / sizeof all[0];
    for (size_t i = 0; i < n; i++) {
        const char *a = trigger_pattern_error_message(all[i]);
        CHECK(a != NULL && strlen(a) > 0);
        for (size_t j = i + 1; j < n; j++) {
            CHECK(strcmp(a, trigger_pattern_error_message(all[j])) != 0);
        }
    }
}

/* ---- Step table -------------------------------------------------------- */

#define CKP TRIGGER_STEP_CKP
#define CMP TRIGGER_STEP_CMP

static void test_step_count_is_four_steps_per_tooth(void)
{
    CHECK_EQ_INT(240, trigger_pattern_step_count(vw_ea111));
}

/*
 * 4-1 wheel, CMP edges at tooth positions 2 and 5. Engine cycle = 8 tooth
 * positions; gap at positions 4 and 8. Worked out by hand from the glossary.
 */
static void test_4_minus_1_pattern_matches_hand_checked_steps(void)
{
    const trigger_pattern_t four_minus_one = {"4-1", 4, 1, {2, 5}, 2};
    const uint8_t expected[16] = {
        CKP,       0,   /* position 1: tooth, CMP low         */
        CKP | CMP, CMP, /* position 2: tooth, CMP goes high   */
        CKP | CMP, CMP, /* position 3: tooth                  */
        CMP,       CMP, /* position 4: gap stays low          */
        CKP,       0,   /* position 5: tooth, CMP goes low    */
        CKP,       0,   /* position 6: tooth                  */
        CKP,       0,   /* position 7: tooth                  */
        0,         0,   /* position 8: gap stays low          */
    };
    uint8_t steps[TRIGGER_PATTERN_MAX_STEPS];
    memset(steps, 0xFF, sizeof steps);

    CHECK_EQ_INT(16, trigger_pattern_step_count(&four_minus_one));
    CHECK_EQ_INT(TRIGGER_PATTERN_OK,
                 trigger_pattern_build_steps(&four_minus_one, steps));
    for (int i = 0; i < 16; i++) {
        if (steps[i] != expected[i]) {
            printf("  step %d: expected 0x%02x, got 0x%02x\n", i, expected[i],
                   steps[i]);
        }
        CHECK_EQ_INT(expected[i], steps[i]);
    }
}

static void test_invalid_pattern_builds_no_steps(void)
{
    const trigger_pattern_t odd = {"Odd edges", 4, 1, {2, 5, 6}, 3};
    uint8_t steps[TRIGGER_PATTERN_MAX_STEPS];
    memset(steps, 0xAA, sizeof steps);

    CHECK_EQ_INT(TRIGGER_PATTERN_ERR_ODD_CMP_EDGE_COUNT,
                 trigger_pattern_build_steps(&odd, steps));
    for (int i = 0; i < TRIGGER_PATTERN_MAX_STEPS; i++) {
        CHECK_EQ_INT(0xAA, steps[i]);
    }
}

/* ---- Equivalence with v1 ------------------------------------------------ */

/*
 * v1's generateSignal() loop (main/main.c), re-implemented with its GPIO
 * writes and busy-wait delays replaced by an event recorder. The recorder
 * samples both output levels once per half tooth period of delay, which
 * gives v1's waveform in the same step layout as the step table.
 */
#define V1_CKP_GPIO 27
#define V1_CMP_GPIO 25
#define V1_ENGINE_CYCLES 2

static struct {
    int ckp;
    int cmp;
    uint8_t samples[V1_ENGINE_CYCLES * TRIGGER_PATTERN_MAX_STEPS];
    int sample_count;
} recorder;

static void recorder_reset(void)
{
    memset(&recorder, 0, sizeof recorder);
}

static void gpio_set_level(int gpio, int level)
{
    if (gpio == V1_CKP_GPIO) {
        recorder.ckp = level;
    } else if (gpio == V1_CMP_GPIO) {
        recorder.cmp = level;
    }
}

/* The recorded tooth period is 2 time units, so one unit is one step. */
#define V1_RECORDED_PERIOD 2

static void ets_delay_us(int units)
{
    for (int i = 0; i < units; i++) {
        recorder.samples[recorder.sample_count++] =
            (uint8_t)((recorder.ckp ? CKP : 0) | (recorder.cmp ? CMP : 0));
    }
}

/* v1 field names: syncName, totalTeeth, totalMissingTeeth, cmpTeeth, cmpCount. */
static void v1_generate_signal(const trigger_pattern_t *sync, int engine_cycles)
{
    int currentTooth = 0;
    int cmpState = 0;
    int revolutions = 2 * engine_cycles;

    while (revolutions-- > 0) { /* v1: while (generatingSignal) */
        int period = V1_RECORDED_PERIOD;
        int realTeeth = sync->total_teeth - sync->missing_teeth;

        for (int ckpTooth = 0; ckpTooth < sync->total_teeth; ckpTooth++) {
            currentTooth++;

            for (int i = 0; i < sync->cmp_edge_count; i++) {
                if (currentTooth == sync->cmp_edges[i]) {
                    cmpState = !cmpState;
                    gpio_set_level(V1_CMP_GPIO, cmpState);
                }
            }

            if (ckpTooth < realTeeth) {
                gpio_set_level(V1_CKP_GPIO, 1);
                ets_delay_us(period / 2);
                gpio_set_level(V1_CKP_GPIO, 0);
                ets_delay_us(period / 2);
            } else {
                ets_delay_us(period);
            }

            if (currentTooth >= sync->total_teeth * 2) {
                currentTooth = 0;
            }
        }
    }
}

static void check_matches_v1(const trigger_pattern_t *pattern)
{
    uint8_t steps[TRIGGER_PATTERN_MAX_STEPS];
    const int step_count = trigger_pattern_step_count(pattern);

    CHECK_EQ_INT(TRIGGER_PATTERN_OK, trigger_pattern_build_steps(pattern, steps));

    recorder_reset();
    v1_generate_signal(pattern, V1_ENGINE_CYCLES);
    CHECK_EQ_INT(V1_ENGINE_CYCLES * step_count, recorder.sample_count);

    /* Every recorded engine cycle must equal the step table. */
    int mismatches = 0;
    for (int i = 0; i < recorder.sample_count; i++) {
        if (recorder.samples[i] != steps[i % step_count]) {
            if (mismatches++ < 5) {
                printf("  %s: step %d (cycle %d): v1 0x%02x, table 0x%02x\n",
                       pattern->name, i % step_count, i / step_count,
                       recorder.samples[i], steps[i % step_count]);
            }
        }
    }
    CHECK_EQ_INT(0, mismatches);
}

static void test_vw_ea111_matches_v1_waveform(void)
{
    check_matches_v1(vw_ea111);
}

static void test_fiat_fire_matches_v1_waveform(void)
{
    check_matches_v1(fiat_fire);
}

static void test_sync_test_example_matches_v1_waveform(void)
{
    const trigger_pattern_t sync_test = {"Sync Test", 100, 4, {50, 51}, 2};
    check_matches_v1(&sync_test);
}

/* ---- Step period ------------------------------------------------------- */

static void test_60_teeth_at_1000_rpm_with_10_mhz_timer_gives_5000_ticks(void)
{
    CHECK_EQ_INT(5000, trigger_pattern_step_period_ticks(vw_ea111, 1000,
                                                         TIMER_10_MHZ));
}

static void test_step_period_at_extremes_does_not_overflow(void)
{
    const trigger_pattern_t one_tooth = {"1-0", 1, 0, {0}, 0};
    const trigger_pattern_t max_teeth = {"250-1", 250, 1, {0}, 0};

    /* Slowest: 1 tooth at 1 rpm, 30 s per step. */
    CHECK_EQ_INT(300000000u,
                 trigger_pattern_step_period_ticks(&one_tooth, 1, TIMER_10_MHZ));
    /* Fastest useful: 250 teeth at 10 000 rpm, 12 us per step. */
    CHECK_EQ_INT(120, trigger_pattern_step_period_ticks(&max_teeth, 10000,
                                                        TIMER_10_MHZ));
    /* Huge RPM: period rounds down to 0, no wrap-around. */
    CHECK_EQ_INT(0, trigger_pattern_step_period_ticks(&max_teeth, UINT32_MAX,
                                                      TIMER_10_MHZ));
    /* Huge timer frequency: result does not fit in 32 bits, saturates. */
    CHECK_EQ_INT(UINT32_MAX,
                 trigger_pattern_step_period_ticks(&one_tooth, 1, UINT32_MAX));
}

static void test_step_period_is_zero_when_stopped(void)
{
    CHECK_EQ_INT(0, trigger_pattern_step_period_ticks(vw_ea111, 0,
                                                      TIMER_10_MHZ));
}

/* ---- Fastest safe RPM ------------------------------------------------------ */

#define MIN_STEP_20_US 200u /* 20 us at 10 MHz */

static void test_60_teeth_with_20_us_minimum_step_is_safe_up_to_25000_rpm(void)
{
    /* 10 MHz x 30 / (25 000 rpm x 60 teeth) = 200 ticks exactly. */
    CHECK_EQ_INT(25000, trigger_pattern_max_rpm(vw_ea111, TIMER_10_MHZ,
                                                MIN_STEP_20_US));
    CHECK_EQ_INT(200, trigger_pattern_step_period_ticks(vw_ea111, 25000,
                                                        TIMER_10_MHZ));
    CHECK_EQ_INT(199, trigger_pattern_step_period_ticks(vw_ea111, 25001,
                                                        TIMER_10_MHZ));
}

static void test_250_teeth_with_20_us_minimum_step_is_safe_up_to_6000_rpm(void)
{
    const trigger_pattern_t many_teeth = {"250-0", 250, 0, {0}, 0};
    CHECK_EQ_INT(6000, trigger_pattern_max_rpm(&many_teeth, TIMER_10_MHZ,
                                               MIN_STEP_20_US));
}

static void test_fastest_safe_rpm_rounds_down_to_keep_the_minimum_step(void)
{
    /* 1.5e6 / 7 = 214 285.7 rpm: 214 285 still gives 200 ticks, 214 286
     * would give 199. */
    const trigger_pattern_t seven_teeth = {"7-0", 7, 0, {0}, 0};
    CHECK_EQ_INT(214285, trigger_pattern_max_rpm(&seven_teeth, TIMER_10_MHZ,
                                                 MIN_STEP_20_US));
    CHECK_EQ_INT(200, trigger_pattern_step_period_ticks(&seven_teeth, 214285,
                                                        TIMER_10_MHZ));
    CHECK_EQ_INT(199, trigger_pattern_step_period_ticks(&seven_teeth, 214286,
                                                        TIMER_10_MHZ));
}

static void test_name_is_the_trigger_pattern_name(void)
{
    const trigger_pattern_t pattern = {"VW EA111", 60, 2, {0}, 0};
    CHECK(strcmp(trigger_pattern_name(&pattern), "VW EA111") == 0);
}

static void test_name_of_an_unnamed_trigger_pattern_is_unnamed(void)
{
    const trigger_pattern_t pattern = {NULL, 60, 2, {0}, 0};
    CHECK(strcmp(trigger_pattern_name(&pattern), "(unnamed)") == 0);
}

int main(void)
{
    RUN_TEST(test_catalogue_holds_the_two_built_in_patterns_with_v1_data);
    RUN_TEST(test_catalogue_has_no_sync_test_entry);
    RUN_TEST(test_every_catalogue_entry_is_valid);

    vw_ea111 = catalogue_entry("VW EA111 60-2");
    fiat_fire = catalogue_entry("Fiat Fire 60-2");
    if (vw_ea111 == NULL || fiat_fire == NULL) {
        printf("built-in trigger patterns missing from the catalogue\n");
        return 1;
    }

    RUN_TEST(test_vw_ea111_is_valid);
    RUN_TEST(test_fiat_fire_is_valid);
    RUN_TEST(test_pattern_with_no_cmp_edges_is_valid);
    RUN_TEST(test_limits_250_teeth_and_16_cmp_edges_are_valid);
    RUN_TEST(test_zero_teeth_is_rejected);
    RUN_TEST(test_more_than_250_teeth_is_rejected);
    RUN_TEST(test_missing_teeth_equal_to_total_teeth_is_rejected);
    RUN_TEST(test_more_than_16_cmp_edges_is_rejected);
    RUN_TEST(test_cmp_edge_count_larger_than_list_is_rejected);
    RUN_TEST(test_cmp_edge_count_smaller_than_list_is_rejected);
    RUN_TEST(test_odd_cmp_edge_count_is_rejected);
    RUN_TEST(test_cmp_edge_beyond_2n_is_rejected);
    RUN_TEST(test_negative_cmp_edge_is_rejected);
    RUN_TEST(test_repeated_cmp_edge_is_rejected);
    RUN_TEST(test_each_validation_result_has_its_own_message);

    RUN_TEST(test_step_count_is_four_steps_per_tooth);
    RUN_TEST(test_4_minus_1_pattern_matches_hand_checked_steps);
    RUN_TEST(test_invalid_pattern_builds_no_steps);

    RUN_TEST(test_vw_ea111_matches_v1_waveform);
    RUN_TEST(test_fiat_fire_matches_v1_waveform);
    RUN_TEST(test_sync_test_example_matches_v1_waveform);

    RUN_TEST(test_60_teeth_at_1000_rpm_with_10_mhz_timer_gives_5000_ticks);
    RUN_TEST(test_step_period_at_extremes_does_not_overflow);
    RUN_TEST(test_step_period_is_zero_when_stopped);

    RUN_TEST(test_60_teeth_with_20_us_minimum_step_is_safe_up_to_25000_rpm);
    RUN_TEST(test_250_teeth_with_20_us_minimum_step_is_safe_up_to_6000_rpm);
    RUN_TEST(test_fastest_safe_rpm_rounds_down_to_keep_the_minimum_step);

    RUN_TEST(test_name_is_the_trigger_pattern_name);
    RUN_TEST(test_name_of_an_unnamed_trigger_pattern_is_unnamed);
    return TEST_SUMMARY();
}
