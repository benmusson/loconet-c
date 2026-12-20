/* SPDX-License-Identifier: GPL-3.0-or-later */

#ifndef LOCONET_TEST_H
#define LOCONET_TEST_H

#include <stdbool.h>

typedef void (*TestFunction)(void);

typedef struct Test {
    const char *name;
    TestFunction run;
} Test;

typedef struct TestSuite {
    const char *name;
    const Test *tests;
    int count;
} TestSuite;

#define TEST_COUNT(tests) ((int)(sizeof(tests) / sizeof((tests)[0])))
#define TEST_ASSERT(condition) test_assert((condition), #condition, __FILE__, __LINE__)

void test_assert(bool passed, const char *expression, const char *file, int line);
int test_run_suites(const TestSuite *const *suites, int count);

extern const TestSuite version_tests;
extern const TestSuite message_tests;
extern const TestSuite framer_tests;
extern const TestSuite opcode_tests;
extern const TestSuite codec_tests;
extern const TestSuite loco_slot_tests;
extern const TestSuite special_slot_tests;
extern const TestSuite bus_tests;
extern const TestSuite loconet_tests;

#endif
