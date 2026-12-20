/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "loconet.h"

const char *loconet_version(void) {
    return LOCONET_VERSION;
}

static const int opcode_lengths_by_length_bits[] = {2, 4, 6, LOCONET_MESSAGE_LENGTH_NOT_FIXED};

static bool opcode_flag_set(const uint8_t byte) {
    return (byte & LOCONET_MASK_ANY_OPCODE) != 0;
}

int loconet_opcode_length(const uint8_t opcode) {
    if (!opcode_flag_set(opcode)) return LOCONET_MESSAGE_LENGTH_NOT_FIXED;
    return opcode_lengths_by_length_bits[(opcode & LOCONET_MASK_OPCODE_LENGTH) >> LOCONET_SHIFT_OPCODE_LENGTH];
}

#define OPCODE_NAME(opcode) [(opcode) & LOCONET_MASK_DATA]
#define NAME_UNKNOWN "UNKNOWN"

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

const char *loconet_opcode_to_string(const uint8_t opcode) {
    if (!opcode_flag_set(opcode)) return NAME_UNKNOWN;
    const char *const name = opcode_names[opcode & LOCONET_MASK_DATA];
    return name ? name : NAME_UNKNOWN;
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

bool loconet_message_raw_add(LocoNetMessageRaw *raw, const uint8_t byte) {
    if (message_raw_full(raw)) return false;
    raw->data[raw->size++] = byte;
    return true;
}

bool loconet_message_raw_checksum_ok(const LocoNetMessageRaw *raw) {
    return raw->size >= LOCONET_MESSAGE_MIN_SIZE && message_raw_xor(raw) == LOCONET_CHECKSUM_RESULT;
}

static bool message_raw_length_ok(const LocoNetMessageRaw *raw) {
    const int fixed = loconet_opcode_length(raw->data[0]);
    if (fixed != LOCONET_MESSAGE_LENGTH_NOT_FIXED) return raw->size == fixed;
    return raw->size >= LOCONET_MESSAGE_MIN_VARIABLE_SIZE && raw->data[1] == raw->size;
}

static bool message_raw_data_bytes_ok(const LocoNetMessageRaw *raw) {
    for (uint8_t i = 1; i < raw->size; i++) {
        if (opcode_flag_set(raw->data[i])) return false;
    }
    return true;
}

bool loconet_message_raw_valid(const LocoNetMessageRaw *raw) {
    return raw->size >= LOCONET_MESSAGE_MIN_SIZE
        && opcode_flag_set(raw->data[0])
        && message_raw_length_ok(raw)
        && message_raw_data_bytes_ok(raw)
        && loconet_message_raw_checksum_ok(raw);
}

bool loconet_message_raw_seal(LocoNetMessageRaw *raw) {
    const uint8_t checksum = LOCONET_CHECKSUM_RESULT ^ message_raw_xor(raw);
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

static bool framer_length_valid(const uint8_t length) {
    return length >= LOCONET_MESSAGE_MIN_VARIABLE_SIZE;
}

static LocoNetFramerResult framer_start_packet(LocoNetFramer *framer, const uint8_t opcode) {
    const bool abandoned = framer_in_progress(framer);
    loconet_framer_reset(framer);
    loconet_message_raw_add(&framer->partial, opcode);
    framer->expected = (uint8_t)loconet_opcode_length(opcode);
    return abandoned ? LOCONET_FRAMER_DROPPED : LOCONET_FRAMER_NEED_MORE;
}

static LocoNetFramerResult framer_accept_length(LocoNetFramer *framer, const uint8_t length) {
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

LocoNetFramerResult loconet_framer_push(LocoNetFramer *framer, const uint8_t byte, LocoNetMessageRaw *out) {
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

#define CODEC_BYTE_BIT7 0x80
#define CODEC_CV_HIGH_SHIFT 8
#define CODEC_FUNCTIONS(first, count) ((((uint32_t)1 << (count)) - 1) << (first))
#define CODEC_FUNCTIONS_F0_F4 CODEC_FUNCTIONS(0, 5)
#define CODEC_FUNCTIONS_F0_F8 CODEC_FUNCTIONS(0, 9)
#define CODEC_FUNCTIONS_F5_F8 CODEC_FUNCTIONS(5, 4)
#define CODEC_FUNCTIONS_F9_F12 CODEC_FUNCTIONS(9, 4)
#define CODEC_FIRST_DIRF_FUNCTION 1
#define CODEC_FIRST_SOUND_FUNCTION 5
#define CODEC_FIRST_F912_FUNCTION 9
#define CODEC_IMM_PACKET_MIN_BYTES 1
#define CODEC_FAST_CLOCK_MINUTES_BASE ((256 - LOCONET_FAST_CLOCK_MINUTES) & LOCONET_MASK_DATA)
#define CODEC_FAST_CLOCK_HOURS_BASE ((256 - LOCONET_FAST_CLOCK_HOURS) & LOCONET_MASK_DATA)
#define CODEC_PCMD_TYPE (LOCONET_MASK_PCMD_BYTE | LOCONET_MASK_PCMD_TY1 | LOCONET_MASK_PCMD_TY0 | LOCONET_MASK_PCMD_OPS)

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
    CODEC_SLOT_MESSAGE_LENGTH,
};

enum CodecProgrammerIndex {
    CODEC_PROGRAMMER_SLOT = 2,
    CODEC_PROGRAMMER_PCMD,
    CODEC_PROGRAMMER_PSTAT,
    CODEC_PROGRAMMER_HOPSA,
    CODEC_PROGRAMMER_LOPSA,
    CODEC_PROGRAMMER_TRK,
    CODEC_PROGRAMMER_CVH,
    CODEC_PROGRAMMER_CVL,
    CODEC_PROGRAMMER_DATA7,
};

enum CodecFastClockIndex {
    CODEC_FAST_CLOCK_SLOT = 2,
    CODEC_FAST_CLOCK_RATE,
    CODEC_FAST_CLOCK_FRAC_MINSL,
    CODEC_FAST_CLOCK_FRAC_MINSH,
    CODEC_FAST_CLOCK_MINS,
    CODEC_FAST_CLOCK_TRK,
    CODEC_FAST_CLOCK_HRS,
    CODEC_FAST_CLOCK_DAYS,
    CODEC_FAST_CLOCK_CLK_CNTRL,
    CODEC_FAST_CLOCK_ID1,
    CODEC_FAST_CLOCK_ID2,
};

enum CodecImmediatePacketIndex {
    CODEC_IMM_PACKET_MARKER_INDEX = 2,
    CODEC_IMM_PACKET_REPS_INDEX,
    CODEC_IMM_PACKET_DHI_INDEX,
    CODEC_IMM_PACKET_FIRST_BYTE_INDEX,
};

static bool codec_matches(const LocoNetMessageRaw *in, const LocoNetOPCode opcode) {
    return in->size == loconet_opcode_length(opcode) && loconet_message_raw_opcode(in) == opcode;
}

static bool codec_matches_variable(const LocoNetMessageRaw *in, const LocoNetOPCode opcode, const uint8_t size) {
    return in->size == size && loconet_message_raw_opcode(in) == opcode && in->data[1] == size;
}

static uint8_t codec_arg1(const LocoNetMessageRaw *in) {
    return in->data[1];
}

static uint8_t codec_arg2(const LocoNetMessageRaw *in) {
    return in->data[2];
}

static void codec_begin(LocoNetMessageRaw *out, const LocoNetOPCode opcode) {
    out->size = 0;
    loconet_message_raw_add(out, opcode);
}

static bool codec_encode_two_byte(LocoNetMessageRaw *out, const LocoNetOPCode opcode) {
    codec_begin(out, opcode);
    return loconet_message_raw_seal(out);
}

static bool codec_encode_four_byte(LocoNetMessageRaw *out, const LocoNetOPCode opcode, const uint8_t arg1,
                                   const uint8_t arg2) {
    codec_begin(out, opcode);
    loconet_message_raw_add(out, arg1);
    loconet_message_raw_add(out, arg2);
    return loconet_message_raw_seal(out);
}

static uint8_t codec_flag(const bool set, const uint8_t mask) {
    return set ? mask : 0;
}

static bool codec_flag_set(const uint8_t byte, const uint8_t mask) {
    return (byte & mask) != 0;
}

static bool codec_seven_bit(const uint16_t value) {
    return value <= LOCONET_MASK_DATA;
}

static uint8_t codec_low7(const uint16_t value) {
    return value & LOCONET_MASK_DATA;
}

static uint8_t codec_high7(const uint16_t value) {
    return (value >> LOCONET_SHIFT_DATA_HIGH) & LOCONET_MASK_DATA;
}

static uint16_t codec_join14(const uint8_t low, const uint8_t high) {
    return (uint16_t)((high & LOCONET_MASK_DATA) << LOCONET_SHIFT_DATA_HIGH | (low & LOCONET_MASK_DATA));
}

static uint8_t codec_address_lsb(const uint16_t index) {
    return index & LOCONET_MASK_ADDRESS_LSB;
}

static uint8_t codec_address_msb(const uint16_t index) {
    return (index >> LOCONET_SHIFT_ADDRESS_MSB) & LOCONET_MASK_ADDRESS_MSB;
}

static uint16_t codec_address_index(const LocoNetMessageRaw *in) {
    const uint16_t msb = codec_arg2(in) & LOCONET_MASK_ADDRESS_MSB;
    const uint16_t lsb = codec_arg1(in) & LOCONET_MASK_ADDRESS_LSB;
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

static bool codec_address_valid(const uint16_t address) {
    return address >= LOCONET_ADDRESS_MIN && address <= LOCONET_ADDRESS_MAX;
}

static uint16_t codec_index(const uint16_t address) {
    return address - LOCONET_ADDRESS_MIN;
}

static uint16_t codec_address(const LocoNetMessageRaw *in) {
    return codec_address_index(in) + LOCONET_ADDRESS_MIN;
}

static bool codec_switch_direction_valid(const LocoNetSwitchDirection direction) {
    return direction == LOCONET_SWITCH_DIRECTION_THROWN || direction == LOCONET_SWITCH_DIRECTION_CLOSED;
}

static bool codec_switch_output_valid(const LocoNetSwitchOutput output) {
    return output == LOCONET_SWITCH_OUTPUT_OFF || output == LOCONET_SWITCH_OUTPUT_ON;
}

static LocoNetSwitchDirection codec_switch_direction(const uint8_t control) {
    return codec_flag_set(control, LOCONET_MASK_SW_DIRECTION) ? LOCONET_SWITCH_DIRECTION_CLOSED
                                                              : LOCONET_SWITCH_DIRECTION_THROWN;
}

static LocoNetSwitchOutput codec_switch_output(const bool on) {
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

static bool codec_switch_request_encode(const LocoNetOPCode opcode, const LocoNetMessageSwitchRequest *in,
                                        LocoNetMessageRaw *out) {
    if (!codec_switch_request_valid(in)) return false;
    const uint16_t index = codec_index(in->address);
    const uint8_t arg2 = codec_address_msb(index) | codec_switch_request_control(in);
    return codec_encode_four_byte(out, opcode, codec_address_lsb(index), arg2);
}

static bool codec_switch_request_decode(const LocoNetOPCode opcode, const LocoNetMessageRaw *in,
                                        LocoNetMessageSwitchRequest *out) {
    if (!codec_matches(in, opcode)) return false;
    *out = (LocoNetMessageSwitchRequest){
        .address = codec_address(in),
        .direction = codec_switch_direction(codec_arg2(in)),
        .output = codec_switch_output(codec_flag_set(codec_arg2(in), LOCONET_MASK_SW_OUTPUT)),
    };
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
    const uint16_t index = codec_index(in->address);
    return codec_encode_four_byte(out, LOCONET_OPC_SW_STATE, codec_address_lsb(index), codec_address_msb(index));
}

bool loconet_message_switch_state_request_decode(const LocoNetMessageRaw *in, LocoNetMessageSwitchStateRequest *out) {
    if (!codec_matches(in, LOCONET_OPC_SW_STATE)) return false;
    *out = (LocoNetMessageSwitchStateRequest){.address = codec_address(in)};
    return true;
}

static bool codec_input_source_valid(const LocoNetInputSource source) {
    return source == LOCONET_INPUT_SOURCE_AUX || source == LOCONET_INPUT_SOURCE_SWITCH;
}

static bool codec_input_state_valid(const LocoNetInputState state) {
    return state == LOCONET_INPUT_STATE_OFF || state == LOCONET_INPUT_STATE_ON;
}

static LocoNetInputSource codec_input_source(const uint8_t control) {
    return codec_flag_set(control, LOCONET_MASK_INPUT_SOURCE) ? LOCONET_INPUT_SOURCE_SWITCH : LOCONET_INPUT_SOURCE_AUX;
}

static LocoNetInputState codec_input_state(const uint8_t control) {
    return codec_flag_set(control, LOCONET_MASK_INPUT_STATE) ? LOCONET_INPUT_STATE_ON : LOCONET_INPUT_STATE_OFF;
}

static bool codec_input_valid(const uint16_t address, const LocoNetInputSource source, const LocoNetInputState state) {
    return codec_address_valid(address) && codec_input_source_valid(source) && codec_input_state_valid(state);
}

static uint8_t codec_input_control(const LocoNetInputSource source, const LocoNetInputState state) {
    return codec_flag(source == LOCONET_INPUT_SOURCE_SWITCH, LOCONET_MASK_INPUT_SOURCE)
         | codec_flag(state == LOCONET_INPUT_STATE_ON, LOCONET_MASK_INPUT_STATE);
}

static bool codec_input_encode(const LocoNetOPCode opcode, const uint8_t form, const uint16_t address,
                               const LocoNetInputSource source, const LocoNetInputState state, LocoNetMessageRaw *out) {
    if (!codec_input_valid(address, source, state)) return false;
    const uint16_t index = codec_index(address);
    const uint8_t arg2 = form | codec_address_msb(index) | codec_input_control(source, state);
    return codec_encode_four_byte(out, opcode, codec_address_lsb(index), arg2);
}

static bool codec_is_switch_input_report(const LocoNetMessageRaw *in) {
    return codec_matches(in, LOCONET_OPC_SW_REP) && codec_flag_set(codec_arg2(in), LOCONET_MASK_SW_REPORT_INPUT);
}

static bool codec_is_switch_output_report(const LocoNetMessageRaw *in) {
    return codec_matches(in, LOCONET_OPC_SW_REP) && !codec_flag_set(codec_arg2(in), LOCONET_MASK_SW_REPORT_INPUT);
}

bool loconet_message_switch_input_report_encode(const LocoNetMessageSwitchInputReport *in, LocoNetMessageRaw *out) {
    return codec_input_encode(
        LOCONET_OPC_SW_REP, LOCONET_MASK_SW_REPORT_INPUT, in->address, in->source, in->state, out);
}

bool loconet_message_switch_input_report_decode(const LocoNetMessageRaw *in, LocoNetMessageSwitchInputReport *out) {
    if (!codec_is_switch_input_report(in)) return false;
    *out = (LocoNetMessageSwitchInputReport){
        .address = codec_address(in),
        .source = codec_input_source(codec_arg2(in)),
        .state = codec_input_state(codec_arg2(in)),
    };
    return true;
}

static bool codec_switch_output_report_valid(const LocoNetMessageSwitchOutputReport *in) {
    return codec_address_valid(in->address)
        && codec_switch_output_valid(in->closed)
        && codec_switch_output_valid(in->thrown);
}

bool loconet_message_switch_output_report_encode(const LocoNetMessageSwitchOutputReport *in, LocoNetMessageRaw *out) {
    if (!codec_switch_output_report_valid(in)) return false;
    const uint16_t index = codec_index(in->address);
    const uint8_t arg2 = codec_address_msb(index)
                       | codec_flag(in->closed == LOCONET_SWITCH_OUTPUT_ON, LOCONET_MASK_SW_REPORT_CLOSED)
                       | codec_flag(in->thrown == LOCONET_SWITCH_OUTPUT_ON, LOCONET_MASK_SW_REPORT_THROWN);
    return codec_encode_four_byte(out, LOCONET_OPC_SW_REP, codec_address_lsb(index), arg2);
}

bool loconet_message_switch_output_report_decode(const LocoNetMessageRaw *in, LocoNetMessageSwitchOutputReport *out) {
    if (!codec_is_switch_output_report(in)) return false;
    *out = (LocoNetMessageSwitchOutputReport){
        .address = codec_address(in),
        .closed = codec_switch_output(codec_flag_set(codec_arg2(in), LOCONET_MASK_SW_REPORT_CLOSED)),
        .thrown = codec_switch_output(codec_flag_set(codec_arg2(in), LOCONET_MASK_SW_REPORT_THROWN)),
    };
    return true;
}

bool loconet_message_input_report_encode(const LocoNetMessageInputReport *in, LocoNetMessageRaw *out) {
    return codec_input_encode(
        LOCONET_OPC_INPUT_REP, LOCONET_MASK_INPUT_CONTROL, in->address, in->source, in->state, out);
}

bool loconet_message_input_report_decode(const LocoNetMessageRaw *in, LocoNetMessageInputReport *out) {
    if (!codec_matches(in, LOCONET_OPC_INPUT_REP)) return false;
    *out = (LocoNetMessageInputReport){
        .address = codec_address(in),
        .source = codec_input_source(codec_arg2(in)),
        .state = codec_input_state(codec_arg2(in)),
    };
    return true;
}

static bool codec_long_ack_valid(const LocoNetMessageLongAck *in) {
    return opcode_flag_set(in->opcode) && codec_seven_bit(in->response);
}

bool loconet_message_long_ack_encode(const LocoNetMessageLongAck *in, LocoNetMessageRaw *out) {
    if (!codec_long_ack_valid(in)) return false;
    return codec_encode_four_byte(out, LOCONET_OPC_LONG_ACK, in->opcode & LOCONET_MASK_DATA, in->response);
}

bool loconet_message_long_ack_decode(const LocoNetMessageRaw *in, LocoNetMessageLongAck *out) {
    if (!codec_matches(in, LOCONET_OPC_LONG_ACK)) return false;
    *out = (LocoNetMessageLongAck){
        .opcode = codec_arg1(in) | LOCONET_MASK_ANY_OPCODE,
        .response = codec_arg2(in),
    };
    return true;
}

static bool codec_functions_within(const uint32_t functions, const uint32_t allowed) {
    return (functions & ~allowed) == 0;
}

static uint8_t codec_functions_to_bits(const uint32_t functions, const int first, const uint8_t mask) {
    return (uint8_t)(functions >> first) & mask;
}

static uint32_t codec_functions_from_bits(const uint8_t byte, const int first, const uint8_t mask) {
    return (uint32_t)(byte & mask) << first;
}

static bool codec_direction_valid(const LocoNetDirection direction) {
    return direction == LOCONET_DIRECTION_REVERSE || direction == LOCONET_DIRECTION_FORWARD;
}

static LocoNetDirection codec_direction(const uint8_t dirf) {
    return codec_flag_set(dirf, LOCONET_MASK_DIRF_DIRECTION) ? LOCONET_DIRECTION_FORWARD : LOCONET_DIRECTION_REVERSE;
}

static uint8_t codec_dirf_function_bits(const uint32_t functions) {
    return codec_flag((functions & LOCONET_FUNCTION(0)) != 0, LOCONET_MASK_DIRF_F0)
         | codec_functions_to_bits(functions, CODEC_FIRST_DIRF_FUNCTION, LOCONET_MASK_DIRF_F1_F4);
}

static uint8_t codec_dirf_byte(const LocoNetDirection direction, const uint32_t functions) {
    return codec_flag(direction == LOCONET_DIRECTION_FORWARD, LOCONET_MASK_DIRF_DIRECTION)
         | codec_dirf_function_bits(functions);
}

static uint32_t codec_dirf_functions(const uint8_t dirf) {
    const uint32_t f0 = codec_flag_set(dirf, LOCONET_MASK_DIRF_F0) ? LOCONET_FUNCTION(0) : 0;
    return f0 | codec_functions_from_bits(dirf, CODEC_FIRST_DIRF_FUNCTION, LOCONET_MASK_DIRF_F1_F4);
}

static uint8_t codec_sound_byte(const uint32_t functions) {
    return codec_functions_to_bits(functions, CODEC_FIRST_SOUND_FUNCTION, LOCONET_MASK_SND_F5_F8);
}

static uint32_t codec_sound_functions(const uint8_t sound) {
    return codec_functions_from_bits(sound, CODEC_FIRST_SOUND_FUNCTION, LOCONET_MASK_SND_F5_F8);
}

bool loconet_message_loco_speed_encode(const LocoNetMessageLocoSpeed *in, LocoNetMessageRaw *out) {
    if (!codec_seven_bit(in->slot) || !codec_seven_bit(in->speed)) return false;
    return codec_encode_four_byte(out, LOCONET_OPC_LOCO_SPD, in->slot, in->speed);
}

bool loconet_message_loco_speed_decode(const LocoNetMessageRaw *in, LocoNetMessageLocoSpeed *out) {
    if (!codec_matches(in, LOCONET_OPC_LOCO_SPD)) return false;
    *out = (LocoNetMessageLocoSpeed){.slot = codec_arg1(in), .speed = codec_arg2(in)};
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
    *out = (LocoNetMessageLocoDirf){
        .slot = codec_arg1(in),
        .direction = codec_direction(codec_arg2(in)),
        .functions = codec_dirf_functions(codec_arg2(in)),
    };
    return true;
}

bool loconet_message_loco_sound_encode(const LocoNetMessageLocoSound *in, LocoNetMessageRaw *out) {
    if (!codec_seven_bit(in->slot) || !codec_functions_within(in->functions, CODEC_FUNCTIONS_F5_F8)) return false;
    return codec_encode_four_byte(out, LOCONET_OPC_LOCO_SND, in->slot, codec_sound_byte(in->functions));
}

bool loconet_message_loco_sound_decode(const LocoNetMessageRaw *in, LocoNetMessageLocoSound *out) {
    if (!codec_matches(in, LOCONET_OPC_LOCO_SND)) return false;
    *out = (LocoNetMessageLocoSound){.slot = codec_arg1(in), .functions = codec_sound_functions(codec_arg2(in))};
    return true;
}

bool loconet_message_loco_f912_encode(const LocoNetMessageLocoF912 *in, LocoNetMessageRaw *out) {
    if (!codec_seven_bit(in->slot) || !codec_functions_within(in->functions, CODEC_FUNCTIONS_F9_F12)) return false;
    const uint8_t bits = codec_functions_to_bits(in->functions, CODEC_FIRST_F912_FUNCTION, LOCONET_MASK_F912_F9_F12);
    return codec_encode_four_byte(out, LOCONET_OPC_LOCO_F912, in->slot, bits);
}

bool loconet_message_loco_f912_decode(const LocoNetMessageRaw *in, LocoNetMessageLocoF912 *out) {
    if (!codec_matches(in, LOCONET_OPC_LOCO_F912)) return false;
    *out = (LocoNetMessageLocoF912){
        .slot = codec_arg1(in),
        .functions = codec_functions_from_bits(codec_arg2(in), CODEC_FIRST_F912_FUNCTION, LOCONET_MASK_F912_F9_F12),
    };
    return true;
}

bool loconet_message_consist_functions_encode(const LocoNetMessageConsistFunctions *in, LocoNetMessageRaw *out) {
    if (!codec_seven_bit(in->slot) || !codec_functions_within(in->functions, CODEC_FUNCTIONS_F0_F4)) return false;
    return codec_encode_four_byte(out, LOCONET_OPC_CONSIST_FUNC, in->slot, codec_dirf_function_bits(in->functions));
}

bool loconet_message_consist_functions_decode(const LocoNetMessageRaw *in, LocoNetMessageConsistFunctions *out) {
    if (!codec_matches(in, LOCONET_OPC_CONSIST_FUNC)) return false;
    *out = (LocoNetMessageConsistFunctions){.slot = codec_arg1(in), .functions = codec_dirf_functions(codec_arg2(in))};
    return true;
}

bool loconet_message_loco_address_encode(const LocoNetMessageLocoAddress *in, LocoNetMessageRaw *out) {
    if (in->address > LOCONET_LOCO_ADDRESS_MAX) return false;
    return codec_encode_four_byte(out, LOCONET_OPC_LOCO_ADR, codec_high7(in->address), codec_low7(in->address));
}

bool loconet_message_loco_address_decode(const LocoNetMessageRaw *in, LocoNetMessageLocoAddress *out) {
    if (!codec_matches(in, LOCONET_OPC_LOCO_ADR)) return false;
    *out = (LocoNetMessageLocoAddress){.address = codec_join14(codec_arg2(in), codec_arg1(in))};
    return true;
}

bool loconet_message_slot_data_request_encode(const LocoNetMessageSlotDataRequest *in, LocoNetMessageRaw *out) {
    if (!codec_seven_bit(in->slot)) return false;
    return codec_encode_four_byte(out, LOCONET_OPC_RQ_SL_DATA, in->slot, 0);
}

bool loconet_message_slot_data_request_decode(const LocoNetMessageRaw *in, LocoNetMessageSlotDataRequest *out) {
    if (!codec_matches(in, LOCONET_OPC_RQ_SL_DATA)) return false;
    *out = (LocoNetMessageSlotDataRequest){.slot = codec_arg1(in)};
    return true;
}

static bool codec_slot_pair_encode(const LocoNetOPCode opcode, const uint8_t first, const uint8_t second,
                                   LocoNetMessageRaw *out) {
    if (!codec_seven_bit(first) || !codec_seven_bit(second)) return false;
    return codec_encode_four_byte(out, opcode, first, second);
}

bool loconet_message_move_slots_encode(const LocoNetMessageMoveSlots *in, LocoNetMessageRaw *out) {
    return codec_slot_pair_encode(LOCONET_OPC_MOVE_SLOTS, in->source, in->destination, out);
}

bool loconet_message_move_slots_decode(const LocoNetMessageRaw *in, LocoNetMessageMoveSlots *out) {
    if (!codec_matches(in, LOCONET_OPC_MOVE_SLOTS)) return false;
    *out = (LocoNetMessageMoveSlots){.source = codec_arg1(in), .destination = codec_arg2(in)};
    return true;
}

static bool codec_slot_link_decode(const LocoNetOPCode opcode, const LocoNetMessageRaw *in,
                                   LocoNetMessageSlotLink *out) {
    if (!codec_matches(in, opcode)) return false;
    *out = (LocoNetMessageSlotLink){.slave = codec_arg1(in), .master = codec_arg2(in)};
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
    [0] = {.defined = true, .speed_steps = LOCONET_SPEED_STEPS_28},
    [1] = {.defined = true, .speed_steps = LOCONET_SPEED_STEPS_28_TRINARY},
    [2] = {.defined = true, .speed_steps = LOCONET_SPEED_STEPS_14},
    [3] = {.defined = true, .speed_steps = LOCONET_SPEED_STEPS_128},
    [4] = {.defined = true, .speed_steps = LOCONET_SPEED_STEPS_28, .advanced_consisting = true},
    [7] = {.defined = true, .speed_steps = LOCONET_SPEED_STEPS_128, .advanced_consisting = true},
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

static bool codec_slot_activity_valid(const LocoNetSlotActivity activity) {
    return activity == LOCONET_SLOT_ACTIVITY_FREE
        || activity == LOCONET_SLOT_ACTIVITY_COMMON
        || activity == LOCONET_SLOT_ACTIVITY_IDLE
        || activity == LOCONET_SLOT_ACTIVITY_IN_USE;
}

static bool codec_slot_consist_valid(const LocoNetSlotConsist consist) {
    return consist == LOCONET_SLOT_CONSIST_NONE
        || consist == LOCONET_SLOT_CONSIST_TOP
        || consist == LOCONET_SLOT_CONSIST_MID
        || consist == LOCONET_SLOT_CONSIST_MEMBER;
}

static bool codec_linked_up(const LocoNetSlotConsist consist) {
    return consist == LOCONET_SLOT_CONSIST_MID || consist == LOCONET_SLOT_CONSIST_MEMBER;
}

static bool codec_linked_down(const LocoNetSlotConsist consist) {
    return consist == LOCONET_SLOT_CONSIST_MID || consist == LOCONET_SLOT_CONSIST_TOP;
}

static LocoNetSlotConsist codec_slot_consist(const uint8_t stat1) {
    const bool up = codec_flag_set(stat1, LOCONET_MASK_STAT1_CONUP);
    const bool down = codec_flag_set(stat1, LOCONET_MASK_STAT1_CONDN);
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

static bool codec_slot_status(const uint8_t stat1, LocoNetSlotStatus *out) {
    const CodecDecoderType *const type = &codec_decoder_types[stat1 & LOCONET_MASK_STAT1_DECODER_TYPE];
    if (!type->defined) return false;
    *out = (LocoNetSlotStatus){
        .activity = (LocoNetSlotActivity)((stat1 & LOCONET_MASK_STAT1_ACTIVITY) >> LOCONET_SHIFT_STAT1_ACTIVITY),
        .consist = codec_slot_consist(stat1),
        .speed_steps = type->speed_steps,
        .advanced_consisting = type->advanced_consisting,
    };
    return true;
}

bool loconet_message_slot_status_encode(const LocoNetMessageSlotStatus *in, LocoNetMessageRaw *out) {
    uint8_t stat1;
    if (!codec_seven_bit(in->slot) || !codec_stat1_byte(&in->status, &stat1)) return false;
    return codec_encode_four_byte(out, LOCONET_OPC_SLOT_STAT1, in->slot, stat1);
}

bool loconet_message_slot_status_decode(const LocoNetMessageRaw *in, LocoNetMessageSlotStatus *out) {
    LocoNetSlotStatus status;
    if (!codec_matches(in, LOCONET_OPC_SLOT_STAT1) || !codec_slot_status(codec_arg2(in), &status)) return false;
    *out = (LocoNetMessageSlotStatus){.slot = codec_arg1(in), .status = status};
    return true;
}

static uint8_t codec_track_byte(const LocoNetTrackStatus *track) {
    return codec_flag(track->power, LOCONET_MASK_TRK_POWER)
         | codec_flag(track->running, LOCONET_MASK_TRK_IDLE)
         | codec_flag(track->loconet_1_1, LOCONET_MASK_TRK_MLOK1)
         | codec_flag(track->programming_busy, LOCONET_MASK_TRK_PROG_BUSY);
}

static LocoNetTrackStatus codec_track_status(const uint8_t trk) {
    return (LocoNetTrackStatus){
        .power = codec_flag_set(trk, LOCONET_MASK_TRK_POWER),
        .running = codec_flag_set(trk, LOCONET_MASK_TRK_IDLE),
        .loconet_1_1 = codec_flag_set(trk, LOCONET_MASK_TRK_MLOK1),
        .programming_busy = codec_flag_set(trk, LOCONET_MASK_TRK_PROG_BUSY),
    };
}

static uint8_t codec_status2_byte(const LocoNetSlotStatus2 *status2) {
    return codec_flag(status2->expansion, LOCONET_MASK_SS2_EXPANSION)
         | codec_flag(status2->not_id, LOCONET_MASK_SS2_NOT_ID)
         | codec_flag(status2->advanced_consist_suppressed, LOCONET_MASK_SS2_ADVANCED_CONSIST_SUPPRESSED);
}

static LocoNetSlotStatus2 codec_slot_status2(const uint8_t ss2) {
    return (LocoNetSlotStatus2){
        .expansion = codec_flag_set(ss2, LOCONET_MASK_SS2_EXPANSION),
        .not_id = codec_flag_set(ss2, LOCONET_MASK_SS2_NOT_ID),
        .advanced_consist_suppressed = codec_flag_set(ss2, LOCONET_MASK_SS2_ADVANCED_CONSIST_SUPPRESSED),
    };
}

static bool codec_encode_slot_message(const LocoNetOPCode opcode, const uint8_t bytes[CODEC_SLOT_MESSAGE_LENGTH],
                                      LocoNetMessageRaw *out) {
    codec_begin(out, opcode);
    loconet_message_raw_add(out, LOCONET_SLOT_DATA_SIZE);
    for (uint8_t i = CODEC_SLOT_DATA_SLOT; i < CODEC_SLOT_MESSAGE_LENGTH; i++) {
        loconet_message_raw_add(out, bytes[i]);
    }
    return loconet_message_raw_seal(out);
}

static bool codec_is_slot_message(const LocoNetMessageRaw *in, const LocoNetOPCode opcode) {
    return codec_matches_variable(in, opcode, LOCONET_SLOT_DATA_SIZE);
}

static bool codec_is_slot_message_for(const LocoNetMessageRaw *in, const LocoNetOPCode opcode, const uint8_t slot) {
    return codec_is_slot_message(in, opcode) && in->data[CODEC_SLOT_DATA_SLOT] == slot;
}

static bool codec_slot_has_loco_layout(const uint8_t slot) {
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

static bool codec_slot_data_encode(const LocoNetOPCode opcode, const LocoNetMessageSlotData *in,
                                   LocoNetMessageRaw *out) {
    uint8_t stat1;
    if (!codec_slot_data_valid(in) || !codec_stat1_byte(&in->status, &stat1)) return false;
    const uint8_t bytes[CODEC_SLOT_MESSAGE_LENGTH] = {
        [CODEC_SLOT_DATA_SLOT] = in->slot,
        [CODEC_SLOT_DATA_STAT1] = stat1,
        [CODEC_SLOT_DATA_ADR] = codec_low7(in->address),
        [CODEC_SLOT_DATA_SPD] = in->speed,
        [CODEC_SLOT_DATA_DIRF] = codec_dirf_byte(in->direction, in->functions),
        [CODEC_SLOT_DATA_TRK] = codec_track_byte(&in->track),
        [CODEC_SLOT_DATA_SS2] = codec_status2_byte(&in->status2),
        [CODEC_SLOT_DATA_ADR2] = codec_high7(in->address),
        [CODEC_SLOT_DATA_SND] = codec_sound_byte(in->functions),
        [CODEC_SLOT_DATA_ID1] = codec_low7(in->throttle_id),
        [CODEC_SLOT_DATA_ID2] = codec_high7(in->throttle_id),
    };
    return codec_encode_slot_message(opcode, bytes, out);
}

static bool codec_slot_data_decode(const LocoNetOPCode opcode, const LocoNetMessageRaw *in,
                                   LocoNetMessageSlotData *out) {
    const uint8_t *const data = in->data;
    LocoNetSlotStatus status;
    if (!codec_is_slot_message(in, opcode) || !codec_slot_has_loco_layout(data[CODEC_SLOT_DATA_SLOT])) return false;
    if (!codec_slot_status(data[CODEC_SLOT_DATA_STAT1], &status)) return false;
    *out = (LocoNetMessageSlotData){
        .slot = data[CODEC_SLOT_DATA_SLOT],
        .status = status,
        .address = codec_join14(data[CODEC_SLOT_DATA_ADR], data[CODEC_SLOT_DATA_ADR2]),
        .speed = data[CODEC_SLOT_DATA_SPD],
        .direction = codec_direction(data[CODEC_SLOT_DATA_DIRF]),
        .functions =
            codec_dirf_functions(data[CODEC_SLOT_DATA_DIRF]) | codec_sound_functions(data[CODEC_SLOT_DATA_SND]),
        .track = codec_track_status(data[CODEC_SLOT_DATA_TRK]),
        .status2 = codec_slot_status2(data[CODEC_SLOT_DATA_SS2]),
        .throttle_id = codec_join14(data[CODEC_SLOT_DATA_ID1], data[CODEC_SLOT_DATA_ID2]),
    };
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

static const uint8_t codec_programmer_type_bits[] = {
    [LOCONET_PROGRAMMER_ABORT] = 0,
    [LOCONET_PROGRAMMER_PAGED] = LOCONET_MASK_PCMD_BYTE,
    [LOCONET_PROGRAMMER_DIRECT_BYTE] = LOCONET_MASK_PCMD_BYTE | LOCONET_MASK_PCMD_TY0,
    [LOCONET_PROGRAMMER_DIRECT_BIT] = LOCONET_MASK_PCMD_TY0,
    [LOCONET_PROGRAMMER_PHYSICAL_REGISTER] = LOCONET_MASK_PCMD_BYTE | LOCONET_MASK_PCMD_TY1,
    [LOCONET_PROGRAMMER_OPS_BYTE] = LOCONET_MASK_PCMD_BYTE | LOCONET_MASK_PCMD_OPS,
    [LOCONET_PROGRAMMER_OPS_BYTE_FEEDBACK] = LOCONET_MASK_PCMD_BYTE | LOCONET_MASK_PCMD_OPS | LOCONET_MASK_PCMD_TY0,
    [LOCONET_PROGRAMMER_OPS_BIT] = LOCONET_MASK_PCMD_OPS,
    [LOCONET_PROGRAMMER_OPS_BIT_FEEDBACK] = LOCONET_MASK_PCMD_OPS | LOCONET_MASK_PCMD_TY0,
};

static bool codec_programmer_mode_valid(const LocoNetProgrammerMode mode) {
    return mode >= LOCONET_PROGRAMMER_ABORT && mode <= LOCONET_PROGRAMMER_OPS_BIT_FEEDBACK;
}

static bool codec_programmer_operation_valid(const LocoNetProgrammerOperation operation) {
    return operation == LOCONET_PROGRAMMER_READ || operation == LOCONET_PROGRAMMER_WRITE;
}

static bool codec_programmer_is_physical_register(const uint8_t type) {
    return (type & ~LOCONET_MASK_PCMD_BYTE) == LOCONET_MASK_PCMD_TY1;
}

static LocoNetProgrammerMode codec_programmer_fixed_mode(const uint8_t pcmd) {
    return pcmd == 0 ? LOCONET_PROGRAMMER_ABORT : LOCONET_PROGRAMMER_PHYSICAL_REGISTER;
}

static bool codec_programmer_has_fixed_mode(const uint8_t pcmd) {
    return pcmd == 0 || codec_programmer_is_physical_register(pcmd & CODEC_PCMD_TYPE);
}

static bool codec_programmer_mode(const uint8_t pcmd, LocoNetProgrammerMode *mode) {
    const uint8_t type = pcmd & CODEC_PCMD_TYPE;
    if (codec_programmer_has_fixed_mode(pcmd)) {
        *mode = codec_programmer_fixed_mode(pcmd);
        return true;
    }
    for (int i = LOCONET_PROGRAMMER_PAGED; i <= LOCONET_PROGRAMMER_OPS_BIT_FEEDBACK; i++) {
        if (codec_programmer_type_bits[i] != type) continue;
        *mode = (LocoNetProgrammerMode)i;
        return true;
    }
    return false;
}

static uint8_t codec_pcmd_byte(const LocoNetMessageProgrammerTask *task) {
    if (task->mode == LOCONET_PROGRAMMER_ABORT) return 0;
    return codec_programmer_type_bits[task->mode]
         | codec_flag(task->operation == LOCONET_PROGRAMMER_WRITE, LOCONET_MASK_PCMD_WRITE);
}

static LocoNetProgrammerOperation codec_programmer_operation(const uint8_t pcmd) {
    return codec_flag_set(pcmd, LOCONET_MASK_PCMD_WRITE) ? LOCONET_PROGRAMMER_WRITE : LOCONET_PROGRAMMER_READ;
}

static bool codec_programmer_task_valid(const LocoNetMessageProgrammerTask *task) {
    return codec_programmer_mode_valid(task->mode)
        && codec_programmer_operation_valid(task->operation)
        && task->address <= LOCONET_LOCO_ADDRESS_MAX
        && task->cv >= LOCONET_CV_MIN
        && task->cv <= LOCONET_CV_MAX;
}

static uint8_t codec_cvh_byte(const uint16_t cv_index, const uint8_t data) {
    const uint8_t cv9_cv8 =
        (uint8_t)((cv_index >> CODEC_CV_HIGH_SHIFT) << LOCONET_SHIFT_CVH_CV9_CV8) & LOCONET_MASK_CVH_CV9_CV8;
    return cv9_cv8
         | codec_flag((cv_index & CODEC_BYTE_BIT7) != 0, LOCONET_MASK_CVH_CV7)
         | codec_flag(codec_flag_set(data, CODEC_BYTE_BIT7), LOCONET_MASK_CVH_D7);
}

static uint16_t codec_cv(const uint8_t cvh, const uint8_t cvl) {
    const uint16_t cv9_cv8 = (uint16_t)((cvh & LOCONET_MASK_CVH_CV9_CV8) >> LOCONET_SHIFT_CVH_CV9_CV8)
                          << CODEC_CV_HIGH_SHIFT;
    const uint16_t cv7 = codec_flag_set(cvh, LOCONET_MASK_CVH_CV7) ? CODEC_BYTE_BIT7 : 0;
    return (uint16_t)(cv9_cv8 | cv7 | codec_low7(cvl)) + LOCONET_CV_MIN;
}

static uint8_t codec_programmer_data(const uint8_t cvh, const uint8_t data7) {
    return codec_low7(data7) | codec_flag(codec_flag_set(cvh, LOCONET_MASK_CVH_D7), CODEC_BYTE_BIT7);
}

static uint8_t codec_pstat_byte(const LocoNetProgrammerStatus *status) {
    return codec_flag(status->aborted, LOCONET_MASK_PSTAT_ABORTED)
         | codec_flag(status->no_read_ack, LOCONET_MASK_PSTAT_NO_READ_ACK)
         | codec_flag(status->no_write_ack, LOCONET_MASK_PSTAT_NO_WRITE_ACK)
         | codec_flag(status->no_decoder, LOCONET_MASK_PSTAT_NO_DECODER);
}

static LocoNetProgrammerStatus codec_programmer_status(const uint8_t pstat) {
    return (LocoNetProgrammerStatus){
        .aborted = codec_flag_set(pstat, LOCONET_MASK_PSTAT_ABORTED),
        .no_read_ack = codec_flag_set(pstat, LOCONET_MASK_PSTAT_NO_READ_ACK),
        .no_write_ack = codec_flag_set(pstat, LOCONET_MASK_PSTAT_NO_WRITE_ACK),
        .no_decoder = codec_flag_set(pstat, LOCONET_MASK_PSTAT_NO_DECODER),
    };
}

static bool codec_programmer_encode(const LocoNetOPCode opcode, const LocoNetMessageProgrammerTask *task,
                                    const uint8_t pstat, LocoNetMessageRaw *out) {
    if (!codec_programmer_task_valid(task)) return false;
    const uint16_t cv_index = task->cv - LOCONET_CV_MIN;
    const uint8_t bytes[CODEC_SLOT_MESSAGE_LENGTH] = {
        [CODEC_PROGRAMMER_SLOT] = LOCONET_SLOT_PROGRAMMER,
        [CODEC_PROGRAMMER_PCMD] = codec_pcmd_byte(task),
        [CODEC_PROGRAMMER_PSTAT] = pstat,
        [CODEC_PROGRAMMER_HOPSA] = codec_high7(task->address),
        [CODEC_PROGRAMMER_LOPSA] = codec_low7(task->address),
        [CODEC_PROGRAMMER_TRK] = codec_track_byte(&task->track),
        [CODEC_PROGRAMMER_CVH] = codec_cvh_byte(cv_index, task->data),
        [CODEC_PROGRAMMER_CVL] = codec_low7(cv_index),
        [CODEC_PROGRAMMER_DATA7] = codec_low7(task->data),
    };
    return codec_encode_slot_message(opcode, bytes, out);
}

static bool codec_programmer_decode(const LocoNetOPCode opcode, const LocoNetMessageRaw *in,
                                    LocoNetMessageProgrammerTask *out) {
    const uint8_t *const data = in->data;
    LocoNetProgrammerMode mode;
    if (!codec_is_slot_message_for(in, opcode, LOCONET_SLOT_PROGRAMMER)) return false;
    if (!codec_programmer_mode(data[CODEC_PROGRAMMER_PCMD], &mode)) return false;
    *out = (LocoNetMessageProgrammerTask){
        .mode = mode,
        .operation = codec_programmer_operation(data[CODEC_PROGRAMMER_PCMD]),
        .address = codec_join14(data[CODEC_PROGRAMMER_LOPSA], data[CODEC_PROGRAMMER_HOPSA]),
        .track = codec_track_status(data[CODEC_PROGRAMMER_TRK]),
        .cv = codec_cv(data[CODEC_PROGRAMMER_CVH], data[CODEC_PROGRAMMER_CVL]),
        .data = codec_programmer_data(data[CODEC_PROGRAMMER_CVH], data[CODEC_PROGRAMMER_DATA7]),
    };
    return true;
}

bool loconet_message_programmer_task_encode(const LocoNetMessageProgrammerTask *in, LocoNetMessageRaw *out) {
    return codec_programmer_encode(LOCONET_OPC_WR_SL_DATA, in, 0, out);
}

bool loconet_message_programmer_task_decode(const LocoNetMessageRaw *in, LocoNetMessageProgrammerTask *out) {
    return codec_programmer_decode(LOCONET_OPC_WR_SL_DATA, in, out);
}

bool loconet_message_programmer_reply_encode(const LocoNetMessageProgrammerReply *in, LocoNetMessageRaw *out) {
    return codec_programmer_encode(LOCONET_OPC_SL_RD_DATA, &in->task, codec_pstat_byte(&in->status), out);
}

bool loconet_message_programmer_reply_decode(const LocoNetMessageRaw *in, LocoNetMessageProgrammerReply *out) {
    LocoNetMessageProgrammerTask task;
    if (!codec_programmer_decode(LOCONET_OPC_SL_RD_DATA, in, &task)) return false;
    *out = (LocoNetMessageProgrammerReply){
        .task = task,
        .status = codec_programmer_status(in->data[CODEC_PROGRAMMER_PSTAT]),
    };
    return true;
}

static uint8_t codec_count_up(const uint8_t value, const uint8_t base) {
    return (uint8_t)(base + value) & LOCONET_MASK_DATA;
}

static uint8_t codec_count_up_value(const uint8_t byte, const uint8_t base, const uint8_t modulo) {
    return (uint8_t)(((byte - base) & LOCONET_MASK_DATA) % modulo);
}

static bool codec_fast_clock_valid(const LocoNetMessageFastClock *in) {
    return in->rate <= LOCONET_FAST_CLOCK_RATE_MAX
        && in->fraction <= LOCONET_FAST_CLOCK_FRACTION_MAX
        && in->minutes < LOCONET_FAST_CLOCK_MINUTES
        && in->hours < LOCONET_FAST_CLOCK_HOURS
        && in->days <= LOCONET_FAST_CLOCK_DAYS_MAX
        && in->id <= LOCONET_THROTTLE_ID_MAX;
}

static bool codec_fast_clock_encode(const LocoNetOPCode opcode, const LocoNetMessageFastClock *in,
                                    LocoNetMessageRaw *out) {
    if (!codec_fast_clock_valid(in)) return false;
    const uint8_t bytes[CODEC_SLOT_MESSAGE_LENGTH] = {
        [CODEC_FAST_CLOCK_SLOT] = LOCONET_SLOT_FAST_CLOCK,
        [CODEC_FAST_CLOCK_RATE] = in->rate,
        [CODEC_FAST_CLOCK_FRAC_MINSL] = codec_low7(in->fraction),
        [CODEC_FAST_CLOCK_FRAC_MINSH] = codec_high7(in->fraction),
        [CODEC_FAST_CLOCK_MINS] = codec_count_up(in->minutes, CODEC_FAST_CLOCK_MINUTES_BASE),
        [CODEC_FAST_CLOCK_TRK] = codec_track_byte(&in->track),
        [CODEC_FAST_CLOCK_HRS] = codec_count_up(in->hours, CODEC_FAST_CLOCK_HOURS_BASE),
        [CODEC_FAST_CLOCK_DAYS] = in->days,
        [CODEC_FAST_CLOCK_CLK_CNTRL] = codec_flag(in->valid, LOCONET_MASK_CLK_CNTRL_VALID),
        [CODEC_FAST_CLOCK_ID1] = codec_low7(in->id),
        [CODEC_FAST_CLOCK_ID2] = codec_high7(in->id),
    };
    return codec_encode_slot_message(opcode, bytes, out);
}

static bool codec_fast_clock_decode(const LocoNetOPCode opcode, const LocoNetMessageRaw *in,
                                    LocoNetMessageFastClock *out) {
    const uint8_t *const data = in->data;
    if (!codec_is_slot_message_for(in, opcode, LOCONET_SLOT_FAST_CLOCK)) return false;
    *out = (LocoNetMessageFastClock){
        .rate = data[CODEC_FAST_CLOCK_RATE],
        .fraction = codec_join14(data[CODEC_FAST_CLOCK_FRAC_MINSL], data[CODEC_FAST_CLOCK_FRAC_MINSH]),
        .minutes = codec_count_up_value(
            data[CODEC_FAST_CLOCK_MINS], CODEC_FAST_CLOCK_MINUTES_BASE, LOCONET_FAST_CLOCK_MINUTES),
        .hours =
            codec_count_up_value(data[CODEC_FAST_CLOCK_HRS], CODEC_FAST_CLOCK_HOURS_BASE, LOCONET_FAST_CLOCK_HOURS),
        .days = data[CODEC_FAST_CLOCK_DAYS],
        .track = codec_track_status(data[CODEC_FAST_CLOCK_TRK]),
        .valid = codec_flag_set(data[CODEC_FAST_CLOCK_CLK_CNTRL], LOCONET_MASK_CLK_CNTRL_VALID),
        .id = codec_join14(data[CODEC_FAST_CLOCK_ID1], data[CODEC_FAST_CLOCK_ID2]),
    };
    return true;
}

bool loconet_message_fast_clock_read_encode(const LocoNetMessageFastClock *in, LocoNetMessageRaw *out) {
    return codec_fast_clock_encode(LOCONET_OPC_SL_RD_DATA, in, out);
}

bool loconet_message_fast_clock_read_decode(const LocoNetMessageRaw *in, LocoNetMessageFastClock *out) {
    return codec_fast_clock_decode(LOCONET_OPC_SL_RD_DATA, in, out);
}

bool loconet_message_fast_clock_write_encode(const LocoNetMessageFastClock *in, LocoNetMessageRaw *out) {
    return codec_fast_clock_encode(LOCONET_OPC_WR_SL_DATA, in, out);
}

bool loconet_message_fast_clock_write_decode(const LocoNetMessageRaw *in, LocoNetMessageFastClock *out) {
    return codec_fast_clock_decode(LOCONET_OPC_WR_SL_DATA, in, out);
}

static bool codec_immediate_size_valid(const uint8_t size) {
    return size >= CODEC_IMM_PACKET_MIN_BYTES && size <= LOCONET_IMM_PACKET_MAX_BYTES;
}

static uint8_t codec_immediate_byte(const LocoNetMessageImmediatePacket *in, const uint8_t index) {
    return index < in->size ? in->packet[index] : 0;
}

static uint8_t codec_dhi_bit(const uint8_t index) {
    return (uint8_t)(1 << index);
}

static uint8_t codec_immediate_dhi(const LocoNetMessageImmediatePacket *in) {
    uint8_t dhi = LOCONET_MASK_IMM_DHI_FIXED;
    for (uint8_t i = 0; i < in->size; i++) {
        dhi |= codec_flag(codec_flag_set(in->packet[i], CODEC_BYTE_BIT7), codec_dhi_bit(i));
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
        loconet_message_raw_add(out, codec_low7(codec_immediate_byte(in, i)));
    }
    return loconet_message_raw_seal(out);
}

static bool codec_is_immediate_packet(const LocoNetMessageRaw *in) {
    return codec_matches_variable(in, LOCONET_OPC_IMM_PACKET, LOCONET_IMM_PACKET_SIZE)
        && in->data[CODEC_IMM_PACKET_MARKER_INDEX] == LOCONET_IMM_PACKET_MARKER;
}

static uint8_t codec_immediate_packet_byte(const LocoNetMessageRaw *in, const uint8_t index, const uint8_t size) {
    const uint8_t im = in->data[CODEC_IMM_PACKET_FIRST_BYTE_INDEX + index];
    const uint8_t dhi = in->data[CODEC_IMM_PACKET_DHI_INDEX];
    if (index >= size) return 0;
    return im | codec_flag(codec_flag_set(dhi, codec_dhi_bit(index)), CODEC_BYTE_BIT7);
}

bool loconet_message_immediate_packet_decode(const LocoNetMessageRaw *in, LocoNetMessageImmediatePacket *out) {
    if (!codec_is_immediate_packet(in)) return false;
    const uint8_t reps = in->data[CODEC_IMM_PACKET_REPS_INDEX];
    const uint8_t size = (reps & LOCONET_MASK_IMM_REPS_COUNT) >> LOCONET_SHIFT_IMM_REPS_COUNT;
    if (!codec_immediate_size_valid(size)) return false;
    *out = (LocoNetMessageImmediatePacket){.size = size, .repeat = reps & LOCONET_MASK_IMM_REPS_REPEAT};
    for (uint8_t i = 0; i < LOCONET_IMM_PACKET_MAX_BYTES; i++) {
        out->packet[i] = codec_immediate_packet_byte(in, i, size);
    }
    return true;
}

static LocoNetEchoResult echo_finish(LocoNetEcho *echo, const LocoNetEchoResult result) {
    loconet_echo_cancel(echo);
    return result;
}

static bool echo_expecting(const LocoNetEcho *echo) {
    return echo->matched < echo->expected.size;
}

void loconet_echo_expect(LocoNetEcho *echo, const LocoNetMessageRaw *message) {
    *echo = (LocoNetEcho){.expected = *message, .matched = 0};
}

LocoNetEchoResult loconet_echo_check(LocoNetEcho *echo, const uint8_t byte) {
    if (!echo_expecting(echo)) return LOCONET_ECHO_IDLE;
    if (echo->expected.data[echo->matched] != byte) return echo_finish(echo, LOCONET_ECHO_COLLISION);
    echo->matched++;
    if (!echo_expecting(echo)) return echo_finish(echo, LOCONET_ECHO_COMPLETE);
    return LOCONET_ECHO_MATCH;
}

void loconet_echo_cancel(LocoNetEcho *echo) {
    echo->expected.size = 0;
    echo->matched = 0;
}

#define BUS_BITS_US(bits) ((int64_t)(bits) * LOCONET_BIT_US)
#define BUS_ECHO_SLACK_BYTES 2
#define BUS_GIVE_UP_US ((int64_t)LOCONET_TRANSMIT_ATTEMPTS * LOCONET_ATTEMPT_US)
#define BUS_STARTUP_POLL_US 10000

typedef bool (*BusWakeHandler)(LocoNetBus *bus, int64_t now, LocoNetTransmitResult *result);

static int64_t bus_now(const LocoNetBus *bus) {
    return bus->port->now_us(bus->port->ctx);
}

static void bus_wake_at(const LocoNetBus *bus, const int64_t at_us) {
    bus->port->wake_at(bus->port->ctx, at_us);
}

static bool bus_line_space(const LocoNetBus *bus) {
    return bus->port->line_space(bus->port->ctx);
}

static void bus_enter_startup(LocoNetBus *bus, const int64_t now) {
    bus->phase = LOCONET_BUS_STARTUP;
    bus->deadline_us = now + LOCONET_STARTUP_US;
    bus_wake_at(bus, bus->deadline_us);
}

static void bus_begin_attempts(LocoNetBus *bus, const int64_t now) {
    bus->phase = LOCONET_BUS_WAITING;
    bus->attempts = 0;
    bus->priority_bits = LOCONET_PRIORITY_BITS;
    bus->access_lost = false;
    bus->low_seen = false;
    bus->first_attempt_us = now;
    bus->attempt_deadline_us = now + LOCONET_ATTEMPT_US;
    bus_wake_at(bus, now);
}

static bool bus_finish(LocoNetBus *bus, const LocoNetTransmitResult outcome, LocoNetTransmitResult *result) {
    loconet_echo_cancel(&bus->echo);
    bus->holding = false;
    bus->phase = LOCONET_BUS_IDLE;
    *result = outcome;
    return true;
}

static bool bus_disconnect(LocoNetBus *bus, const int64_t now, LocoNetTransmitResult *result) {
    bus_finish(bus, LOCONET_TRANSMIT_DISCONNECTED, result);
    bus_enter_startup(bus, now);
    return true;
}

static int64_t bus_ready_us(const LocoNetBus *bus) {
    const int delay_bits = LOCONET_CD_BACKOFF_BITS + LOCONET_MASTER_DELAY_BITS + bus->priority_bits;
    return bus->last_space_us + BUS_BITS_US(delay_bits);
}

static bool bus_backoff_over(const LocoNetBus *bus, const int64_t now) {
    return now - bus->last_space_us >= BUS_BITS_US(LOCONET_CD_BACKOFF_BITS);
}

static int64_t bus_next_check_us(const LocoNetBus *bus) {
    const int64_t ready = bus_ready_us(bus);
    return ready < bus->attempt_deadline_us ? ready : bus->attempt_deadline_us;
}

static bool bus_gave_up(const LocoNetBus *bus, const int64_t now) {
    return bus->attempts >= LOCONET_TRANSMIT_ATTEMPTS && now - bus->first_attempt_us >= BUS_GIVE_UP_US;
}

static bool bus_count_attempt(LocoNetBus *bus, const int64_t now) {
    bus->attempts++;
    bus->attempt_deadline_us = now + LOCONET_ATTEMPT_US;
    return bus_gave_up(bus, now);
}

static void bus_lose_access(LocoNetBus *bus) {
    if (bus->access_lost) return;
    bus->access_lost = true;
    if (bus->priority_bits > 0) bus->priority_bits--;
}

static void bus_note_space(LocoNetBus *bus, const int64_t now) {
    bus->last_space_us = now;
    bus->low_seen = false;
    if (bus->phase != LOCONET_BUS_WAITING) return;
    bus_lose_access(bus);
    bus_wake_at(bus, bus_next_check_us(bus));
}

static void bus_track_low(LocoNetBus *bus, const bool low, const int64_t now) {
    if (!low) {
        bus->low_seen = false;
        return;
    }
    if (!bus->low_seen) bus->low_since_us = now;
    bus->low_seen = true;
    bus->last_space_us = now;
}

static bool bus_disconnected(const LocoNetBus *bus, const int64_t now) {
    return bus->low_seen && now - bus->low_since_us >= LOCONET_DISCONNECT_US;
}

static void bus_write_next(LocoNetBus *bus, const int64_t now) {
    const int64_t echo_bits = (int64_t)LOCONET_BYTE_BITS * (1 + BUS_ECHO_SLACK_BYTES);
    bus->port->write(bus->port->ctx, &bus->packet.data[bus->echo.matched], 1);
    bus->deadline_us = now + BUS_BITS_US(echo_bits);
    bus_wake_at(bus, bus->deadline_us);
}

static void bus_seize(LocoNetBus *bus, const int64_t now) {
    loconet_echo_expect(&bus->echo, &bus->packet);
    bus->phase = LOCONET_BUS_TRANSMITTING;
    bus_write_next(bus, now);
}

static bool bus_retry(LocoNetBus *bus, const int64_t now, LocoNetTransmitResult *result) {
    bus->last_space_us = now;
    bus->phase = LOCONET_BUS_WAITING;
    if (bus_count_attempt(bus, now)) return bus_finish(bus, LOCONET_TRANSMIT_BUS_BUSY, result);
    bus_wake_at(bus, bus_next_check_us(bus));
    return false;
}

static bool bus_collide(LocoNetBus *bus, const int64_t now) {
    bus->collisions++;
    loconet_echo_cancel(&bus->echo);
    bus->port->send_break(bus->port->ctx, (uint32_t)BUS_BITS_US(LOCONET_BREAK_BITS));
    bus->phase = LOCONET_BUS_BREAKING;
    bus->deadline_us = now + BUS_BITS_US(LOCONET_BREAK_BITS);
    bus_wake_at(bus, bus->deadline_us);
    return false;
}

static bool bus_drop_disconnected(LocoNetBus *bus, LocoNetTransmitResult *result) {
    bus_finish(bus, LOCONET_TRANSMIT_DISCONNECTED, result);
    bus->phase = LOCONET_BUS_STARTUP;
    return true;
}

static bool bus_wait_for_line(LocoNetBus *bus, const int64_t now, LocoNetTransmitResult *result) {
    bus->deadline_us = now + LOCONET_STARTUP_US;
    bus_wake_at(bus, now + BUS_STARTUP_POLL_US);
    if (bus->holding && bus_disconnected(bus, now)) return bus_drop_disconnected(bus, result);
    return false;
}

static bool bus_wake_startup(LocoNetBus *bus, const int64_t now, LocoNetTransmitResult *result) {
    const bool low = bus_line_space(bus);
    bus_track_low(bus, low, now);
    if (low) return bus_wait_for_line(bus, now, result);
    if (now < bus->deadline_us) {
        bus_wake_at(bus, bus->deadline_us);
        return false;
    }
    bus->phase = LOCONET_BUS_IDLE;
    if (bus->holding) bus_begin_attempts(bus, now);
    return false;
}

static bool bus_wake_idle(LocoNetBus *bus, const int64_t now, LocoNetTransmitResult *result) {
    (void)bus;
    (void)now;
    (void)result;
    return false;
}

static bool bus_wake_waiting(LocoNetBus *bus, const int64_t now, LocoNetTransmitResult *result) {
    const bool low = bus_line_space(bus);
    bus_track_low(bus, low, now);
    if (bus_disconnected(bus, now)) return bus_disconnect(bus, now, result);
    if (bus_backoff_over(bus, now)) bus->access_lost = false;
    if (!low && now >= bus_ready_us(bus)) {
        bus_seize(bus, now);
        return false;
    }
    if (now >= bus->attempt_deadline_us && bus_count_attempt(bus, now)) {
        return bus_finish(bus, LOCONET_TRANSMIT_BUS_BUSY, result);
    }
    bus_wake_at(bus, bus_next_check_us(bus));
    return false;
}

static bool bus_wake_transmitting(LocoNetBus *bus, const int64_t now, LocoNetTransmitResult *result) {
    if (now < bus->deadline_us) {
        bus_wake_at(bus, bus->deadline_us);
        return false;
    }
    return bus_finish(bus, LOCONET_TRANSMIT_NO_ECHO, result);
}

static bool bus_wake_breaking(LocoNetBus *bus, const int64_t now, LocoNetTransmitResult *result) {
    if (now < bus->deadline_us) {
        bus_wake_at(bus, bus->deadline_us);
        return false;
    }
    return bus_retry(bus, now, result);
}

static const BusWakeHandler bus_wake_handlers[] = {
    [LOCONET_BUS_STARTUP] = bus_wake_startup,
    [LOCONET_BUS_IDLE] = bus_wake_idle,
    [LOCONET_BUS_WAITING] = bus_wake_waiting,
    [LOCONET_BUS_TRANSMITTING] = bus_wake_transmitting,
    [LOCONET_BUS_BREAKING] = bus_wake_breaking,
};

void loconet_bus_start(LocoNetBus *bus, const LocoNetPort *port) {
    *bus = (LocoNetBus){.port = port, .phase = LOCONET_BUS_STARTUP};
    const int64_t now = bus_now(bus);
    bus->last_space_us = now;
    bus_enter_startup(bus, now);
}

bool loconet_bus_busy(const LocoNetBus *bus) {
    return bus->holding;
}

bool loconet_bus_transmit(LocoNetBus *bus, const LocoNetMessageRaw *message) {
    if (bus->holding) return false;
    bus->packet = *message;
    bus->holding = true;
    if (bus->phase == LOCONET_BUS_IDLE) bus_begin_attempts(bus, bus_now(bus));
    return true;
}

bool loconet_bus_byte(LocoNetBus *bus, const uint8_t byte, LocoNetTransmitResult *result) {
    const int64_t now = bus_now(bus);
    if (bus->phase != LOCONET_BUS_TRANSMITTING) {
        bus_note_space(bus, now);
        return false;
    }
    bus->last_space_us = now;
    const LocoNetEchoResult echo = loconet_echo_check(&bus->echo, byte);
    if (echo == LOCONET_ECHO_COMPLETE) return bus_finish(bus, LOCONET_TRANSMIT_OK, result);
    if (echo == LOCONET_ECHO_COLLISION) return bus_collide(bus, now);
    if (echo == LOCONET_ECHO_MATCH) bus_write_next(bus, now);
    return false;
}

void loconet_bus_line_active(LocoNetBus *bus) {
    if (bus->phase == LOCONET_BUS_TRANSMITTING) return;
    bus_note_space(bus, bus_now(bus));
}

bool loconet_bus_break(LocoNetBus *bus, LocoNetTransmitResult *result) {
    const int64_t now = bus_now(bus);
    if (bus->phase != LOCONET_BUS_TRANSMITTING) {
        bus_note_space(bus, now);
        return false;
    }
    bus->collisions++;
    loconet_echo_cancel(&bus->echo);
    return bus_retry(bus, now, result);
}

bool loconet_bus_wake(LocoNetBus *bus, LocoNetTransmitResult *result) {
    return bus_wake_handlers[bus->phase](bus, bus_now(bus), result);
}

bool loconet_bus_cancel(LocoNetBus *bus) {
    if (!bus->holding || bus->phase == LOCONET_BUS_TRANSMITTING) return false;
    bus->holding = false;
    if (bus->phase != LOCONET_BUS_STARTUP) bus->phase = LOCONET_BUS_IDLE;
    return true;
}

static const char *const loconet_send_result_names[] = {
    [LOCONET_SEND_QUEUED] = "QUEUED",
    [LOCONET_SEND_QUEUE_FULL] = "QUEUE_FULL",
    [LOCONET_SEND_INVALID_MESSAGE] = "INVALID_MESSAGE",
    [LOCONET_SEND_NOT_ATTACHED] = "NOT_ATTACHED",
};

static const char *const loconet_transmit_result_names[] = {
    [LOCONET_TRANSMIT_OK] = "OK",
    [LOCONET_TRANSMIT_BUS_BUSY] = "BUS_BUSY",
    [LOCONET_TRANSMIT_NO_ECHO] = "NO_ECHO",
    [LOCONET_TRANSMIT_DISCONNECTED] = "DISCONNECTED",
    [LOCONET_TRANSMIT_CANCELLED] = "CANCELLED",
};

#define LOCONET_NAME_COUNT(names) ((int)(sizeof(names) / sizeof((names)[0])))

static const char *loconet_name(const char *const *names, const int count, const int index) {
    return index >= 0 && index < count ? names[index] : NAME_UNKNOWN;
}

const char *loconet_send_result_name(const LocoNetSendResult result) {
    return loconet_name(loconet_send_result_names, LOCONET_NAME_COUNT(loconet_send_result_names), (int)result);
}

const char *loconet_transmit_result_name(const LocoNetTransmitResult result) {
    return loconet_name(loconet_transmit_result_names, LOCONET_NAME_COUNT(loconet_transmit_result_names), (int)result);
}

static void loconet_lock(const LocoNet *loconet) {
    const LocoNetPort *const port = loconet->port;
    if (port && port->lock) port->lock(port->ctx);
}

static void loconet_unlock(const LocoNet *loconet) {
    const LocoNetPort *const port = loconet->port;
    if (port && port->unlock) port->unlock(port->ctx);
}

static uint8_t loconet_queue_index(const LocoNet *loconet, const uint8_t offset) {
    return (uint8_t)((loconet->queue_head + offset) % LOCONET_SEND_QUEUE_SIZE);
}

static bool loconet_queue_push(LocoNet *loconet, const LocoNetMessageRaw *message) {
    loconet_lock(loconet);
    const bool room = loconet->queue_count < LOCONET_SEND_QUEUE_SIZE;
    if (room) {
        loconet->queue[loconet_queue_index(loconet, loconet->queue_count)] = *message;
        loconet->queue_count++;
    }
    loconet_unlock(loconet);
    return room;
}

static bool loconet_queue_peek(LocoNet *loconet, LocoNetMessageRaw *message) {
    loconet_lock(loconet);
    const bool found = loconet->queue_count > 0;
    if (found) *message = loconet->queue[loconet->queue_head];
    loconet_unlock(loconet);
    return found;
}

static bool loconet_queue_pop(LocoNet *loconet, LocoNetMessageRaw *message) {
    loconet_lock(loconet);
    const bool found = loconet->queue_count > 0;
    if (found) {
        *message = loconet->queue[loconet->queue_head];
        loconet->queue_head = loconet_queue_index(loconet, 1);
        loconet->queue_count--;
    }
    loconet_unlock(loconet);
    return found;
}

static void loconet_notify_transmitted(const LocoNet *loconet, const LocoNetMessageRaw *message,
                                       const LocoNetTransmitResult result) {
    if (loconet->config.on_transmitted) loconet->config.on_transmitted(loconet->config.ctx, message, result);
}

static void loconet_report(LocoNet *loconet, const LocoNetTransmitResult result) {
    LocoNetMessageRaw message;
    if (!loconet_queue_pop(loconet, &message)) return;
    if (result == LOCONET_TRANSMIT_OK) loconet->stats.sent++;
    loconet_notify_transmitted(loconet, &message, result);
}

static void loconet_pump(LocoNet *loconet) {
    LocoNetMessageRaw next;
    if (loconet_bus_busy(&loconet->bus) || !loconet_queue_peek(loconet, &next)) return;
    loconet_bus_transmit(&loconet->bus, &next);
}

static void loconet_after_bus(LocoNet *loconet, const bool finished, const LocoNetTransmitResult result) {
    if (finished) loconet_report(loconet, result);
    loconet_pump(loconet);
}

static void loconet_deliver(LocoNet *loconet, const LocoNetMessageRaw *packet) {
    if (!loconet_message_raw_checksum_ok(packet)) {
        loconet->stats.bad_checksums++;
        return;
    }
    if (loconet_message_busy_decode(packet)) {
        loconet->stats.busy_messages++;
        return;
    }
    loconet->stats.received++;
    if (loconet->config.on_message) loconet->config.on_message(loconet->config.ctx, packet);
}

static void loconet_frame(LocoNet *loconet, const uint8_t byte) {
    LocoNetMessageRaw packet;
    const LocoNetFramerResult framed = loconet_framer_push(&loconet->framer, byte, &packet);
    if (framed == LOCONET_FRAMER_DROPPED) loconet->stats.dropped_packets++;
    if (framed == LOCONET_FRAMER_PACKET) loconet_deliver(loconet, &packet);
}

void loconet_init(LocoNet *loconet, const LocoNetConfig *config) {
    *loconet = (LocoNet){.config = *config};
}

LocoNetSendResult loconet_send(LocoNet *loconet, const LocoNetMessageRaw *message) {
    const LocoNetPort *const port = loconet->port;
    if (!loconet_message_raw_valid(message)) return LOCONET_SEND_INVALID_MESSAGE;
    if (!port) return LOCONET_SEND_NOT_ATTACHED;
    if (!loconet_queue_push(loconet, message)) return LOCONET_SEND_QUEUE_FULL;
    port->wake_at(port->ctx, port->now_us(port->ctx));
    return LOCONET_SEND_QUEUED;
}

LocoNetStats loconet_stats(const LocoNet *loconet) {
    LocoNetStats stats = loconet->stats;
    stats.collisions = loconet->bus.collisions;
    return stats;
}

void loconet_port_attach(LocoNet *loconet, const LocoNetPort *port) {
    loconet->port = port;
    loconet_framer_reset(&loconet->framer);
    loconet_bus_start(&loconet->bus, port);
}

void loconet_port_detach(LocoNet *loconet) {
    LocoNetMessageRaw message;
    while (loconet_queue_pop(loconet, &message)) {
        loconet_notify_transmitted(loconet, &message, LOCONET_TRANSMIT_CANCELLED);
    }
    loconet->port = NULL;
}

void loconet_port_byte(LocoNet *loconet, const uint8_t byte) {
    LocoNetTransmitResult result = LOCONET_TRANSMIT_OK;
    if (!loconet->port) return;
    const bool finished = loconet_bus_byte(&loconet->bus, byte, &result);
    loconet_frame(loconet, byte);
    loconet_after_bus(loconet, finished, result);
}

void loconet_port_line_active(LocoNet *loconet) {
    if (!loconet->port) return;
    loconet_bus_line_active(&loconet->bus);
}

void loconet_port_break(LocoNet *loconet) {
    LocoNetTransmitResult result = LOCONET_TRANSMIT_OK;
    if (!loconet->port) return;
    loconet_framer_reset(&loconet->framer);
    const bool finished = loconet_bus_break(&loconet->bus, &result);
    loconet_after_bus(loconet, finished, result);
}

void loconet_port_wake(LocoNet *loconet) {
    LocoNetTransmitResult result = LOCONET_TRANSMIT_OK;
    if (!loconet->port) return;
    const bool finished = loconet_bus_wake(&loconet->bus, &result);
    loconet_after_bus(loconet, finished, result);
}
