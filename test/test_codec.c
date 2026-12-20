/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "fixtures.h"
#include "loconet.h"
#include "test.h"

#define ENUM_OUT_OF_RANGE 7

static const uint8_t switch_1_closed_on[] = {0xB0, 0x00, 0x30, 0x7F};
static const uint8_t switch_2048_thrown_off[] = {0xB0, 0x7F, 0x0F, 0x3F};
static const uint8_t switch_state_6[] = {0xBC, 0x05, 0x00, 0x46};
static const uint8_t switch_2_input_switch_on[] = {0xB1, 0x01, 0x70, 0x3F};
static const uint8_t switch_2_closed_output_on[] = {0xB1, 0x01, 0x20, 0x6F};
static const uint8_t sensor_1_on[] = {0xB2, 0x00, 0x50, 0x1D};
static const uint8_t sensor_2048_switch_off[] = {0xB2, 0x7F, 0x6F, 0x5D};
static const uint8_t long_ack_switch_accepted[] = {0xB4, 0x3D, 0x7F, 0x09};

static bool encoded_as(const bool encoded, const LocoNetMessageRaw *out, const uint8_t *bytes, const uint8_t size) {
    return encoded && fixture_message_equals(out, bytes, size) && loconet_message_raw_checksum_ok(out);
}

static void codec_power_messages_round_trip(void) {
    LocoNetMessageRaw out;
    TEST_ASSERT(
        encoded_as(loconet_message_power_on_encode(&out), &out, fixture_power_on, FIXTURE_SIZE(fixture_power_on)));
    TEST_ASSERT(loconet_message_power_on_decode(&out));
    TEST_ASSERT(
        encoded_as(loconet_message_power_off_encode(&out), &out, fixture_power_off, FIXTURE_SIZE(fixture_power_off)));
    TEST_ASSERT(loconet_message_power_off_decode(&out));
    TEST_ASSERT(loconet_message_idle_encode(&out) && loconet_message_idle_decode(&out));
    TEST_ASSERT(loconet_message_busy_encode(&out) && loconet_message_busy_decode(&out));
}

static void codec_power_decode_rejects_other_opcode(void) {
    const LocoNetMessageRaw power_off = fixture_message(fixture_power_off, FIXTURE_SIZE(fixture_power_off));
    TEST_ASSERT(!loconet_message_power_on_decode(&power_off));
    TEST_ASSERT(!loconet_message_idle_decode(&power_off));
}

static void codec_switch_request_encodes_spec_bits(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageSwitchRequest closed = {
        .address = 1, .direction = LOCONET_SWITCH_DIRECTION_CLOSED, .output = LOCONET_SWITCH_OUTPUT_ON};
    const LocoNetMessageSwitchRequest thrown = {
        .address = 2048, .direction = LOCONET_SWITCH_DIRECTION_THROWN, .output = LOCONET_SWITCH_OUTPUT_OFF};
    TEST_ASSERT(encoded_as(loconet_message_switch_request_encode(&closed, &out),
                           &out,
                           switch_1_closed_on,
                           FIXTURE_SIZE(switch_1_closed_on)));
    TEST_ASSERT(encoded_as(loconet_message_switch_request_encode(&thrown, &out),
                           &out,
                           switch_2048_thrown_off,
                           FIXTURE_SIZE(switch_2048_thrown_off)));
}

static void codec_switch_request_decodes_spec_bits(void) {
    const LocoNetMessageRaw in = fixture_message(switch_1_closed_on, FIXTURE_SIZE(switch_1_closed_on));
    LocoNetMessageSwitchRequest request;
    TEST_ASSERT(loconet_message_switch_request_decode(&in, &request));
    TEST_ASSERT(request.address == 1);
    TEST_ASSERT(request.direction == LOCONET_SWITCH_DIRECTION_CLOSED);
    TEST_ASSERT(request.output == LOCONET_SWITCH_OUTPUT_ON);
}

static void codec_switch_request_rejects_out_of_range(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageSwitchRequest zero = {
        .address = 0, .direction = LOCONET_SWITCH_DIRECTION_CLOSED, .output = LOCONET_SWITCH_OUTPUT_ON};
    const LocoNetMessageSwitchRequest too_high = {
        .address = 2049, .direction = LOCONET_SWITCH_DIRECTION_CLOSED, .output = LOCONET_SWITCH_OUTPUT_ON};
    const LocoNetMessageSwitchRequest bad_direction = {
        .address = 1, .direction = (LocoNetSwitchDirection)ENUM_OUT_OF_RANGE, .output = LOCONET_SWITCH_OUTPUT_ON};
    const LocoNetMessageSwitchRequest bad_output = {
        .address = 1, .direction = LOCONET_SWITCH_DIRECTION_CLOSED, .output = (LocoNetSwitchOutput)ENUM_OUT_OF_RANGE};
    TEST_ASSERT(!loconet_message_switch_request_encode(&zero, &out));
    TEST_ASSERT(!loconet_message_switch_request_encode(&too_high, &out));
    TEST_ASSERT(!loconet_message_switch_request_encode(&bad_direction, &out));
    TEST_ASSERT(!loconet_message_switch_request_encode(&bad_output, &out));
}

static void codec_switch_ack_uses_its_own_opcode(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageSwitchRequest request = {
        .address = 1, .direction = LOCONET_SWITCH_DIRECTION_CLOSED, .output = LOCONET_SWITCH_OUTPUT_ON};
    LocoNetMessageSwitchRequest decoded;
    TEST_ASSERT(loconet_message_switch_ack_encode(&request, &out));
    TEST_ASSERT(loconet_message_raw_opcode(&out) == LOCONET_OPC_SW_ACK);
    TEST_ASSERT(!loconet_message_switch_request_decode(&out, &decoded));
    TEST_ASSERT(loconet_message_switch_ack_decode(&out, &decoded));
    TEST_ASSERT(decoded.address == 1);
}

static void codec_switch_state_request_round_trips(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageSwitchStateRequest request = {.address = 6};
    LocoNetMessageSwitchStateRequest decoded;
    TEST_ASSERT(encoded_as(loconet_message_switch_state_request_encode(&request, &out),
                           &out,
                           switch_state_6,
                           FIXTURE_SIZE(switch_state_6)));
    TEST_ASSERT(loconet_message_switch_state_request_decode(&out, &decoded));
    TEST_ASSERT(decoded.address == 6);
}

static void codec_switch_input_report_round_trips(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageSwitchInputReport report = {
        .address = 2, .source = LOCONET_INPUT_SOURCE_SWITCH, .state = LOCONET_INPUT_STATE_ON};
    LocoNetMessageSwitchInputReport decoded;
    TEST_ASSERT(encoded_as(loconet_message_switch_input_report_encode(&report, &out),
                           &out,
                           switch_2_input_switch_on,
                           FIXTURE_SIZE(switch_2_input_switch_on)));
    TEST_ASSERT(loconet_message_switch_input_report_decode(&out, &decoded));
    TEST_ASSERT(decoded.address == 2);
    TEST_ASSERT(decoded.source == LOCONET_INPUT_SOURCE_SWITCH);
    TEST_ASSERT(decoded.state == LOCONET_INPUT_STATE_ON);
}

static void codec_switch_output_report_round_trips(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageSwitchOutputReport report = {
        .address = 2, .closed = LOCONET_SWITCH_OUTPUT_ON, .thrown = LOCONET_SWITCH_OUTPUT_OFF};
    LocoNetMessageSwitchOutputReport decoded;
    TEST_ASSERT(encoded_as(loconet_message_switch_output_report_encode(&report, &out),
                           &out,
                           switch_2_closed_output_on,
                           FIXTURE_SIZE(switch_2_closed_output_on)));
    TEST_ASSERT(loconet_message_switch_output_report_decode(&out, &decoded));
    TEST_ASSERT(decoded.address == 2);
    TEST_ASSERT(decoded.closed == LOCONET_SWITCH_OUTPUT_ON);
    TEST_ASSERT(decoded.thrown == LOCONET_SWITCH_OUTPUT_OFF);
}

static void codec_switch_report_decoders_reject_other_form(void) {
    const LocoNetMessageRaw input = fixture_message(switch_2_input_switch_on, FIXTURE_SIZE(switch_2_input_switch_on));
    const LocoNetMessageRaw output =
        fixture_message(switch_2_closed_output_on, FIXTURE_SIZE(switch_2_closed_output_on));
    LocoNetMessageSwitchInputReport input_report;
    LocoNetMessageSwitchOutputReport output_report;
    TEST_ASSERT(!loconet_message_switch_output_report_decode(&input, &output_report));
    TEST_ASSERT(!loconet_message_switch_input_report_decode(&output, &input_report));
}

static void codec_input_report_decodes_spec_bits(void) {
    const LocoNetMessageRaw switch_input = fixture_message(fixture_sensor_report, FIXTURE_SIZE(fixture_sensor_report));
    const LocoNetMessageRaw aux_input = fixture_message(sensor_1_on, FIXTURE_SIZE(sensor_1_on));
    LocoNetMessageInputReport report;
    TEST_ASSERT(loconet_message_input_report_decode(&switch_input, &report));
    TEST_ASSERT(report.address == 4);
    TEST_ASSERT(report.source == LOCONET_INPUT_SOURCE_SWITCH);
    TEST_ASSERT(report.state == LOCONET_INPUT_STATE_ON);
    TEST_ASSERT(loconet_message_input_report_decode(&aux_input, &report));
    TEST_ASSERT(report.address == 1);
    TEST_ASSERT(report.source == LOCONET_INPUT_SOURCE_AUX);
    TEST_ASSERT(report.state == LOCONET_INPUT_STATE_ON);
}

static void codec_input_report_encodes_spec_bits(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageInputReport switch_input = {
        .address = 4, .source = LOCONET_INPUT_SOURCE_SWITCH, .state = LOCONET_INPUT_STATE_ON};
    const LocoNetMessageInputReport highest = {
        .address = 2048, .source = LOCONET_INPUT_SOURCE_SWITCH, .state = LOCONET_INPUT_STATE_OFF};
    TEST_ASSERT(encoded_as(loconet_message_input_report_encode(&switch_input, &out),
                           &out,
                           fixture_sensor_report,
                           FIXTURE_SIZE(fixture_sensor_report)));
    TEST_ASSERT(encoded_as(loconet_message_input_report_encode(&highest, &out),
                           &out,
                           sensor_2048_switch_off,
                           FIXTURE_SIZE(sensor_2048_switch_off)));
}

static bool input_report_round_trips(const uint16_t address, const LocoNetInputSource source) {
    LocoNetMessageRaw out;
    const LocoNetMessageInputReport report = {.address = address, .source = source, .state = LOCONET_INPUT_STATE_ON};
    LocoNetMessageInputReport decoded;
    return loconet_message_input_report_encode(&report, &out)
        && loconet_message_input_report_decode(&out, &decoded)
        && decoded.address == address
        && decoded.source == source;
}

static void codec_input_report_round_trips_every_address(void) {
    bool all_round_trip = true;
    for (uint16_t address = LOCONET_ADDRESS_MIN; address <= LOCONET_ADDRESS_MAX; address++) {
        all_round_trip = all_round_trip
                      && input_report_round_trips(address, LOCONET_INPUT_SOURCE_AUX)
                      && input_report_round_trips(address, LOCONET_INPUT_SOURCE_SWITCH);
    }
    TEST_ASSERT(all_round_trip);
}

static void codec_input_report_rejects_out_of_range(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageInputReport zero = {
        .address = 0, .source = LOCONET_INPUT_SOURCE_AUX, .state = LOCONET_INPUT_STATE_ON};
    const LocoNetMessageInputReport too_high = {
        .address = 2049, .source = LOCONET_INPUT_SOURCE_AUX, .state = LOCONET_INPUT_STATE_ON};
    const LocoNetMessageInputReport bad_source = {
        .address = 1, .source = (LocoNetInputSource)ENUM_OUT_OF_RANGE, .state = LOCONET_INPUT_STATE_ON};
    const LocoNetMessageInputReport bad_state = {
        .address = 1, .source = LOCONET_INPUT_SOURCE_AUX, .state = (LocoNetInputState)ENUM_OUT_OF_RANGE};
    TEST_ASSERT(!loconet_message_input_report_encode(&zero, &out));
    TEST_ASSERT(!loconet_message_input_report_encode(&too_high, &out));
    TEST_ASSERT(!loconet_message_input_report_encode(&bad_source, &out));
    TEST_ASSERT(!loconet_message_input_report_encode(&bad_state, &out));
}

static void codec_long_ack_round_trips(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageLongAck ack = {.opcode = LOCONET_OPC_SW_ACK, .response = 0x7F};
    LocoNetMessageLongAck decoded;
    TEST_ASSERT(encoded_as(loconet_message_long_ack_encode(&ack, &out),
                           &out,
                           long_ack_switch_accepted,
                           FIXTURE_SIZE(long_ack_switch_accepted)));
    TEST_ASSERT(loconet_message_long_ack_decode(&out, &decoded));
    TEST_ASSERT(decoded.opcode == LOCONET_OPC_SW_ACK);
    TEST_ASSERT(decoded.response == 0x7F);
}

static void codec_long_ack_rejects_out_of_range(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageLongAck not_opcode = {.opcode = 0x3D, .response = 0x7F};
    const LocoNetMessageLongAck response_too_high = {.opcode = LOCONET_OPC_SW_ACK, .response = 0x80};
    TEST_ASSERT(!loconet_message_long_ack_encode(&not_opcode, &out));
    TEST_ASSERT(!loconet_message_long_ack_encode(&response_too_high, &out));
}

static void codec_decode_rejects_wrong_length(void) {
    const LocoNetMessageRaw short_sensor =
        fixture_message(fixture_sensor_report, FIXTURE_SIZE(fixture_sensor_report) - 1);
    LocoNetMessageInputReport report;
    TEST_ASSERT(!loconet_message_input_report_decode(&short_sensor, &report));
}

static const Test tests[] = {
    {.name = "power messages round trip", .run = codec_power_messages_round_trip},
    {.name = "power decode rejects other opcode", .run = codec_power_decode_rejects_other_opcode},
    {.name = "switch request encodes spec bits", .run = codec_switch_request_encodes_spec_bits},
    {.name = "switch request decodes spec bits", .run = codec_switch_request_decodes_spec_bits},
    {.name = "switch request rejects out of range", .run = codec_switch_request_rejects_out_of_range},
    {.name = "switch ack uses its own opcode", .run = codec_switch_ack_uses_its_own_opcode},
    {.name = "switch state request round trips", .run = codec_switch_state_request_round_trips},
    {.name = "switch input report round trips", .run = codec_switch_input_report_round_trips},
    {.name = "switch output report round trips", .run = codec_switch_output_report_round_trips},
    {.name = "switch report decoders reject other form", .run = codec_switch_report_decoders_reject_other_form},
    {.name = "input report decodes spec bits", .run = codec_input_report_decodes_spec_bits},
    {.name = "input report encodes spec bits", .run = codec_input_report_encodes_spec_bits},
    {.name = "input report round trips every address", .run = codec_input_report_round_trips_every_address},
    {.name = "input report rejects out of range", .run = codec_input_report_rejects_out_of_range},
    {.name = "long ack round trips", .run = codec_long_ack_round_trips},
    {.name = "long ack rejects out of range", .run = codec_long_ack_rejects_out_of_range},
    {.name = "decode rejects wrong length", .run = codec_decode_rejects_wrong_length},
};

const TestSuite codec_tests = {.name = "codec", .tests = tests, .count = TEST_COUNT(tests)};
