/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "test_version.h"

#include <string.h>

#include "loconet.h"
#include "test.h"

void test_version_matches_header(void) {
    TEST_ASSERT(strcmp(loconet_version(), LOCONET_VERSION) == 0);
}
