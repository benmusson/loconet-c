/* SPDX-License-Identifier: GPL-3.0-or-later */

#include <string.h>

#include "loconet.h"
#include "test.h"

static void version_matches_header(void) {
    TEST_ASSERT(strcmp(loconet_version(), LOCONET_VERSION) == 0);
}

static const Test tests[] = {
    {.name = "matches header", .run = version_matches_header},
};

const TestSuite version_tests = {.name = "version", .tests = tests, .count = TEST_COUNT(tests)};
