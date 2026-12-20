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

static bool codec_encode_two_byte(LocoNetMessageRaw *out, LocoNetOPCode opcode) {
    out->size = 0;
    loconet_message_raw_add(out, opcode);
    return loconet_message_raw_seal(out);
}

static bool codec_encode_four_byte(LocoNetMessageRaw *out, LocoNetOPCode opcode, uint8_t arg1, uint8_t arg2) {
    out->size = 0;
    loconet_message_raw_add(out, opcode);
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
