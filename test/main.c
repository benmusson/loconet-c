/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "test.h"

static const TestSuite *const suites[] = {
    &version_tests,
    &message_tests,
    &framer_tests,
    &opcode_tests,
    &codec_tests,
    &loco_slot_tests,
    &special_slot_tests,
    &bus_tests,
    &loconet_tests,
};

int main(void) {
    return test_run_suites(suites, TEST_COUNT(suites));
}
