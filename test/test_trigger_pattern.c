/*
 * PC tests for the trigger pattern module, through its public interface.
 */
#include <stdint.h>

#include "test_harness.h"
#include "trigger_pattern.h"

#define TIMER_10_MHZ 10000000u

static const trigger_pattern_t sixty_minus_two = {"60-2", 60, 2, {1, 2}, 2};

static void test_60_teeth_at_1000_rpm_with_10_mhz_timer_gives_5000_ticks(void)
{
    CHECK_EQ_INT(5000, trigger_pattern_step_period_ticks(&sixty_minus_two, 1000,
                                                         TIMER_10_MHZ));
}

int main(void)
{
    RUN_TEST(test_60_teeth_at_1000_rpm_with_10_mhz_timer_gives_5000_ticks);
    return TEST_SUMMARY();
}
