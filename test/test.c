/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "test.h"

#include <stdio.h>

typedef struct TestTally {
    int run;
    int failed;
} TestTally;

static int failed_assertions;

void test_assert(const bool passed, const char *expression, const char *file, const int line) {
    if (passed) return;
    failed_assertions++;
    printf("  %s:%d: %s\n", file, line, expression);
}

static bool test_run(const TestSuite *suite, const Test *test) {
    const int failures_before = failed_assertions;
    test->run();
    const bool passed = failed_assertions == failures_before;
    printf("%s %s: %s\n", passed ? "PASS" : "FAIL", suite->name, test->name);
    return passed;
}

static void test_run_suite(const TestSuite *suite, TestTally *tally) {
    for (int i = 0; i < suite->count; i++) {
        tally->run++;
        if (!test_run(suite, &suite->tests[i])) tally->failed++;
    }
}

int test_run_suites(const TestSuite *const *suites, const int count) {
    TestTally tally = {.run = 0, .failed = 0};
    for (int i = 0; i < count; i++) {
        test_run_suite(suites[i], &tally);
    }
    printf("%d of %d tests passed\n", tally.run - tally.failed, tally.run);
    return tally.failed == 0 ? 0 : 1;
}
