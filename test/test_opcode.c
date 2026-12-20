/* SPDX-License-Identifier: GPL-3.0-or-later */

#include <string.h>

#include "loconet.h"
#include "test.h"

#define OPCODE_UNUSED_BYTE 0xB3

static const LocoNetOPCode every_opcode[] = {
    LOCONET_OPC_BUSY,
    LOCONET_OPC_GPOFF,
    LOCONET_OPC_GPON,
    LOCONET_OPC_IDLE,
    LOCONET_OPC_RE_LOCORESET_BUTTON,
    LOCONET_OPC_LOCO_SPD,
    LOCONET_OPC_LOCO_DIRF,
    LOCONET_OPC_LOCO_SND,
    LOCONET_OPC_LOCO_F912,
    LOCONET_OPC_SW_REQ,
    LOCONET_OPC_SW_REP,
    LOCONET_OPC_INPUT_REP,
    LOCONET_OPC_LONG_ACK,
    LOCONET_OPC_SLOT_STAT1,
    LOCONET_OPC_CONSIST_FUNC,
    LOCONET_OPC_UNLINK_SLOTS,
    LOCONET_OPC_LINK_SLOTS,
    LOCONET_OPC_MOVE_SLOTS,
    LOCONET_OPC_RQ_SL_DATA,
    LOCONET_OPC_SW_STATE,
    LOCONET_OPC_SW_ACK,
    LOCONET_OPC_EXP_REQ_SLOT,
    LOCONET_OPC_LOCO_ADR,
    LOCONET_OPC_MULTI_SENSE,
    LOCONET_OPC_EXP_SLOT_MOVE,
    LOCONET_OPC_PANEL_RESPONSE,
    LOCONET_OPC_PANEL_QUERY,
    LOCONET_OPC_MULTI_SENSE_LONG,
    LOCONET_OPC_LISSY_UPDATE,
    LOCONET_OPC_PEER_XFER,
    LOCONET_OPC_ALM_READ,
    LOCONET_OPC_EXP_RD_SL_DATA,
    LOCONET_OPC_SL_RD_DATA,
    LOCONET_OPC_IMM_PACKET,
    LOCONET_OPC_IMM_PACKET_2,
    LOCONET_OPC_ALM_WRITE,
    LOCONET_OPC_EXP_WR_SL_DATA,
    LOCONET_OPC_WR_SL_DATA,
};

static bool opcode_is_unknown(const uint8_t opcode) {
    return strcmp(loconet_opcode_to_string(opcode), "UNKNOWN") == 0;
}

static void opcode_every_value_has_a_name(void) {
    bool all_named = true;
    for (int i = 0; i < TEST_COUNT(every_opcode); i++) {
        all_named = all_named && !opcode_is_unknown(every_opcode[i]);
    }
    TEST_ASSERT(all_named);
}

static void opcode_name_of_non_opcode_bytes_is_unknown(void) {
    bool all_unknown = true;
    for (uint8_t byte = 0; byte <= LOCONET_MASK_DATA; byte++) {
        all_unknown = all_unknown && opcode_is_unknown(byte);
    }
    TEST_ASSERT(all_unknown);
    TEST_ASSERT(opcode_is_unknown(OPCODE_UNUSED_BYTE));
}

static const Test tests[] = {
    {.name = "every value has a name", .run = opcode_every_value_has_a_name},
    {.name = "name of non-opcode bytes is unknown", .run = opcode_name_of_non_opcode_bytes_is_unknown},
};

const TestSuite opcode_tests = {.name = "opcode", .tests = tests, .count = TEST_COUNT(tests)};
