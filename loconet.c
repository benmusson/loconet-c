/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "loconet.h"

const char *loconet_version(void) {
    return LOCONET_VERSION;
}

static const int opcode_lengths_by_length_bits[] = {2, 4, 6, LOCONET_MESSAGE_LENGTH_NOT_FIXED};

static bool opcode_flag_set(uint8_t byte) {
    return (byte & LOCONET_MASK_ANY_OPCODE) != 0;
}

int loconet_opcode_length(uint8_t opcode) {
    if (!opcode_flag_set(opcode)) return LOCONET_MESSAGE_LENGTH_NOT_FIXED;
    return opcode_lengths_by_length_bits[(opcode & LOCONET_MASK_OPCODE_LENGTH) >> LOCONET_SHIFT_OPCODE_LENGTH];
}

#define OPCODE_NAME(opcode) [(opcode) & LOCONET_MASK_DATA]
#define OPCODE_UNKNOWN_NAME "UNKNOWN"

static const char *const opcode_names[LOCONET_MASK_DATA + 1] = {
    OPCODE_NAME(LOCONET_OPC_BUSY) = "BUSY",
    OPCODE_NAME(LOCONET_OPC_GPOFF) = "GPOFF",
    OPCODE_NAME(LOCONET_OPC_GPON) = "GPON",
    OPCODE_NAME(LOCONET_OPC_IDLE) = "IDLE",
    OPCODE_NAME(LOCONET_OPC_RE_LOCORESET_BUTTON) = "RE_LOCORESET_BUTTON",
    OPCODE_NAME(LOCONET_OPC_LOCO_SPD) = "LOCO_SPD",
    OPCODE_NAME(LOCONET_OPC_LOCO_DIRF) = "LOCO_DIRF",
    OPCODE_NAME(LOCONET_OPC_LOCO_SND) = "LOCO_SND",
    OPCODE_NAME(LOCONET_OPC_LOCO_F912) = "LOCO_F912",
    OPCODE_NAME(LOCONET_OPC_SW_REQ) = "SW_REQ",
    OPCODE_NAME(LOCONET_OPC_SW_REP) = "SW_REP",
    OPCODE_NAME(LOCONET_OPC_INPUT_REP) = "INPUT_REP",
    OPCODE_NAME(LOCONET_OPC_LONG_ACK) = "LONG_ACK",
    OPCODE_NAME(LOCONET_OPC_SLOT_STAT1) = "SLOT_STAT1",
    OPCODE_NAME(LOCONET_OPC_CONSIST_FUNC) = "CONSIST_FUNC",
    OPCODE_NAME(LOCONET_OPC_UNLINK_SLOTS) = "UNLINK_SLOTS",
    OPCODE_NAME(LOCONET_OPC_LINK_SLOTS) = "LINK_SLOTS",
    OPCODE_NAME(LOCONET_OPC_MOVE_SLOTS) = "MOVE_SLOTS",
    OPCODE_NAME(LOCONET_OPC_RQ_SL_DATA) = "RQ_SL_DATA",
    OPCODE_NAME(LOCONET_OPC_SW_STATE) = "SW_STATE",
    OPCODE_NAME(LOCONET_OPC_SW_ACK) = "SW_ACK",
    OPCODE_NAME(LOCONET_OPC_EXP_REQ_SLOT) = "EXP_REQ_SLOT",
    OPCODE_NAME(LOCONET_OPC_LOCO_ADR) = "LOCO_ADR",
    OPCODE_NAME(LOCONET_OPC_MULTI_SENSE) = "MULTI_SENSE",
    OPCODE_NAME(LOCONET_OPC_EXP_SLOT_MOVE) = "EXP_SLOT_MOVE",
    OPCODE_NAME(LOCONET_OPC_PANEL_RESPONSE) = "PANEL_RESPONSE",
    OPCODE_NAME(LOCONET_OPC_PANEL_QUERY) = "PANEL_QUERY",
    OPCODE_NAME(LOCONET_OPC_MULTI_SENSE_LONG) = "MULTI_SENSE_LONG",
    OPCODE_NAME(LOCONET_OPC_LISSY_UPDATE) = "LISSY_UPDATE",
    OPCODE_NAME(LOCONET_OPC_PEER_XFER) = "PEER_XFER",
    OPCODE_NAME(LOCONET_OPC_ALM_READ) = "ALM_READ/EXP_RD_SL_DATA",
    OPCODE_NAME(LOCONET_OPC_SL_RD_DATA) = "SL_RD_DATA",
    OPCODE_NAME(LOCONET_OPC_IMM_PACKET) = "IMM_PACKET",
    OPCODE_NAME(LOCONET_OPC_IMM_PACKET_2) = "IMM_PACKET_2/ALM_WRITE/EXP_WR_SL_DATA",
    OPCODE_NAME(LOCONET_OPC_WR_SL_DATA) = "WR_SL_DATA",
};

const char *loconet_opcode_to_string(uint8_t opcode) {
    if (!opcode_flag_set(opcode)) return OPCODE_UNKNOWN_NAME;
    const char *name = opcode_names[opcode & LOCONET_MASK_DATA];
    return name ? name : OPCODE_UNKNOWN_NAME;
}

static bool message_raw_full(const LocoNetMessageRaw *raw) {
    return raw->size >= LOCONET_MESSAGE_MAX_SIZE;
}

static uint8_t message_raw_xor(const LocoNetMessageRaw *raw) {
    uint8_t result = 0;
    for (uint8_t i = 0; i < raw->size; i++) {
        result ^= raw->data[i];
    }
    return result;
}

uint8_t loconet_message_raw_opcode(const LocoNetMessageRaw *raw) {
    return raw->size > 0 ? raw->data[0] : 0;
}

bool loconet_message_raw_add(LocoNetMessageRaw *raw, uint8_t byte) {
    if (message_raw_full(raw)) return false;
    raw->data[raw->size++] = byte;
    return true;
}

bool loconet_message_raw_checksum_ok(const LocoNetMessageRaw *raw) {
    return raw->size >= LOCONET_MESSAGE_MIN_SIZE && message_raw_xor(raw) == LOCONET_CHECKSUM_RESULT;
}

bool loconet_message_raw_seal(LocoNetMessageRaw *raw) {
    uint8_t checksum = LOCONET_CHECKSUM_RESULT ^ message_raw_xor(raw);
    return loconet_message_raw_add(raw, checksum);
}

static bool framer_in_progress(const LocoNetFramer *framer) {
    return framer->partial.size > 0;
}

static bool framer_length_known(const LocoNetFramer *framer) {
    return framer->expected != LOCONET_MESSAGE_LENGTH_NOT_FIXED;
}

static bool framer_complete(const LocoNetFramer *framer) {
    return framer->partial.size == framer->expected;
}

static bool framer_length_valid(uint8_t length) {
    return length >= LOCONET_MESSAGE_MIN_VARIABLE_SIZE;
}

static LocoNetFramerResult framer_start_packet(LocoNetFramer *framer, uint8_t opcode) {
    bool abandoned = framer_in_progress(framer);
    loconet_framer_reset(framer);
    loconet_message_raw_add(&framer->partial, opcode);
    framer->expected = (uint8_t)loconet_opcode_length(opcode);
    return abandoned ? LOCONET_FRAMER_DROPPED : LOCONET_FRAMER_NEED_MORE;
}

static LocoNetFramerResult framer_accept_length(LocoNetFramer *framer, uint8_t length) {
    if (!framer_length_valid(length)) {
        loconet_framer_reset(framer);
        return LOCONET_FRAMER_DROPPED;
    }
    framer->expected = length;
    return LOCONET_FRAMER_NEED_MORE;
}

static LocoNetFramerResult framer_finish(LocoNetFramer *framer, LocoNetMessageRaw *out) {
    *out = framer->partial;
    loconet_framer_reset(framer);
    return LOCONET_FRAMER_PACKET;
}

LocoNetFramerResult loconet_framer_push(LocoNetFramer *framer, uint8_t byte, LocoNetMessageRaw *out) {
    if (opcode_flag_set(byte)) return framer_start_packet(framer, byte);
    if (!framer_in_progress(framer)) return LOCONET_FRAMER_NEED_MORE;
    loconet_message_raw_add(&framer->partial, byte);
    if (!framer_length_known(framer)) return framer_accept_length(framer, byte);
    if (framer_complete(framer)) return framer_finish(framer, out);
    return LOCONET_FRAMER_NEED_MORE;
}

void loconet_framer_reset(LocoNetFramer *framer) {
    framer->partial.size = 0;
    framer->expected = LOCONET_MESSAGE_LENGTH_NOT_FIXED;
}

static bool codec_matches(const LocoNetMessageRaw *in, LocoNetOPCode opcode) {
    return in->size == loconet_opcode_length(opcode) && loconet_message_raw_opcode(in) == opcode;
}

static uint8_t codec_arg1(const LocoNetMessageRaw *in) {
    return in->data[1];
}

static uint8_t codec_arg2(const LocoNetMessageRaw *in) {
    return in->data[2];
}

static void codec_begin(LocoNetMessageRaw *out, LocoNetOPCode opcode) {
    out->size = 0;
    loconet_message_raw_add(out, opcode);
}

static bool codec_encode_two_byte(LocoNetMessageRaw *out, LocoNetOPCode opcode) {
    codec_begin(out, opcode);
    return loconet_message_raw_seal(out);
}

static bool codec_encode_four_byte(LocoNetMessageRaw *out, LocoNetOPCode opcode, uint8_t arg1, uint8_t arg2) {
    codec_begin(out, opcode);
    loconet_message_raw_add(out, arg1);
    loconet_message_raw_add(out, arg2);
    return loconet_message_raw_seal(out);
}

static uint8_t codec_flag(bool set, uint8_t mask) {
    return set ? mask : 0;
}

static bool codec_flag_set(uint8_t byte, uint8_t mask) {
    return (byte & mask) != 0;
}

static uint8_t codec_address_lsb(uint16_t index) {
    return index & LOCONET_MASK_ADDRESS_LSB;
}

static uint8_t codec_address_msb(uint16_t index) {
    return (index >> LOCONET_SHIFT_ADDRESS_MSB) & LOCONET_MASK_ADDRESS_MSB;
}

static uint16_t codec_address_index(const LocoNetMessageRaw *in) {
    uint16_t msb = codec_arg2(in) & LOCONET_MASK_ADDRESS_MSB;
    uint16_t lsb = codec_arg1(in) & LOCONET_MASK_ADDRESS_LSB;
    return (uint16_t)(msb << LOCONET_SHIFT_ADDRESS_MSB | lsb);
}

bool loconet_message_power_on_encode(LocoNetMessageRaw *out) {
    return codec_encode_two_byte(out, LOCONET_OPC_GPON);
}

bool loconet_message_power_on_decode(const LocoNetMessageRaw *in) {
    return codec_matches(in, LOCONET_OPC_GPON);
}

bool loconet_message_power_off_encode(LocoNetMessageRaw *out) {
    return codec_encode_two_byte(out, LOCONET_OPC_GPOFF);
}

bool loconet_message_power_off_decode(const LocoNetMessageRaw *in) {
    return codec_matches(in, LOCONET_OPC_GPOFF);
}

bool loconet_message_idle_encode(LocoNetMessageRaw *out) {
    return codec_encode_two_byte(out, LOCONET_OPC_IDLE);
}

bool loconet_message_idle_decode(const LocoNetMessageRaw *in) {
    return codec_matches(in, LOCONET_OPC_IDLE);
}

bool loconet_message_busy_encode(LocoNetMessageRaw *out) {
    return codec_encode_two_byte(out, LOCONET_OPC_BUSY);
}

bool loconet_message_busy_decode(const LocoNetMessageRaw *in) {
    return codec_matches(in, LOCONET_OPC_BUSY);
}

static bool codec_address_valid(uint16_t address) {
    return address >= LOCONET_ADDRESS_MIN && address <= LOCONET_ADDRESS_MAX;
}

static bool codec_switch_direction_valid(LocoNetSwitchDirection direction) {
    return direction == LOCONET_SWITCH_DIRECTION_THROWN || direction == LOCONET_SWITCH_DIRECTION_CLOSED;
}

static bool codec_switch_output_valid(LocoNetSwitchOutput output) {
    return output == LOCONET_SWITCH_OUTPUT_OFF || output == LOCONET_SWITCH_OUTPUT_ON;
}

static uint16_t codec_index(uint16_t address) {
    return address - LOCONET_ADDRESS_MIN;
}

static uint16_t codec_address(const LocoNetMessageRaw *in) {
    return codec_address_index(in) + LOCONET_ADDRESS_MIN;
}

static LocoNetSwitchDirection codec_switch_direction(uint8_t control) {
    return codec_flag_set(control, LOCONET_MASK_SW_DIRECTION) ? LOCONET_SWITCH_DIRECTION_CLOSED : LOCONET_SWITCH_DIRECTION_THROWN;
}

static LocoNetSwitchOutput codec_switch_output(bool on) {
    return on ? LOCONET_SWITCH_OUTPUT_ON : LOCONET_SWITCH_OUTPUT_OFF;
}

static bool codec_switch_request_valid(const LocoNetMessageSwitchRequest *in) {
    return codec_address_valid(in->address)
        && codec_switch_direction_valid(in->direction)
        && codec_switch_output_valid(in->output);
}

static uint8_t codec_switch_request_control(const LocoNetMessageSwitchRequest *in) {
    return codec_flag(in->direction == LOCONET_SWITCH_DIRECTION_CLOSED, LOCONET_MASK_SW_DIRECTION)
         | codec_flag(in->output == LOCONET_SWITCH_OUTPUT_ON, LOCONET_MASK_SW_OUTPUT);
}

static bool codec_switch_request_encode(LocoNetOPCode opcode, const LocoNetMessageSwitchRequest *in, LocoNetMessageRaw *out) {
    if (!codec_switch_request_valid(in)) return false;
    uint16_t index = codec_index(in->address);
    uint8_t arg2 = codec_address_msb(index) | codec_switch_request_control(in);
    return codec_encode_four_byte(out, opcode, codec_address_lsb(index), arg2);
}

static bool codec_switch_request_decode(LocoNetOPCode opcode, const LocoNetMessageRaw *in, LocoNetMessageSwitchRequest *out) {
    if (!codec_matches(in, opcode)) return false;
    out->address = codec_address(in);
    out->direction = codec_switch_direction(codec_arg2(in));
    out->output = codec_switch_output(codec_flag_set(codec_arg2(in), LOCONET_MASK_SW_OUTPUT));
    return true;
}

bool loconet_message_switch_request_encode(const LocoNetMessageSwitchRequest *in, LocoNetMessageRaw *out) {
    return codec_switch_request_encode(LOCONET_OPC_SW_REQ, in, out);
}

bool loconet_message_switch_request_decode(const LocoNetMessageRaw *in, LocoNetMessageSwitchRequest *out) {
    return codec_switch_request_decode(LOCONET_OPC_SW_REQ, in, out);
}

bool loconet_message_switch_ack_encode(const LocoNetMessageSwitchRequest *in, LocoNetMessageRaw *out) {
    return codec_switch_request_encode(LOCONET_OPC_SW_ACK, in, out);
}

bool loconet_message_switch_ack_decode(const LocoNetMessageRaw *in, LocoNetMessageSwitchRequest *out) {
    return codec_switch_request_decode(LOCONET_OPC_SW_ACK, in, out);
}

bool loconet_message_switch_state_request_encode(const LocoNetMessageSwitchStateRequest *in, LocoNetMessageRaw *out) {
    if (!codec_address_valid(in->address)) return false;
    uint16_t index = codec_index(in->address);
    return codec_encode_four_byte(out, LOCONET_OPC_SW_STATE, codec_address_lsb(index), codec_address_msb(index));
}

bool loconet_message_switch_state_request_decode(const LocoNetMessageRaw *in, LocoNetMessageSwitchStateRequest *out) {
    if (!codec_matches(in, LOCONET_OPC_SW_STATE)) return false;
    out->address = codec_address(in);
    return true;
}

static bool codec_input_source_valid(LocoNetInputSource source) {
    return source == LOCONET_INPUT_SOURCE_AUX || source == LOCONET_INPUT_SOURCE_SWITCH;
}

static bool codec_input_state_valid(LocoNetInputState state) {
    return state == LOCONET_INPUT_STATE_OFF || state == LOCONET_INPUT_STATE_ON;
}

static LocoNetInputSource codec_input_source(uint8_t control) {
    return codec_flag_set(control, LOCONET_MASK_INPUT_SOURCE) ? LOCONET_INPUT_SOURCE_SWITCH : LOCONET_INPUT_SOURCE_AUX;
}

static LocoNetInputState codec_input_state(uint8_t control) {
    return codec_flag_set(control, LOCONET_MASK_INPUT_STATE) ? LOCONET_INPUT_STATE_ON : LOCONET_INPUT_STATE_OFF;
}

static bool codec_is_switch_input_report(const LocoNetMessageRaw *in) {
    return codec_matches(in, LOCONET_OPC_SW_REP) && codec_flag_set(codec_arg2(in), LOCONET_MASK_SW_REPORT_INPUT);
}

static bool codec_is_switch_output_report(const LocoNetMessageRaw *in) {
    return codec_matches(in, LOCONET_OPC_SW_REP) && !codec_flag_set(codec_arg2(in), LOCONET_MASK_SW_REPORT_INPUT);
}

static bool codec_input_valid(uint16_t address, LocoNetInputSource source, LocoNetInputState state) {
    return codec_address_valid(address) && codec_input_source_valid(source) && codec_input_state_valid(state);
}

static uint8_t codec_input_control(LocoNetInputSource source, LocoNetInputState state) {
    return codec_flag(source == LOCONET_INPUT_SOURCE_SWITCH, LOCONET_MASK_INPUT_SOURCE)
         | codec_flag(state == LOCONET_INPUT_STATE_ON, LOCONET_MASK_INPUT_STATE);
}

static bool codec_input_encode(LocoNetOPCode opcode, uint8_t form, uint16_t address, LocoNetInputSource source, LocoNetInputState state, LocoNetMessageRaw *out) {
    if (!codec_input_valid(address, source, state)) return false;
    uint16_t index = codec_index(address);
    uint8_t arg2 = form | codec_address_msb(index) | codec_input_control(source, state);
    return codec_encode_four_byte(out, opcode, codec_address_lsb(index), arg2);
}

bool loconet_message_switch_input_report_encode(const LocoNetMessageSwitchInputReport *in, LocoNetMessageRaw *out) {
    return codec_input_encode(LOCONET_OPC_SW_REP, LOCONET_MASK_SW_REPORT_INPUT, in->address, in->source, in->state, out);
}

bool loconet_message_switch_input_report_decode(const LocoNetMessageRaw *in, LocoNetMessageSwitchInputReport *out) {
    if (!codec_is_switch_input_report(in)) return false;
    out->address = codec_address(in);
    out->source = codec_input_source(codec_arg2(in));
    out->state = codec_input_state(codec_arg2(in));
    return true;
}

static bool codec_switch_output_report_valid(const LocoNetMessageSwitchOutputReport *in) {
    return codec_address_valid(in->address)
        && codec_switch_output_valid(in->closed)
        && codec_switch_output_valid(in->thrown);
}

bool loconet_message_switch_output_report_encode(const LocoNetMessageSwitchOutputReport *in, LocoNetMessageRaw *out) {
    if (!codec_switch_output_report_valid(in)) return false;
    uint16_t index = codec_index(in->address);
    uint8_t arg2 = codec_address_msb(index)
                 | codec_flag(in->closed == LOCONET_SWITCH_OUTPUT_ON, LOCONET_MASK_SW_REPORT_CLOSED)
                 | codec_flag(in->thrown == LOCONET_SWITCH_OUTPUT_ON, LOCONET_MASK_SW_REPORT_THROWN);
    return codec_encode_four_byte(out, LOCONET_OPC_SW_REP, codec_address_lsb(index), arg2);
}

bool loconet_message_switch_output_report_decode(const LocoNetMessageRaw *in, LocoNetMessageSwitchOutputReport *out) {
    if (!codec_is_switch_output_report(in)) return false;
    out->address = codec_address(in);
    out->closed = codec_switch_output(codec_flag_set(codec_arg2(in), LOCONET_MASK_SW_REPORT_CLOSED));
    out->thrown = codec_switch_output(codec_flag_set(codec_arg2(in), LOCONET_MASK_SW_REPORT_THROWN));
    return true;
}

bool loconet_message_input_report_encode(const LocoNetMessageInputReport *in, LocoNetMessageRaw *out) {
    return codec_input_encode(LOCONET_OPC_INPUT_REP, LOCONET_MASK_INPUT_CONTROL, in->address, in->source, in->state, out);
}

bool loconet_message_input_report_decode(const LocoNetMessageRaw *in, LocoNetMessageInputReport *out) {
    if (!codec_matches(in, LOCONET_OPC_INPUT_REP)) return false;
    out->address = codec_address(in);
    out->source = codec_input_source(codec_arg2(in));
    out->state = codec_input_state(codec_arg2(in));
    return true;
}

static bool codec_long_ack_valid(const LocoNetMessageLongAck *in) {
    return opcode_flag_set(in->opcode) && in->response <= LOCONET_MASK_DATA;
}

bool loconet_message_long_ack_encode(const LocoNetMessageLongAck *in, LocoNetMessageRaw *out) {
    if (!codec_long_ack_valid(in)) return false;
    return codec_encode_four_byte(out, LOCONET_OPC_LONG_ACK, in->opcode & LOCONET_MASK_DATA, in->response);
}

bool loconet_message_long_ack_decode(const LocoNetMessageRaw *in, LocoNetMessageLongAck *out) {
    if (!codec_matches(in, LOCONET_OPC_LONG_ACK)) return false;
    out->opcode = codec_arg1(in) | LOCONET_MASK_ANY_OPCODE;
    out->response = codec_arg2(in);
    return true;
}

#define CODEC_FUNCTIONS(first, count) ((((uint32_t)1 << (count)) - 1) << (first))
#define CODEC_FUNCTIONS_F0_F4 CODEC_FUNCTIONS(0, 5)
#define CODEC_FUNCTIONS_F0_F8 CODEC_FUNCTIONS(0, 9)
#define CODEC_FUNCTIONS_F5_F8 CODEC_FUNCTIONS(5, 4)
#define CODEC_FUNCTIONS_F9_F12 CODEC_FUNCTIONS(9, 4)
#define CODEC_FIRST_DIRF_FUNCTION 1
#define CODEC_FIRST_SOUND_FUNCTION 5
#define CODEC_FIRST_F912_FUNCTION 9
#define CODEC_IMM_PACKET_MIN_BYTES 1
#define CODEC_IMM_BYTE_HIGH_BIT 0x80

enum CodecSlotDataIndex {
    CODEC_SLOT_DATA_SLOT = 2,
    CODEC_SLOT_DATA_STAT1,
    CODEC_SLOT_DATA_ADR,
    CODEC_SLOT_DATA_SPD,
    CODEC_SLOT_DATA_DIRF,
    CODEC_SLOT_DATA_TRK,
    CODEC_SLOT_DATA_SS2,
    CODEC_SLOT_DATA_ADR2,
    CODEC_SLOT_DATA_SND,
    CODEC_SLOT_DATA_ID1,
    CODEC_SLOT_DATA_ID2,
};
#define CODEC_IMM_PACKET_MARKER_INDEX 2
#define CODEC_IMM_PACKET_REPS_INDEX 3
#define CODEC_IMM_PACKET_DHI_INDEX 4
#define CODEC_IMM_PACKET_FIRST_BYTE_INDEX 5

static bool codec_seven_bit(uint16_t value) {
    return value <= LOCONET_MASK_DATA;
}

static bool codec_matches_variable(const LocoNetMessageRaw *in, LocoNetOPCode opcode, uint8_t size) {
    return in->size == size && loconet_message_raw_opcode(in) == opcode && codec_arg1(in) == size;
}

static uint8_t codec_low7(uint16_t value) {
    return value & LOCONET_MASK_DATA;
}

static uint8_t codec_high7(uint16_t value) {
    return (value >> LOCONET_SHIFT_DATA_HIGH) & LOCONET_MASK_DATA;
}

static uint16_t codec_join14(uint8_t low, uint8_t high) {
    return (uint16_t)((high & LOCONET_MASK_DATA) << LOCONET_SHIFT_DATA_HIGH | (low & LOCONET_MASK_DATA));
}

static bool codec_functions_within(uint32_t functions, uint32_t allowed) {
    return (functions & ~allowed) == 0;
}

static uint8_t codec_functions_to_bits(uint32_t functions, int first, uint8_t mask) {
    return (uint8_t)(functions >> first) & mask;
}

static uint32_t codec_functions_from_bits(uint8_t byte, int first, uint8_t mask) {
    return (uint32_t)(byte & mask) << first;
}

static bool codec_direction_valid(LocoNetDirection direction) {
    return direction == LOCONET_DIRECTION_REVERSE || direction == LOCONET_DIRECTION_FORWARD;
}

static LocoNetDirection codec_direction(uint8_t dirf) {
    return codec_flag_set(dirf, LOCONET_MASK_DIRF_DIRECTION) ? LOCONET_DIRECTION_FORWARD : LOCONET_DIRECTION_REVERSE;
}

static uint8_t codec_dirf_byte(LocoNetDirection direction, uint32_t functions) {
    return codec_flag(direction == LOCONET_DIRECTION_FORWARD, LOCONET_MASK_DIRF_DIRECTION)
         | codec_flag((functions & LOCONET_FUNCTION(0)) != 0, LOCONET_MASK_DIRF_F0)
         | codec_functions_to_bits(functions, CODEC_FIRST_DIRF_FUNCTION, LOCONET_MASK_DIRF_F1_F4);
}

static uint32_t codec_dirf_functions(uint8_t dirf) {
    uint32_t f0 = codec_flag_set(dirf, LOCONET_MASK_DIRF_F0) ? LOCONET_FUNCTION(0) : 0;
    return f0 | codec_functions_from_bits(dirf, CODEC_FIRST_DIRF_FUNCTION, LOCONET_MASK_DIRF_F1_F4);
}

static uint8_t codec_sound_byte(uint32_t functions) {
    return codec_functions_to_bits(functions, CODEC_FIRST_SOUND_FUNCTION, LOCONET_MASK_SND_F5_F8);
}

static uint32_t codec_sound_functions(uint8_t sound) {
    return codec_functions_from_bits(sound, CODEC_FIRST_SOUND_FUNCTION, LOCONET_MASK_SND_F5_F8);
}

bool loconet_message_loco_speed_encode(const LocoNetMessageLocoSpeed *in, LocoNetMessageRaw *out) {
    if (!codec_seven_bit(in->slot) || !codec_seven_bit(in->speed)) return false;
    return codec_encode_four_byte(out, LOCONET_OPC_LOCO_SPD, in->slot, in->speed);
}

bool loconet_message_loco_speed_decode(const LocoNetMessageRaw *in, LocoNetMessageLocoSpeed *out) {
    if (!codec_matches(in, LOCONET_OPC_LOCO_SPD)) return false;
    out->slot = codec_arg1(in);
    out->speed = codec_arg2(in);
    return true;
}

static bool codec_loco_dirf_valid(const LocoNetMessageLocoDirf *in) {
    return codec_seven_bit(in->slot)
        && codec_direction_valid(in->direction)
        && codec_functions_within(in->functions, CODEC_FUNCTIONS_F0_F4);
}

bool loconet_message_loco_dirf_encode(const LocoNetMessageLocoDirf *in, LocoNetMessageRaw *out) {
    if (!codec_loco_dirf_valid(in)) return false;
    return codec_encode_four_byte(out, LOCONET_OPC_LOCO_DIRF, in->slot, codec_dirf_byte(in->direction, in->functions));
}

bool loconet_message_loco_dirf_decode(const LocoNetMessageRaw *in, LocoNetMessageLocoDirf *out) {
    if (!codec_matches(in, LOCONET_OPC_LOCO_DIRF)) return false;
    out->slot = codec_arg1(in);
    out->direction = codec_direction(codec_arg2(in));
    out->functions = codec_dirf_functions(codec_arg2(in));
    return true;
}

bool loconet_message_loco_sound_encode(const LocoNetMessageLocoSound *in, LocoNetMessageRaw *out) {
    if (!codec_seven_bit(in->slot) || !codec_functions_within(in->functions, CODEC_FUNCTIONS_F5_F8)) return false;
    return codec_encode_four_byte(out, LOCONET_OPC_LOCO_SND, in->slot, codec_sound_byte(in->functions));
}

bool loconet_message_loco_sound_decode(const LocoNetMessageRaw *in, LocoNetMessageLocoSound *out) {
    if (!codec_matches(in, LOCONET_OPC_LOCO_SND)) return false;
    out->slot = codec_arg1(in);
    out->functions = codec_sound_functions(codec_arg2(in));
    return true;
}

bool loconet_message_loco_f912_encode(const LocoNetMessageLocoF912 *in, LocoNetMessageRaw *out) {
    if (!codec_seven_bit(in->slot) || !codec_functions_within(in->functions, CODEC_FUNCTIONS_F9_F12)) return false;
    uint8_t bits = codec_functions_to_bits(in->functions, CODEC_FIRST_F912_FUNCTION, LOCONET_MASK_F912_F9_F12);
    return codec_encode_four_byte(out, LOCONET_OPC_LOCO_F912, in->slot, bits);
}

bool loconet_message_loco_f912_decode(const LocoNetMessageRaw *in, LocoNetMessageLocoF912 *out) {
    if (!codec_matches(in, LOCONET_OPC_LOCO_F912)) return false;
    out->slot = codec_arg1(in);
    out->functions = codec_functions_from_bits(codec_arg2(in), CODEC_FIRST_F912_FUNCTION, LOCONET_MASK_F912_F9_F12);
    return true;
}

bool loconet_message_loco_address_encode(const LocoNetMessageLocoAddress *in, LocoNetMessageRaw *out) {
    if (in->address > LOCONET_LOCO_ADDRESS_MAX) return false;
    return codec_encode_four_byte(out, LOCONET_OPC_LOCO_ADR, codec_high7(in->address), codec_low7(in->address));
}

bool loconet_message_loco_address_decode(const LocoNetMessageRaw *in, LocoNetMessageLocoAddress *out) {
    if (!codec_matches(in, LOCONET_OPC_LOCO_ADR)) return false;
    out->address = codec_join14(codec_arg2(in), codec_arg1(in));
    return true;
}

bool loconet_message_slot_data_request_encode(const LocoNetMessageSlotDataRequest *in, LocoNetMessageRaw *out) {
    if (!codec_seven_bit(in->slot)) return false;
    return codec_encode_four_byte(out, LOCONET_OPC_RQ_SL_DATA, in->slot, 0);
}

bool loconet_message_slot_data_request_decode(const LocoNetMessageRaw *in, LocoNetMessageSlotDataRequest *out) {
    if (!codec_matches(in, LOCONET_OPC_RQ_SL_DATA)) return false;
    out->slot = codec_arg1(in);
    return true;
}

static bool codec_slot_pair_encode(LocoNetOPCode opcode, uint8_t first, uint8_t second, LocoNetMessageRaw *out) {
    if (!codec_seven_bit(first) || !codec_seven_bit(second)) return false;
    return codec_encode_four_byte(out, opcode, first, second);
}

bool loconet_message_move_slots_encode(const LocoNetMessageMoveSlots *in, LocoNetMessageRaw *out) {
    return codec_slot_pair_encode(LOCONET_OPC_MOVE_SLOTS, in->source, in->destination, out);
}

bool loconet_message_move_slots_decode(const LocoNetMessageRaw *in, LocoNetMessageMoveSlots *out) {
    if (!codec_matches(in, LOCONET_OPC_MOVE_SLOTS)) return false;
    out->source = codec_arg1(in);
    out->destination = codec_arg2(in);
    return true;
}

static bool codec_slot_link_decode(LocoNetOPCode opcode, const LocoNetMessageRaw *in, LocoNetMessageSlotLink *out) {
    if (!codec_matches(in, opcode)) return false;
    out->slave = codec_arg1(in);
    out->master = codec_arg2(in);
    return true;
}

bool loconet_message_link_slots_encode(const LocoNetMessageSlotLink *in, LocoNetMessageRaw *out) {
    return codec_slot_pair_encode(LOCONET_OPC_LINK_SLOTS, in->slave, in->master, out);
}

bool loconet_message_link_slots_decode(const LocoNetMessageRaw *in, LocoNetMessageSlotLink *out) {
    return codec_slot_link_decode(LOCONET_OPC_LINK_SLOTS, in, out);
}

bool loconet_message_unlink_slots_encode(const LocoNetMessageSlotLink *in, LocoNetMessageRaw *out) {
    return codec_slot_pair_encode(LOCONET_OPC_UNLINK_SLOTS, in->slave, in->master, out);
}

bool loconet_message_unlink_slots_decode(const LocoNetMessageRaw *in, LocoNetMessageSlotLink *out) {
    return codec_slot_link_decode(LOCONET_OPC_UNLINK_SLOTS, in, out);
}

typedef struct CodecDecoderType {
    bool defined;
    LocoNetSpeedSteps speed_steps;
    bool advanced_consisting;
} CodecDecoderType;

static const CodecDecoderType codec_decoder_types[LOCONET_MASK_STAT1_DECODER_TYPE + 1] = {
    {true, LOCONET_SPEED_STEPS_28, false},
    {true, LOCONET_SPEED_STEPS_28_TRINARY, false},
    {true, LOCONET_SPEED_STEPS_14, false},
    {true, LOCONET_SPEED_STEPS_128, false},
    {true, LOCONET_SPEED_STEPS_28, true},
    {false, LOCONET_SPEED_STEPS_28, false},
    {false, LOCONET_SPEED_STEPS_28, false},
    {true, LOCONET_SPEED_STEPS_128, true},
};

static bool codec_decoder_type_is(const CodecDecoderType *type, const LocoNetSlotStatus *status) {
    return type->defined
        && type->speed_steps == status->speed_steps
        && type->advanced_consisting == status->advanced_consisting;
}

static bool codec_decoder_type_code(const LocoNetSlotStatus *status, uint8_t *code) {
    for (uint8_t i = 0; i <= LOCONET_MASK_STAT1_DECODER_TYPE; i++) {
        if (!codec_decoder_type_is(&codec_decoder_types[i], status)) continue;
        *code = i;
        return true;
    }
    return false;
}

static bool codec_slot_activity_valid(LocoNetSlotActivity activity) {
    return activity == LOCONET_SLOT_ACTIVITY_FREE
        || activity == LOCONET_SLOT_ACTIVITY_COMMON
        || activity == LOCONET_SLOT_ACTIVITY_IDLE
        || activity == LOCONET_SLOT_ACTIVITY_IN_USE;
}

static bool codec_slot_consist_valid(LocoNetSlotConsist consist) {
    return consist == LOCONET_SLOT_CONSIST_NONE
        || consist == LOCONET_SLOT_CONSIST_TOP
        || consist == LOCONET_SLOT_CONSIST_MID
        || consist == LOCONET_SLOT_CONSIST_MEMBER;
}

static bool codec_linked_up(LocoNetSlotConsist consist) {
    return consist == LOCONET_SLOT_CONSIST_MID || consist == LOCONET_SLOT_CONSIST_MEMBER;
}

static bool codec_linked_down(LocoNetSlotConsist consist) {
    return consist == LOCONET_SLOT_CONSIST_MID || consist == LOCONET_SLOT_CONSIST_TOP;
}

static LocoNetSlotConsist codec_slot_consist(uint8_t stat1) {
    bool up = codec_flag_set(stat1, LOCONET_MASK_STAT1_CONUP);
    bool down = codec_flag_set(stat1, LOCONET_MASK_STAT1_CONDN);
    if (up && down) return LOCONET_SLOT_CONSIST_MID;
    if (down) return LOCONET_SLOT_CONSIST_TOP;
    if (up) return LOCONET_SLOT_CONSIST_MEMBER;
    return LOCONET_SLOT_CONSIST_NONE;
}

static bool codec_stat1_byte(const LocoNetSlotStatus *status, uint8_t *stat1) {
    uint8_t decoder_type;
    if (!codec_slot_activity_valid(status->activity) || !codec_slot_consist_valid(status->consist)) return false;
    if (!codec_decoder_type_code(status, &decoder_type)) return false;
    *stat1 = codec_flag(codec_linked_up(status->consist), LOCONET_MASK_STAT1_CONUP)
           | (uint8_t)(status->activity << LOCONET_SHIFT_STAT1_ACTIVITY)
           | codec_flag(codec_linked_down(status->consist), LOCONET_MASK_STAT1_CONDN)
           | decoder_type;
    return true;
}

static bool codec_slot_status(uint8_t stat1, LocoNetSlotStatus *out) {
    const CodecDecoderType *type = &codec_decoder_types[stat1 & LOCONET_MASK_STAT1_DECODER_TYPE];
    if (!type->defined) return false;
    out->activity = (LocoNetSlotActivity)((stat1 & LOCONET_MASK_STAT1_ACTIVITY) >> LOCONET_SHIFT_STAT1_ACTIVITY);
    out->consist = codec_slot_consist(stat1);
    out->speed_steps = type->speed_steps;
    out->advanced_consisting = type->advanced_consisting;
    return true;
}

bool loconet_message_slot_status_encode(const LocoNetMessageSlotStatus *in, LocoNetMessageRaw *out) {
    uint8_t stat1;
    if (!codec_seven_bit(in->slot) || !codec_stat1_byte(&in->status, &stat1)) return false;
    return codec_encode_four_byte(out, LOCONET_OPC_SLOT_STAT1, in->slot, stat1);
}

bool loconet_message_slot_status_decode(const LocoNetMessageRaw *in, LocoNetMessageSlotStatus *out) {
    if (!codec_matches(in, LOCONET_OPC_SLOT_STAT1)) return false;
    out->slot = codec_arg1(in);
    return codec_slot_status(codec_arg2(in), &out->status);
}

static uint8_t codec_track_byte(const LocoNetTrackStatus *track) {
    return codec_flag(track->power, LOCONET_MASK_TRK_POWER)
         | codec_flag(track->running, LOCONET_MASK_TRK_IDLE)
         | codec_flag(track->loconet_1_1, LOCONET_MASK_TRK_MLOK1)
         | codec_flag(track->programming_busy, LOCONET_MASK_TRK_PROG_BUSY);
}

static LocoNetTrackStatus codec_track_status(uint8_t trk) {
    LocoNetTrackStatus track;
    track.power = codec_flag_set(trk, LOCONET_MASK_TRK_POWER);
    track.running = codec_flag_set(trk, LOCONET_MASK_TRK_IDLE);
    track.loconet_1_1 = codec_flag_set(trk, LOCONET_MASK_TRK_MLOK1);
    track.programming_busy = codec_flag_set(trk, LOCONET_MASK_TRK_PROG_BUSY);
    return track;
}

static uint8_t codec_status2_byte(const LocoNetSlotStatus2 *status2) {
    return codec_flag(status2->expansion, LOCONET_MASK_SS2_EXPANSION)
         | codec_flag(status2->not_id, LOCONET_MASK_SS2_NOT_ID)
         | codec_flag(status2->advanced_consist_suppressed, LOCONET_MASK_SS2_ADVANCED_CONSIST_SUPPRESSED);
}

static LocoNetSlotStatus2 codec_slot_status2(uint8_t ss2) {
    LocoNetSlotStatus2 status2;
    status2.expansion = codec_flag_set(ss2, LOCONET_MASK_SS2_EXPANSION);
    status2.not_id = codec_flag_set(ss2, LOCONET_MASK_SS2_NOT_ID);
    status2.advanced_consist_suppressed = codec_flag_set(ss2, LOCONET_MASK_SS2_ADVANCED_CONSIST_SUPPRESSED);
    return status2;
}

static bool codec_slot_has_loco_layout(uint8_t slot) {
    return codec_seven_bit(slot)
        && slot != LOCONET_SLOT_MASTER_CONFIG
        && slot != LOCONET_SLOT_FAST_CLOCK
        && slot != LOCONET_SLOT_PROGRAMMER;
}

static bool codec_slot_data_valid(const LocoNetMessageSlotData *in) {
    return codec_slot_has_loco_layout(in->slot)
        && in->address <= LOCONET_LOCO_ADDRESS_MAX
        && codec_seven_bit(in->speed)
        && codec_direction_valid(in->direction)
        && codec_functions_within(in->functions, CODEC_FUNCTIONS_F0_F8)
        && in->throttle_id <= LOCONET_THROTTLE_ID_MAX;
}

static bool codec_slot_data_encode(LocoNetOPCode opcode, const LocoNetMessageSlotData *in, LocoNetMessageRaw *out) {
    uint8_t stat1;
    if (!codec_slot_data_valid(in) || !codec_stat1_byte(&in->status, &stat1)) return false;
    codec_begin(out, opcode);
    loconet_message_raw_add(out, LOCONET_SLOT_DATA_SIZE);
    loconet_message_raw_add(out, in->slot);
    loconet_message_raw_add(out, stat1);
    loconet_message_raw_add(out, codec_low7(in->address));
    loconet_message_raw_add(out, in->speed);
    loconet_message_raw_add(out, codec_dirf_byte(in->direction, in->functions));
    loconet_message_raw_add(out, codec_track_byte(&in->track));
    loconet_message_raw_add(out, codec_status2_byte(&in->status2));
    loconet_message_raw_add(out, codec_high7(in->address));
    loconet_message_raw_add(out, codec_sound_byte(in->functions));
    loconet_message_raw_add(out, codec_low7(in->throttle_id));
    loconet_message_raw_add(out, codec_high7(in->throttle_id));
    return loconet_message_raw_seal(out);
}

static bool codec_slot_data_decode(LocoNetOPCode opcode, const LocoNetMessageRaw *in, LocoNetMessageSlotData *out) {
    if (!codec_matches_variable(in, opcode, LOCONET_SLOT_DATA_SIZE)) return false;
    const uint8_t *data = in->data;
    if (!codec_slot_has_loco_layout(data[CODEC_SLOT_DATA_SLOT])) return false;
    if (!codec_slot_status(data[CODEC_SLOT_DATA_STAT1], &out->status)) return false;
    out->slot = data[CODEC_SLOT_DATA_SLOT];
    out->address = codec_join14(data[CODEC_SLOT_DATA_ADR], data[CODEC_SLOT_DATA_ADR2]);
    out->speed = data[CODEC_SLOT_DATA_SPD];
    out->direction = codec_direction(data[CODEC_SLOT_DATA_DIRF]);
    out->functions = codec_dirf_functions(data[CODEC_SLOT_DATA_DIRF]) | codec_sound_functions(data[CODEC_SLOT_DATA_SND]);
    out->track = codec_track_status(data[CODEC_SLOT_DATA_TRK]);
    out->status2 = codec_slot_status2(data[CODEC_SLOT_DATA_SS2]);
    out->throttle_id = codec_join14(data[CODEC_SLOT_DATA_ID1], data[CODEC_SLOT_DATA_ID2]);
    return true;
}

bool loconet_message_slot_data_read_encode(const LocoNetMessageSlotData *in, LocoNetMessageRaw *out) {
    return codec_slot_data_encode(LOCONET_OPC_SL_RD_DATA, in, out);
}

bool loconet_message_slot_data_read_decode(const LocoNetMessageRaw *in, LocoNetMessageSlotData *out) {
    return codec_slot_data_decode(LOCONET_OPC_SL_RD_DATA, in, out);
}

bool loconet_message_slot_data_write_encode(const LocoNetMessageSlotData *in, LocoNetMessageRaw *out) {
    return codec_slot_data_encode(LOCONET_OPC_WR_SL_DATA, in, out);
}

bool loconet_message_slot_data_write_decode(const LocoNetMessageRaw *in, LocoNetMessageSlotData *out) {
    return codec_slot_data_decode(LOCONET_OPC_WR_SL_DATA, in, out);
}

static bool codec_immediate_size_valid(uint8_t size) {
    return size >= CODEC_IMM_PACKET_MIN_BYTES && size <= LOCONET_IMM_PACKET_MAX_BYTES;
}

static uint8_t codec_immediate_byte(const LocoNetMessageImmediatePacket *in, uint8_t index) {
    return index < in->size ? in->packet[index] : 0;
}

static uint8_t codec_immediate_dhi(const LocoNetMessageImmediatePacket *in) {
    uint8_t dhi = LOCONET_MASK_IMM_DHI_FIXED;
    for (uint8_t i = 0; i < in->size; i++) {
        dhi |= codec_flag(codec_flag_set(in->packet[i], CODEC_IMM_BYTE_HIGH_BIT), (uint8_t)(1 << i));
    }
    return dhi;
}

static uint8_t codec_immediate_reps(const LocoNetMessageImmediatePacket *in) {
    return (uint8_t)(in->size << LOCONET_SHIFT_IMM_REPS_COUNT) | in->repeat;
}

bool loconet_message_immediate_packet_encode(const LocoNetMessageImmediatePacket *in, LocoNetMessageRaw *out) {
    if (!codec_immediate_size_valid(in->size) || in->repeat > LOCONET_IMM_PACKET_MAX_REPEAT) return false;
    codec_begin(out, LOCONET_OPC_IMM_PACKET);
    loconet_message_raw_add(out, LOCONET_IMM_PACKET_SIZE);
    loconet_message_raw_add(out, LOCONET_IMM_PACKET_MARKER);
    loconet_message_raw_add(out, codec_immediate_reps(in));
    loconet_message_raw_add(out, codec_immediate_dhi(in));
    for (uint8_t i = 0; i < LOCONET_IMM_PACKET_MAX_BYTES; i++) {
        loconet_message_raw_add(out, codec_immediate_byte(in, i) & LOCONET_MASK_DATA);
    }
    return loconet_message_raw_seal(out);
}

static bool codec_is_immediate_packet(const LocoNetMessageRaw *in) {
    return codec_matches_variable(in, LOCONET_OPC_IMM_PACKET, LOCONET_IMM_PACKET_SIZE)
        && in->data[CODEC_IMM_PACKET_MARKER_INDEX] == LOCONET_IMM_PACKET_MARKER;
}

static uint8_t codec_immediate_restore_bit7(uint8_t dhi, uint8_t index) {
    return codec_flag(codec_flag_set(dhi, (uint8_t)(1 << index)), CODEC_IMM_BYTE_HIGH_BIT);
}

bool loconet_message_immediate_packet_decode(const LocoNetMessageRaw *in, LocoNetMessageImmediatePacket *out) {
    if (!codec_is_immediate_packet(in)) return false;
    uint8_t reps = in->data[CODEC_IMM_PACKET_REPS_INDEX];
    uint8_t dhi = in->data[CODEC_IMM_PACKET_DHI_INDEX];
    uint8_t size = (reps & LOCONET_MASK_IMM_REPS_COUNT) >> LOCONET_SHIFT_IMM_REPS_COUNT;
    if (!codec_immediate_size_valid(size)) return false;
    out->size = size;
    out->repeat = reps & LOCONET_MASK_IMM_REPS_REPEAT;
    for (uint8_t i = 0; i < LOCONET_IMM_PACKET_MAX_BYTES; i++) {
        uint8_t im = in->data[CODEC_IMM_PACKET_FIRST_BYTE_INDEX + i];
        out->packet[i] = i < size ? (uint8_t)(im | codec_immediate_restore_bit7(dhi, i)) : 0;
    }
    return true;
}
