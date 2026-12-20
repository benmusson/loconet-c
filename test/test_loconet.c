/* SPDX-License-Identifier: GPL-3.0-or-later */

#include <string.h>

#include "fake_port.h"
#include "fixtures.h"
#include "loconet.h"
#include "test.h"

#define STEP_LIMIT 100000
#define RECORD_LIMIT 4
#define WRONG_BYTE 0x00
#define ENUM_OUT_OF_RANGE 99

static const uint8_t busy_message[] = {0x81, 0x7E};

typedef struct LocoNetTest {
    FakePort fake;
    LocoNet loconet;
    int messages;
    LocoNetMessageRaw last_message;
    int transmitted;
    LocoNetMessageRaw transmitted_messages[RECORD_LIMIT];
    LocoNetTransmitResult results[RECORD_LIMIT];
    bool send_from_callback;
    LocoNetSendResult callback_send;
} LocoNetTest;

static void on_message(void *ctx, const LocoNetMessageRaw *message) {
    LocoNetTest *const test = ctx;
    const LocoNetMessageRaw power_on = fixture_message(fixture_power_on, FIXTURE_SIZE(fixture_power_on));
    test->messages++;
    test->last_message = *message;
    if (test->send_from_callback) test->callback_send = loconet_send(&test->loconet, &power_on);
}

static void on_transmitted(void *ctx, const LocoNetMessageRaw *message, const LocoNetTransmitResult result) {
    LocoNetTest *const test = ctx;
    if (test->transmitted < RECORD_LIMIT) {
        test->transmitted_messages[test->transmitted] = *message;
        test->results[test->transmitted] = result;
    }
    test->transmitted++;
}

static void loconet_test_init(LocoNetTest *test) {
    memset(test, 0, sizeof *test);
    fake_port_init(&test->fake);
    const LocoNetConfig config = {.on_message = on_message, .on_transmitted = on_transmitted, .ctx = test};
    loconet_init(&test->loconet, &config);
}

static void loconet_test_attach(LocoNetTest *test) {
    loconet_test_init(test);
    loconet_port_attach(&test->loconet, &test->fake.port);
}

static void loconet_test_run_until_write(LocoNetTest *test) {
    const int packets = test->fake.packets;
    const int transmitted = test->transmitted;
    for (int i = 0; i < STEP_LIMIT && test->fake.packets == packets && test->transmitted == transmitted; i++) {
        test->fake.now = test->fake.wake;
        loconet_port_wake(&test->loconet);
    }
}

static void loconet_test_feed(LocoNetTest *test, const uint8_t *bytes, const uint8_t size) {
    for (uint8_t i = 0; i < size; i++) {
        loconet_port_byte(&test->loconet, bytes[i]);
    }
}

static void loconet_test_echo(LocoNetTest *test) {
    for (uint8_t i = 0; i < test->fake.written.size; i++) loconet_port_byte(&test->loconet, test->fake.written.data[i]);
}

static LocoNetMessageRaw sensor_report(void) {
    return fixture_message(fixture_sensor_report, FIXTURE_SIZE(fixture_sensor_report));
}

static void loconet_send_needs_a_port(void) {
    LocoNetTest test;
    const LocoNetMessageRaw message = sensor_report();
    loconet_test_init(&test);
    TEST_ASSERT(loconet_send(&test.loconet, &message) == LOCONET_SEND_NOT_ATTACHED);
}

static void loconet_send_rejects_malformed_messages(void) {
    LocoNetTest test;
    const uint8_t bad_checksum[] = {0xB2, 0x03, 0x70, 0x3F};
    const uint8_t wrong_length[] = {0x83, 0x00, 0x7C};
    const uint8_t data_bit_7[] = {0xB2, 0x83, 0x70, 0xBE};
    const uint8_t no_opcode[] = {0x03, 0xFC};
    const uint8_t wrong_count[] = {0xE7, 0x05, 0x00, 0x1D};
    loconet_test_attach(&test);
    const LocoNetMessageRaw messages[] = {
        fixture_message(bad_checksum, FIXTURE_SIZE(bad_checksum)),
        fixture_message(wrong_length, FIXTURE_SIZE(wrong_length)),
        fixture_message(data_bit_7, FIXTURE_SIZE(data_bit_7)),
        fixture_message(no_opcode, FIXTURE_SIZE(no_opcode)),
        fixture_message(wrong_count, FIXTURE_SIZE(wrong_count)),
    };
    bool all_rejected = true;
    for (int i = 0; i < TEST_COUNT(messages); i++) {
        all_rejected = all_rejected && loconet_send(&test.loconet, &messages[i]) == LOCONET_SEND_INVALID_MESSAGE;
    }
    TEST_ASSERT(all_rejected);
}

static void loconet_send_reports_full_queue(void) {
    LocoNetTest test;
    const LocoNetMessageRaw message = sensor_report();
    bool all_queued = true;
    loconet_test_attach(&test);
    for (int i = 0; i < LOCONET_SEND_QUEUE_SIZE; i++) {
        all_queued = all_queued && loconet_send(&test.loconet, &message) == LOCONET_SEND_QUEUED;
    }
    TEST_ASSERT(all_queued);
    TEST_ASSERT(loconet_send(&test.loconet, &message) == LOCONET_SEND_QUEUE_FULL);
}

static void loconet_loopback_reports_message_and_transmit(void) {
    LocoNetTest test;
    const LocoNetMessageRaw message = sensor_report();
    loconet_test_attach(&test);
    TEST_ASSERT(loconet_send(&test.loconet, &message) == LOCONET_SEND_QUEUED);
    loconet_test_run_until_write(&test);
    loconet_test_echo(&test);
    TEST_ASSERT(test.messages == 1);
    TEST_ASSERT(fixture_message_equals(&test.last_message, message.data, message.size));
    TEST_ASSERT(test.transmitted == 1 && test.results[0] == LOCONET_TRANSMIT_OK);
    TEST_ASSERT(loconet_stats(&test.loconet).sent == 1);
    TEST_ASSERT(loconet_stats(&test.loconet).received == 1);
}

static void loconet_sends_queued_messages_in_order(void) {
    LocoNetTest test;
    const LocoNetMessageRaw first = sensor_report();
    const LocoNetMessageRaw second = fixture_message(fixture_power_on, FIXTURE_SIZE(fixture_power_on));
    loconet_test_attach(&test);
    loconet_send(&test.loconet, &first);
    loconet_send(&test.loconet, &second);
    loconet_test_run_until_write(&test);
    loconet_test_echo(&test);
    loconet_test_run_until_write(&test);
    loconet_test_echo(&test);
    TEST_ASSERT(test.fake.packets == 2 && test.transmitted == 2);
    TEST_ASSERT(fixture_message_equals(&test.transmitted_messages[0], first.data, first.size));
    TEST_ASSERT(fixture_message_equals(&test.transmitted_messages[1], second.data, second.size));
    TEST_ASSERT(test.results[0] == LOCONET_TRANSMIT_OK && test.results[1] == LOCONET_TRANSMIT_OK);
}

static void loconet_delivers_only_valid_messages(void) {
    LocoNetTest test;
    const uint8_t bad_checksum[] = {0xB2, 0x03, 0x70, 0x3F};
    loconet_test_attach(&test);
    loconet_test_feed(&test, fixture_sensor_report, FIXTURE_SIZE(fixture_sensor_report));
    loconet_test_feed(&test, bad_checksum, FIXTURE_SIZE(bad_checksum));
    loconet_test_feed(&test, busy_message, FIXTURE_SIZE(busy_message));
    const LocoNetStats stats = loconet_stats(&test.loconet);
    TEST_ASSERT(test.messages == 1);
    TEST_ASSERT(stats.received == 1 && stats.bad_checksums == 1 && stats.busy_messages == 1);
}

static void loconet_break_discards_partial_packet(void) {
    LocoNetTest test;
    loconet_test_attach(&test);
    loconet_test_feed(&test, fixture_sensor_report, 2);
    loconet_port_break(&test.loconet);
    loconet_test_feed(&test, fixture_sensor_report + 2, 2);
    TEST_ASSERT(test.messages == 0);
}

static void loconet_counts_dropped_packets(void) {
    LocoNetTest test;
    loconet_test_attach(&test);
    loconet_test_feed(&test, fixture_sensor_report, 2);
    loconet_test_feed(&test, fixture_power_on, FIXTURE_SIZE(fixture_power_on));
    TEST_ASSERT(test.messages == 1);
    TEST_ASSERT(loconet_stats(&test.loconet).dropped_packets == 1);
}

static void loconet_send_from_callback_takes_lock_once(void) {
    LocoNetTest test;
    loconet_test_attach(&test);
    test.send_from_callback = true;
    loconet_test_feed(&test, fixture_sensor_report, FIXTURE_SIZE(fixture_sensor_report));
    TEST_ASSERT(test.callback_send == LOCONET_SEND_QUEUED);
    TEST_ASSERT(!test.fake.nested_lock && test.fake.lock_depth == 0);
}

static void loconet_detach_cancels_queued_messages(void) {
    LocoNetTest test;
    const LocoNetMessageRaw message = sensor_report();
    loconet_test_attach(&test);
    loconet_send(&test.loconet, &message);
    loconet_send(&test.loconet, &message);
    loconet_port_detach(&test.loconet);
    TEST_ASSERT(test.transmitted == 2);
    TEST_ASSERT(test.results[0] == LOCONET_TRANSMIT_CANCELLED && test.results[1] == LOCONET_TRANSMIT_CANCELLED);
    TEST_ASSERT(loconet_send(&test.loconet, &message) == LOCONET_SEND_NOT_ATTACHED);
}

static void loconet_counts_collisions(void) {
    LocoNetTest test;
    const LocoNetMessageRaw message = sensor_report();
    const uint8_t wrong = WRONG_BYTE;
    loconet_test_attach(&test);
    loconet_send(&test.loconet, &message);
    loconet_test_run_until_write(&test);
    loconet_test_feed(&test, &wrong, 1);
    TEST_ASSERT(loconet_stats(&test.loconet).collisions == 1);
    TEST_ASSERT(test.transmitted == 0);
}

static void loconet_result_names_cover_every_value(void) {
    bool all_named = true;
    for (int result = LOCONET_SEND_QUEUED; result <= LOCONET_SEND_NOT_ATTACHED; result++) {
        all_named = all_named && strcmp(loconet_send_result_name((LocoNetSendResult)result), "UNKNOWN") != 0;
    }
    for (int result = LOCONET_TRANSMIT_OK; result <= LOCONET_TRANSMIT_CANCELLED; result++) {
        all_named = all_named && strcmp(loconet_transmit_result_name((LocoNetTransmitResult)result), "UNKNOWN") != 0;
    }
    TEST_ASSERT(all_named);
    TEST_ASSERT(strcmp(loconet_send_result_name((LocoNetSendResult)ENUM_OUT_OF_RANGE), "UNKNOWN") == 0);
    TEST_ASSERT(strcmp(loconet_transmit_result_name((LocoNetTransmitResult)ENUM_OUT_OF_RANGE), "UNKNOWN") == 0);
}

static const Test tests[] = {
    {.name = "send needs a port", .run = loconet_send_needs_a_port},
    {.name = "send rejects malformed messages", .run = loconet_send_rejects_malformed_messages},
    {.name = "send reports full queue", .run = loconet_send_reports_full_queue},
    {.name = "loopback reports message and transmit", .run = loconet_loopback_reports_message_and_transmit},
    {.name = "sends queued messages in order", .run = loconet_sends_queued_messages_in_order},
    {.name = "delivers only valid messages", .run = loconet_delivers_only_valid_messages},
    {.name = "break discards partial packet", .run = loconet_break_discards_partial_packet},
    {.name = "counts dropped packets", .run = loconet_counts_dropped_packets},
    {.name = "send from callback takes lock once", .run = loconet_send_from_callback_takes_lock_once},
    {.name = "detach cancels queued messages", .run = loconet_detach_cancels_queued_messages},
    {.name = "counts collisions", .run = loconet_counts_collisions},
    {.name = "result names cover every value", .run = loconet_result_names_cover_every_value},
};

const TestSuite loconet_tests = {.name = "loconet", .tests = tests, .count = TEST_COUNT(tests)};
