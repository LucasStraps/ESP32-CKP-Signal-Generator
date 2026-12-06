/*
 * PC tests for button debouncing, through its public interface: one read
 * every 10 ms; a press counts after three stable reads and only once.
 */
#include <stdbool.h>

#include "button_debouncer.h"
#include "test_harness.h"

static button_debouncer_t button;

/* Feeds `reads` identical reads and returns how many presses were reported. */
static int feed(bool pressed, int reads)
{
    int presses = 0;
    for (int i = 0; i < reads; i++) {
        presses += button_debouncer_update(&button, pressed) ? 1 : 0;
    }
    return presses;
}

static void test_press_counts_on_the_third_stable_read(void)
{
    button_debouncer_init(&button);
    CHECK(!button_debouncer_update(&button, true));
    CHECK(!button_debouncer_update(&button, true));
    CHECK(button_debouncer_update(&button, true));
}

static void test_holding_a_button_counts_once(void)
{
    button_debouncer_init(&button);
    CHECK_EQ_INT(1, feed(true, 100));
}

static void test_bouncing_contact_does_not_count(void)
{
    button_debouncer_init(&button);
    int presses = 0;
    for (int i = 0; i < 20; i++) {
        presses += feed(true, 2);
        presses += feed(false, 1);
    }
    CHECK_EQ_INT(0, presses);
}

static void test_bounce_while_pressing_still_counts_once(void)
{
    button_debouncer_init(&button);
    int presses = feed(true, 1) + feed(false, 1) + feed(true, 2) + feed(false, 1);
    presses += feed(true, 10);
    CHECK_EQ_INT(1, presses);
}

static void test_bounce_on_release_does_not_count_again(void)
{
    button_debouncer_init(&button);
    int presses = feed(true, 5);
    presses += feed(false, 1) + feed(true, 1) + feed(false, 2) + feed(true, 2);
    CHECK_EQ_INT(1, presses);
}

static void test_second_press_after_release_counts_again(void)
{
    button_debouncer_init(&button);
    int presses = feed(true, 5) + feed(false, 5) + feed(true, 5);
    CHECK_EQ_INT(2, presses);
}

static void test_button_released_at_start_reports_nothing(void)
{
    button_debouncer_init(&button);
    CHECK_EQ_INT(0, feed(false, 50));
}

int main(void)
{
    RUN_TEST(test_press_counts_on_the_third_stable_read);
    RUN_TEST(test_holding_a_button_counts_once);
    RUN_TEST(test_bouncing_contact_does_not_count);
    RUN_TEST(test_bounce_while_pressing_still_counts_once);
    RUN_TEST(test_bounce_on_release_does_not_count_again);
    RUN_TEST(test_second_press_after_release_counts_again);
    RUN_TEST(test_button_released_at_start_reports_nothing);
    return TEST_SUMMARY();
}
