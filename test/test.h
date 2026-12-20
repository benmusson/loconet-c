/* SPDX-License-Identifier: GPL-3.0-or-later */

#ifndef LOCONET_TEST_H
#define LOCONET_TEST_H

#include <stdbool.h>

typedef void (*TestFunction)(void);

typedef struct Test {
    const char *name;
    TestFunction run;
} Test;

#define TEST_ASSERT(condition) test_assert((condition), #condition, __FILE__, __LINE__)

void test_assert(bool passed, const char *expression, const char *file, int line);
int test_run_all(const Test *tests, int count);

#endif
