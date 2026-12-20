/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "fixtures.h"
#include "loconet.h"
#include "test.h"

static void message_opcode_is_first_byte(void) {
    LocoNetMessageRaw message = fixture_message(fixture_sensor_report, FIXTURE_SIZE(fixture_sensor_report));
    TEST_ASSERT(loconet_message_raw_opcode(&message) == 0xB2);
}

static void message_opcode_of_empty_message_is_zero(void) {
    LocoNetMessageRaw message = fixture_message(fixture_power_on, 0);
    TEST_ASSERT(loconet_message_raw_opcode(&message) == 0);
}

static void message_length_comes_from_opcode_bits(void) {
    TEST_ASSERT(loconet_opcode_length(0x83) == 2);
    TEST_ASSERT(loconet_opcode_length(0xB2) == 4);
    TEST_ASSERT(loconet_opcode_length(0xD0) == 6);
    TEST_ASSERT(loconet_opcode_length(0xE7) == LOCONET_MESSAGE_LENGTH_NOT_FIXED);
}

static void message_length_of_data_byte_is_not_fixed(void) {
    TEST_ASSERT(loconet_opcode_length(0x03) == LOCONET_MESSAGE_LENGTH_NOT_FIXED);
}

static void message_checksum_accepts_valid_packets(void) {
    LocoNetMessageRaw power_on = fixture_message(fixture_power_on, FIXTURE_SIZE(fixture_power_on));
    LocoNetMessageRaw sensor = fixture_message(fixture_sensor_report, FIXTURE_SIZE(fixture_sensor_report));
    TEST_ASSERT(loconet_message_raw_checksum_ok(&power_on));
    TEST_ASSERT(loconet_message_raw_checksum_ok(&sensor));
}

static void message_checksum_rejects_corrupted_byte(void) {
    LocoNetMessageRaw message = fixture_message(fixture_sensor_report, FIXTURE_SIZE(fixture_sensor_report));
    message.data[2] ^= 0x01;
    TEST_ASSERT(!loconet_message_raw_checksum_ok(&message));
}

static void message_checksum_rejects_short_messages(void) {
    const uint8_t lone_checksum[] = {0xFF};
    LocoNetMessageRaw empty = fixture_message(lone_checksum, 0);
    LocoNetMessageRaw single = fixture_message(lone_checksum, FIXTURE_SIZE(lone_checksum));
    TEST_ASSERT(!loconet_message_raw_checksum_ok(&empty));
    TEST_ASSERT(!loconet_message_raw_checksum_ok(&single));
}

static void message_seal_appends_checksum(void) {
    LocoNetMessageRaw message = fixture_message(fixture_sensor_report, FIXTURE_SIZE(fixture_sensor_report) - 1);
    TEST_ASSERT(loconet_message_raw_seal(&message));
    TEST_ASSERT(fixture_message_equals(&message, fixture_sensor_report, FIXTURE_SIZE(fixture_sensor_report)));
}

static void message_seal_refuses_full_message(void) {
    LocoNetMessageRaw message = fixture_largest_message();
    LocoNetMessageRaw before = message;
    TEST_ASSERT(!loconet_message_raw_seal(&message));
    TEST_ASSERT(fixture_message_equals(&message, before.data, before.size));
}

static void message_add_appends_byte(void) {
    LocoNetMessageRaw message = {{0}, 0};
    TEST_ASSERT(loconet_message_raw_add(&message, fixture_power_on[0]));
    TEST_ASSERT(loconet_message_raw_add(&message, fixture_power_on[1]));
    TEST_ASSERT(fixture_message_equals(&message, fixture_power_on, FIXTURE_SIZE(fixture_power_on)));
}

static void message_add_refuses_full_message(void) {
    LocoNetMessageRaw message = fixture_largest_message();
    TEST_ASSERT(!loconet_message_raw_add(&message, 0x00));
    TEST_ASSERT(message.size == LOCONET_MESSAGE_MAX_SIZE);
}

static void message_largest_is_valid(void) {
    LocoNetMessageRaw message = fixture_largest_message();
    TEST_ASSERT(message.size == LOCONET_MESSAGE_MAX_SIZE);
    TEST_ASSERT(loconet_message_raw_checksum_ok(&message));
}

static const Test tests[] = {
    {"opcode is first byte", message_opcode_is_first_byte},
    {"opcode of empty message is zero", message_opcode_of_empty_message_is_zero},
    {"length comes from opcode bits", message_length_comes_from_opcode_bits},
    {"length of data byte is not fixed", message_length_of_data_byte_is_not_fixed},
    {"checksum accepts valid packets", message_checksum_accepts_valid_packets},
    {"checksum rejects corrupted byte", message_checksum_rejects_corrupted_byte},
    {"checksum rejects short messages", message_checksum_rejects_short_messages},
    {"add appends byte", message_add_appends_byte},
    {"add refuses full message", message_add_refuses_full_message},
    {"seal appends checksum", message_seal_appends_checksum},
    {"seal refuses full message", message_seal_refuses_full_message},
    {"largest message is valid", message_largest_is_valid},
};

const TestSuite message_tests = {"message", tests, TEST_COUNT(tests)};
