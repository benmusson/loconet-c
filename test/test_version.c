/* SPDX-License-Identifier: GPL-3.0-or-later */

#include <string.h>

#include "loconet.h"
#include "test.h"

static void version_matches_header(void) {
    TEST_ASSERT(strcmp(loconet_version(), LOCONET_VERSION) == 0);
}

static const Test tests[] = {
    {"matches header", version_matches_header},
};

const TestSuite version_tests = {"version", tests, TEST_COUNT(tests)};
