/*
 * PC tests for fitting text to a field of the LCD, through its public
 * interface: what the operator sees is exactly `width` characters.
 */
#include <stddef.h>
#include <string.h>

#include "hd44780_text.h"
#include "test_harness.h"

static char field[32];

static void test_short_text_is_padded_with_spaces(void)
{
    hd44780_text_fit(field, "VW", 6);
    CHECK(strcmp("VW    ", field) == 0);
}

static void test_text_of_exact_width_is_unchanged(void)
{
    hd44780_text_fit(field, "VW EA111 60-2", 13);
    CHECK(strcmp("VW EA111 60-2", field) == 0);
}

static void test_long_name_is_truncated_to_the_lcd_width(void)
{
    hd44780_text_fit(field, "A trigger pattern name too long", 16);
    CHECK(strcmp("A trigger patter", field) == 0);
    CHECK_EQ_INT(16, strlen(field));
}

static void test_missing_text_is_a_blank_field(void)
{
    hd44780_text_fit(field, NULL, 4);
    CHECK(strcmp("    ", field) == 0);
}

static void test_zero_width_is_an_empty_string(void)
{
    hd44780_text_fit(field, "VW", 0);
    CHECK(strcmp("", field) == 0);
}

static void test_characters_the_lcd_cannot_show_become_question_marks(void)
{
    hd44780_text_fit(field, "a\tb\xc3\xa9", 5);
    CHECK(strcmp("a?b??", field) == 0);
}

int main(void)
{
    RUN_TEST(test_short_text_is_padded_with_spaces);
    RUN_TEST(test_text_of_exact_width_is_unchanged);
    RUN_TEST(test_long_name_is_truncated_to_the_lcd_width);
    RUN_TEST(test_missing_text_is_a_blank_field);
    RUN_TEST(test_zero_width_is_an_empty_string);
    RUN_TEST(test_characters_the_lcd_cannot_show_become_question_marks);
    return TEST_SUMMARY();
}
