/*
 * PC tests for moving through the trigger pattern menu: up and down wrap
 * around at the ends.
 */
#include "menu_index.h"
#include "test_harness.h"

static void test_down_moves_to_the_next_entry(void)
{
    CHECK_EQ_INT(1, menu_index_down(0, 3));
}

static void test_down_on_the_last_entry_wraps_to_the_first(void)
{
    CHECK_EQ_INT(0, menu_index_down(2, 3));
}

static void test_up_moves_to_the_previous_entry(void)
{
    CHECK_EQ_INT(1, menu_index_up(2, 3));
}

static void test_up_on_the_first_entry_wraps_to_the_last(void)
{
    CHECK_EQ_INT(2, menu_index_up(0, 3));
}

static void test_single_entry_menu_stays_put(void)
{
    CHECK_EQ_INT(0, menu_index_up(0, 1));
    CHECK_EQ_INT(0, menu_index_down(0, 1));
}

int main(void)
{
    RUN_TEST(test_down_moves_to_the_next_entry);
    RUN_TEST(test_down_on_the_last_entry_wraps_to_the_first);
    RUN_TEST(test_up_moves_to_the_previous_entry);
    RUN_TEST(test_up_on_the_first_entry_wraps_to_the_last);
    RUN_TEST(test_single_entry_menu_stays_put);
    return TEST_SUMMARY();
}
