/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "test.h"

#include <stdio.h>

static int failed_assertions;

void test_assert(bool passed, const char *expression, const char *file, int line) {
    if (passed) return;
    failed_assertions++;
    printf("  %s:%d: %s\n", file, line, expression);
}

static bool test_run(const Test *test) {
    int failures_before = failed_assertions;
    test->run();
    bool passed = failed_assertions == failures_before;
    printf("%s %s\n", passed ? "PASS" : "FAIL", test->name);
    return passed;
}

int test_run_all(const Test *tests, int count) {
    int failed_tests = 0;
    for (int i = 0; i < count; i++) {
        if (!test_run(&tests[i])) failed_tests++;
    }
    printf("%d of %d tests passed\n", count - failed_tests, count);
    return failed_tests == 0 ? 0 : 1;
}
