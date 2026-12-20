/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "test.h"
#include "test_version.h"

static const Test tests[] = {
    {"version matches header", test_version_matches_header},
};

int main(void) {
    return test_run_all(tests, (int)(sizeof tests / sizeof tests[0]));
}
