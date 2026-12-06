/*
 * Minimal assert harness for the PC tests: no external framework.
 * A failed CHECK reports file, line and expression and marks the current
 * test as failed; RUN_TEST runs one test function; TEST_SUMMARY() yields
 * the process exit code.
 */
#ifndef TEST_HARNESS_H
#define TEST_HARNESS_H

#include <stdio.h>

static int harness_tests_run;
static int harness_tests_failed;
static int harness_current_failed;

#define CHECK(expr)                                                          \
    do {                                                                     \
        if (!(expr)) {                                                       \
            printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr);         \
            harness_current_failed = 1;                                      \
        }                                                                    \
    } while (0)

#define CHECK_EQ_INT(expected, actual)                                       \
    do {                                                                     \
        long long harness_e = (long long)(expected);                         \
        long long harness_a = (long long)(actual);                           \
        if (harness_e != harness_a) {                                        \
            printf("  FAIL %s:%d: %s == %s (expected %lld, got %lld)\n",     \
                   __FILE__, __LINE__, #expected, #actual, harness_e,        \
                   harness_a);                                               \
            harness_current_failed = 1;                                      \
        }                                                                    \
    } while (0)

#define RUN_TEST(fn)                                                         \
    do {                                                                     \
        harness_current_failed = 0;                                          \
        harness_tests_run++;                                                 \
        fn();                                                                \
        if (harness_current_failed) {                                        \
            harness_tests_failed++;                                          \
            printf("FAIL %s\n", #fn);                                        \
        } else {                                                             \
            printf("ok   %s\n", #fn);                                        \
        }                                                                    \
    } while (0)

#define TEST_SUMMARY()                                                       \
    (printf("\n%d tests, %d failed\n", harness_tests_run,                    \
            harness_tests_failed),                                           \
     harness_tests_failed == 0 ? 0 : 1)

#endif /* TEST_HARNESS_H */
