/* SPDX-License-Identifier: GPL-3.0-or-later */

#include <string.h>

#include "loconet.h"
#include "test.h"

static bool opcode_name_is(uint8_t opcode, const char *expected) {
    return strcmp(loconet_opcode_to_string(opcode), expected) == 0;
}

static void opcode_name_drops_prefix(void) {
    TEST_ASSERT(opcode_name_is(LOCONET_OPC_SW_REQ, "SW_REQ"));
    TEST_ASSERT(opcode_name_is(LOCONET_OPC_GPON, "GPON"));
    TEST_ASSERT(opcode_name_is(LOCONET_OPC_WR_SL_DATA, "WR_SL_DATA"));
    TEST_ASSERT(opcode_name_is(LOCONET_OPC_BUSY, "BUSY"));
}

static void opcode_name_joins_aliases(void) {
    TEST_ASSERT(opcode_name_is(LOCONET_OPC_ALM_READ, "ALM_READ/EXP_RD_SL_DATA"));
    TEST_ASSERT(opcode_name_is(LOCONET_OPC_EXP_WR_SL_DATA, "IMM_PACKET_2/ALM_WRITE/EXP_WR_SL_DATA"));
}

static void opcode_name_of_unknown_byte(void) {
    TEST_ASSERT(opcode_name_is(0xB3, "UNKNOWN"));
    TEST_ASSERT(opcode_name_is(0x30, "UNKNOWN"));
}

static void opcode_aliases_share_primary_byte(void) {
    TEST_ASSERT(LOCONET_OPC_EXP_RD_SL_DATA == LOCONET_OPC_ALM_READ);
    TEST_ASSERT(LOCONET_OPC_ALM_WRITE == LOCONET_OPC_IMM_PACKET_2);
    TEST_ASSERT(LOCONET_OPC_EXP_WR_SL_DATA == LOCONET_OPC_IMM_PACKET_2);
}

static const Test tests[] = {
    {"name drops prefix", opcode_name_drops_prefix},
    {"name joins aliases", opcode_name_joins_aliases},
    {"name of unknown byte", opcode_name_of_unknown_byte},
    {"aliases share primary byte", opcode_aliases_share_primary_byte},
};

const TestSuite opcode_tests = {"opcode", tests, TEST_COUNT(tests)};
