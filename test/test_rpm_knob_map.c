/*
 * PC tests for the RPM knob mapping, through its public interface.
 *
 * With the default 10 000 rpm maximum the running range spans readings
 * 81..4095 (4 014 counts), so one count is about 2.49 rpm.
 */
#include "rpm_knob_map.h"
#include "test_harness.h"

#define MAX_RPM 10000

static rpm_knob_map_t knob;

/* A knob already settled at the given reading. */
static void settle_at(int raw)
{
    rpm_knob_map_init(&knob, MAX_RPM);
    rpm_knob_map_update(&knob, raw);
}

static void test_knob_starts_stopped(void)
{
    rpm_knob_map_init(&knob, MAX_RPM);
    CHECK_EQ_INT(0, knob.rpm);
}

static void test_full_travel_gives_the_maximum_rpm(void)
{
    rpm_knob_map_init(&knob, MAX_RPM);
    CHECK_EQ_INT(10000, rpm_knob_map_update(&knob, 4095));
}

static void test_bottom_2_percent_of_travel_is_stopped(void)
{
    settle_at(2000);
    CHECK_EQ_INT(0, rpm_knob_map_update(&knob, 0));
    settle_at(2000);
    CHECK_EQ_INT(0, rpm_knob_map_update(&knob, 81));
}

static void test_just_above_stopped_zone_runs_at_10_rpm(void)
{
    settle_at(2000);
    /* 1 count above the Stopped zone is 2.5 rpm: never below 10 rpm. */
    CHECK_EQ_INT(10, rpm_knob_map_update(&knob, 82));
}

static void test_travel_is_linear_between_stopped_and_maximum(void)
{
    /* Halfway through the running range: 81 + 4014 / 2 = 2088. */
    rpm_knob_map_init(&knob, MAX_RPM);
    CHECK_EQ_INT(5000, rpm_knob_map_update(&knob, 2088));
}

static void test_rpm_is_rounded_to_10(void)
{
    /* (100 - 81) x 10 000 / 4 014 = 47.3 rpm. */
    rpm_knob_map_init(&knob, MAX_RPM);
    CHECK_EQ_INT(50, rpm_knob_map_update(&knob, 100));
    /* (3000 - 81) x 10 000 / 4 014 = 7 272.0 rpm. */
    rpm_knob_map_init(&knob, MAX_RPM);
    CHECK_EQ_INT(7270, rpm_knob_map_update(&knob, 3000));
}

static void test_readings_wobbling_by_a_few_counts_keep_the_rpm_steady(void)
{
    settle_at(2088); /* 5 000 rpm */
    CHECK_EQ_INT(5000, rpm_knob_map_update(&knob, 2090)); /* 5 004.98 */
    CHECK_EQ_INT(5000, rpm_knob_map_update(&knob, 2086)); /* 4 995.02 */
    CHECK_EQ_INT(5000, rpm_knob_map_update(&knob, 2092)); /* 5 009.97 */
    CHECK_EQ_INT(5000, rpm_knob_map_update(&knob, 2085)); /* 4 992.53 */
}

static void test_moving_a_full_10_rpm_changes_the_rpm(void)
{
    settle_at(2088);                                      /* 5 000 rpm */
    CHECK_EQ_INT(5010, rpm_knob_map_update(&knob, 2093)); /* 5 012.46 */
    /* Coming back a couple of counts does not toggle back to 5 000. */
    CHECK_EQ_INT(5010, rpm_knob_map_update(&knob, 2091)); /* 5 007.47 */
    CHECK_EQ_INT(5000, rpm_knob_map_update(&knob, 2088)); /* 5 000.00 */
}

static void test_knob_turned_slowly_up_reaches_the_maximum(void)
{
    rpm_knob_map_init(&knob, MAX_RPM);
    for (int raw = 0; raw <= 4095; raw++) {
        rpm_knob_map_update(&knob, raw);
    }
    CHECK_EQ_INT(10000, knob.rpm);
}

static void test_knob_turned_slowly_down_reaches_stopped(void)
{
    settle_at(4095);
    for (int raw = 4095; raw >= 0; raw--) {
        rpm_knob_map_update(&knob, raw);
    }
    CHECK_EQ_INT(0, knob.rpm);
}

static void test_leaving_stopped_needs_a_reading_clearly_above_the_zone(void)
{
    settle_at(0);
    CHECK_EQ_INT(0, rpm_knob_map_update(&knob, 82));
    CHECK_EQ_INT(0, rpm_knob_map_update(&knob, 89));
    /* (90 - 81) x 10 000 / 4 014 = 22.4 rpm. */
    CHECK_EQ_INT(20, rpm_knob_map_update(&knob, 90));
}

static void test_readings_outside_the_adc_range_are_clamped(void)
{
    rpm_knob_map_init(&knob, MAX_RPM);
    CHECK_EQ_INT(10000, rpm_knob_map_update(&knob, 5000));
    CHECK_EQ_INT(0, rpm_knob_map_update(&knob, -3));
}

static void test_maximum_rpm_follows_the_configuration(void)
{
    rpm_knob_map_init(&knob, 6000);
    CHECK_EQ_INT(6000, rpm_knob_map_update(&knob, 4095));
    rpm_knob_map_init(&knob, 6000);
    CHECK_EQ_INT(3000, rpm_knob_map_update(&knob, 2088));
}

static void test_rpm_never_exceeds_a_maximum_that_is_not_a_multiple_of_10(void)
{
    /* Full travel is exactly 10 005 rpm, which would round up to 10 010. */
    rpm_knob_map_init(&knob, 10005);
    CHECK_EQ_INT(10000, rpm_knob_map_update(&knob, 4095));
    /* Slowly up to full travel, through the hysteresis, too. */
    rpm_knob_map_init(&knob, 10005);
    for (int raw = 0; raw <= 4095; raw++) {
        CHECK(rpm_knob_map_update(&knob, raw) <= 10005);
    }
    CHECK_EQ_INT(10000, knob.rpm);
}

int main(void)
{
    RUN_TEST(test_knob_starts_stopped);
    RUN_TEST(test_full_travel_gives_the_maximum_rpm);
    RUN_TEST(test_bottom_2_percent_of_travel_is_stopped);
    RUN_TEST(test_just_above_stopped_zone_runs_at_10_rpm);
    RUN_TEST(test_travel_is_linear_between_stopped_and_maximum);
    RUN_TEST(test_rpm_is_rounded_to_10);
    RUN_TEST(test_readings_wobbling_by_a_few_counts_keep_the_rpm_steady);
    RUN_TEST(test_moving_a_full_10_rpm_changes_the_rpm);
    RUN_TEST(test_knob_turned_slowly_up_reaches_the_maximum);
    RUN_TEST(test_knob_turned_slowly_down_reaches_stopped);
    RUN_TEST(test_leaving_stopped_needs_a_reading_clearly_above_the_zone);
    RUN_TEST(test_readings_outside_the_adc_range_are_clamped);
    RUN_TEST(test_maximum_rpm_follows_the_configuration);
    RUN_TEST(test_rpm_never_exceeds_a_maximum_that_is_not_a_multiple_of_10);
    return TEST_SUMMARY();
}
