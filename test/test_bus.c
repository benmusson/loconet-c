/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "fake_port.h"
#include "fixtures.h"
#include "loconet.h"
#include "test.h"

#define STEP_LIMIT 100000
#define QUIET_TIME_US 1000000
#define BUSY_BUS_INTERVAL_US 1000
#define WRONG_BYTE 0x00

#define DELAY_US(priority_bits)                                                                                        \
    (((int64_t)LOCONET_CD_BACKOFF_BITS + LOCONET_MASTER_DELAY_BITS + (priority_bits)) * LOCONET_BIT_US)
#define BREAK_US ((int64_t)LOCONET_BREAK_BITS * LOCONET_BIT_US)
#define GIVE_UP_US ((int64_t)LOCONET_TRANSMIT_ATTEMPTS * LOCONET_ATTEMPT_US)

typedef struct BusTest {
    FakePort fake;
    LocoNetBus bus;
    LocoNetMessageRaw packet;
    LocoNetTransmitResult result;
    bool finished;
} BusTest;

static void bus_test_start(BusTest *test) {
    fake_port_init(&test->fake);
    test->packet = fixture_message(fixture_sensor_report, FIXTURE_SIZE(fixture_sensor_report));
    test->finished = false;
    loconet_bus_start(&test->bus, &test->fake.port);
}

static void bus_test_wake(BusTest *test) {
    test->fake.now = test->fake.wake;
    test->finished = loconet_bus_wake(&test->bus, &test->result);
}

static void bus_test_run_until_write(BusTest *test) {
    const int packets = test->fake.packets;
    for (int i = 0; i < STEP_LIMIT && test->fake.packets == packets && !test->finished; i++) {
        bus_test_wake(test);
    }
}

static void bus_test_run_until_finished(BusTest *test) {
    for (int i = 0; i < STEP_LIMIT && !test->finished; i++) {
        bus_test_wake(test);
    }
}

static void bus_test_start_idle(BusTest *test) {
    bus_test_start(test);
    bus_test_wake(test);
    test->fake.now = QUIET_TIME_US;
}

static void bus_test_feed(BusTest *test, const uint8_t byte) {
    test->finished = loconet_bus_byte(&test->bus, byte, &test->result);
}

static void bus_test_feed_echo(BusTest *test) {
    for (uint8_t i = 0; i < test->fake.written.size; i++) {
        bus_test_feed(test, test->fake.written.data[i]);
    }
}

static void echo_idle_until_expected(void) {
    LocoNetEcho echo = {.matched = 0};
    TEST_ASSERT(loconet_echo_check(&echo, fixture_power_on[0]) == LOCONET_ECHO_IDLE);
}

static void echo_completes_on_matching_bytes(void) {
    LocoNetEcho echo = {.matched = 0};
    const LocoNetMessageRaw power_on = fixture_message(fixture_power_on, FIXTURE_SIZE(fixture_power_on));
    loconet_echo_expect(&echo, &power_on);
    TEST_ASSERT(loconet_echo_check(&echo, fixture_power_on[0]) == LOCONET_ECHO_MATCH);
    TEST_ASSERT(loconet_echo_check(&echo, fixture_power_on[1]) == LOCONET_ECHO_COMPLETE);
    TEST_ASSERT(loconet_echo_check(&echo, fixture_power_on[0]) == LOCONET_ECHO_IDLE);
}

static void echo_reports_collision_on_mismatch(void) {
    LocoNetEcho echo = {.matched = 0};
    const LocoNetMessageRaw power_on = fixture_message(fixture_power_on, FIXTURE_SIZE(fixture_power_on));
    loconet_echo_expect(&echo, &power_on);
    TEST_ASSERT(loconet_echo_check(&echo, fixture_power_off[0]) == LOCONET_ECHO_COLLISION);
    TEST_ASSERT(loconet_echo_check(&echo, fixture_power_on[1]) == LOCONET_ECHO_IDLE);
}

static void bus_waits_startup_before_transmitting(void) {
    BusTest test;
    bus_test_start(&test);
    TEST_ASSERT(loconet_bus_transmit(&test.bus, &test.packet));
    bus_test_run_until_write(&test);
    TEST_ASSERT(test.fake.packets == 1);
    TEST_ASSERT(test.fake.written_at >= LOCONET_STARTUP_US);
}

static void bus_waits_backoff_master_and_priority_delays(void) {
    BusTest test;
    bus_test_start_idle(&test);
    const int64_t last_space = test.fake.now;
    loconet_bus_line_active(&test.bus);
    loconet_bus_transmit(&test.bus, &test.packet);
    test.fake.now = last_space + DELAY_US(LOCONET_PRIORITY_BITS) - 1;
    TEST_ASSERT(!loconet_bus_wake(&test.bus, &test.result));
    TEST_ASSERT(test.fake.packets == 0);
    bus_test_run_until_write(&test);
    TEST_ASSERT(test.fake.written_at == last_space + DELAY_US(LOCONET_PRIORITY_BITS));
    TEST_ASSERT(fixture_message_equals(&test.fake.written, test.packet.data, 1));
}

static void bus_drops_priority_when_another_device_seizes(void) {
    BusTest test;
    bus_test_start_idle(&test);
    loconet_bus_line_active(&test.bus);
    loconet_bus_transmit(&test.bus, &test.packet);
    bus_test_wake(&test);
    test.fake.now += DELAY_US(0);
    const int64_t seized = test.fake.now;
    loconet_bus_line_active(&test.bus);
    bus_test_run_until_write(&test);
    TEST_ASSERT(test.fake.written_at == seized + DELAY_US(LOCONET_PRIORITY_BITS - 1));
}

static void bus_reports_ok_when_echo_completes(void) {
    BusTest test;
    bus_test_start_idle(&test);
    loconet_bus_transmit(&test.bus, &test.packet);
    bus_test_run_until_write(&test);
    bus_test_feed_echo(&test);
    TEST_ASSERT(test.finished && test.result == LOCONET_TRANSMIT_OK);
    TEST_ASSERT(!loconet_bus_busy(&test.bus));
}

static void bus_writes_each_byte_after_its_echo(void) {
    BusTest test;
    bus_test_start_idle(&test);
    loconet_bus_transmit(&test.bus, &test.packet);
    bus_test_run_until_write(&test);
    TEST_ASSERT(test.fake.written.size == 1);
    bus_test_feed(&test, test.fake.written.data[0]);
    TEST_ASSERT(test.fake.written.size == 2);
    TEST_ASSERT(fixture_message_equals(&test.fake.written, test.packet.data, 2));
}

static void bus_writes_nothing_more_after_a_collision(void) {
    BusTest test;
    bus_test_start_idle(&test);
    loconet_bus_transmit(&test.bus, &test.packet);
    bus_test_run_until_write(&test);
    bus_test_feed(&test, WRONG_BYTE);
    TEST_ASSERT(test.fake.written.size == 1);
}

static void bus_breaks_on_collision_and_retries_at_same_priority(void) {
    BusTest test;
    bus_test_start_idle(&test);
    loconet_bus_transmit(&test.bus, &test.packet);
    bus_test_run_until_write(&test);
    const int64_t collided = test.fake.now;
    bus_test_feed(&test, WRONG_BYTE);
    TEST_ASSERT(!test.finished);
    TEST_ASSERT(test.fake.breaks == 1 && test.fake.break_us == BREAK_US);
    bus_test_run_until_write(&test);
    TEST_ASSERT(test.fake.packets == 2);
    TEST_ASSERT(test.fake.written_at == collided + BREAK_US + DELAY_US(LOCONET_PRIORITY_BITS));
}

static void bus_gives_up_after_25_attempts_and_375_ms(void) {
    BusTest test;
    bus_test_start_idle(&test);
    const int64_t started = test.fake.now;
    loconet_bus_transmit(&test.bus, &test.packet);
    for (int i = 0; i < STEP_LIMIT && !test.finished; i++) {
        bus_test_run_until_write(&test);
        if (!test.finished) bus_test_feed(&test, WRONG_BYTE);
    }
    TEST_ASSERT(test.finished && test.result == LOCONET_TRANSMIT_BUS_BUSY);
    TEST_ASSERT(test.fake.packets >= LOCONET_TRANSMIT_ATTEMPTS);
    TEST_ASSERT(test.fake.now - started >= GIVE_UP_US);
}

static void bus_gives_up_when_never_free(void) {
    BusTest test;
    bus_test_start_idle(&test);
    const int64_t started = test.fake.now;
    int64_t next_activity = started;
    loconet_bus_transmit(&test.bus, &test.packet);
    for (int i = 0; i < STEP_LIMIT && !test.finished; i++) {
        if (next_activity <= test.fake.wake) {
            test.fake.now = next_activity;
            loconet_bus_line_active(&test.bus);
            next_activity += BUSY_BUS_INTERVAL_US;
        } else {
            bus_test_wake(&test);
        }
    }
    TEST_ASSERT(test.finished && test.result == LOCONET_TRANSMIT_BUS_BUSY);
    TEST_ASSERT(test.fake.packets == 0);
    TEST_ASSERT(test.fake.now - started >= GIVE_UP_US);
}

static void bus_reports_no_echo(void) {
    BusTest test;
    bus_test_start_idle(&test);
    loconet_bus_transmit(&test.bus, &test.packet);
    bus_test_run_until_write(&test);
    bus_test_feed(&test, test.fake.written.data[0]);
    bus_test_run_until_finished(&test);
    TEST_ASSERT(test.finished && test.result == LOCONET_TRANSMIT_NO_ECHO);
}

static void bus_reports_disconnect_after_100_ms_at_space(void) {
    BusTest test;
    bus_test_start_idle(&test);
    const int64_t went_low = test.fake.now;
    test.fake.space = true;
    loconet_bus_line_active(&test.bus);
    loconet_bus_transmit(&test.bus, &test.packet);
    bus_test_run_until_finished(&test);
    TEST_ASSERT(test.finished && test.result == LOCONET_TRANSMIT_DISCONNECTED);
    TEST_ASSERT(test.fake.now - went_low >= LOCONET_DISCONNECT_US);
    TEST_ASSERT(test.fake.packets == 0);
}

static void bus_reports_disconnect_during_startup(void) {
    BusTest test;
    bus_test_start(&test);
    test.fake.space = true;
    loconet_bus_transmit(&test.bus, &test.packet);
    bus_test_run_until_finished(&test);
    TEST_ASSERT(test.finished && test.result == LOCONET_TRANSMIT_DISCONNECTED);
    TEST_ASSERT(test.fake.packets == 0);
    TEST_ASSERT(!loconet_bus_busy(&test.bus));
    TEST_ASSERT(test.bus.phase == LOCONET_BUS_STARTUP);
}

static void bus_waits_startup_after_line_returns(void) {
    BusTest test;
    bus_test_start_idle(&test);
    test.fake.space = true;
    loconet_bus_line_active(&test.bus);
    loconet_bus_transmit(&test.bus, &test.packet);
    bus_test_run_until_finished(&test);
    test.finished = false;
    const int64_t held_until = test.fake.now + 2 * LOCONET_STARTUP_US;
    for (int i = 0; i < STEP_LIMIT && test.fake.wake < held_until; i++) bus_test_wake(&test);
    TEST_ASSERT(test.fake.now >= held_until - LOCONET_STARTUP_US);
    TEST_ASSERT(test.fake.packets == 0);
    test.fake.space = false;
    const int64_t returned = test.fake.now;
    loconet_bus_transmit(&test.bus, &test.packet);
    bus_test_run_until_write(&test);
    TEST_ASSERT(test.fake.packets == 1);
    TEST_ASSERT(test.fake.written_at >= returned + LOCONET_STARTUP_US);
}

static void bus_counts_received_break_as_collision(void) {
    BusTest test;
    bus_test_start_idle(&test);
    loconet_bus_transmit(&test.bus, &test.packet);
    bus_test_run_until_write(&test);
    TEST_ASSERT(!loconet_bus_break(&test.bus, &test.result));
    TEST_ASSERT(test.fake.breaks == 0);
    bus_test_run_until_write(&test);
    TEST_ASSERT(test.fake.packets == 2);
}

static void bus_holds_one_packet(void) {
    BusTest test;
    bus_test_start_idle(&test);
    TEST_ASSERT(loconet_bus_transmit(&test.bus, &test.packet));
    TEST_ASSERT(!loconet_bus_transmit(&test.bus, &test.packet));
    TEST_ASSERT(loconet_bus_cancel(&test.bus));
    TEST_ASSERT(!loconet_bus_busy(&test.bus));
    TEST_ASSERT(loconet_bus_transmit(&test.bus, &test.packet));
}

static void bus_cannot_cancel_packet_on_the_wire(void) {
    BusTest test;
    bus_test_start_idle(&test);
    loconet_bus_transmit(&test.bus, &test.packet);
    bus_test_run_until_write(&test);
    TEST_ASSERT(!loconet_bus_cancel(&test.bus));
    TEST_ASSERT(loconet_bus_busy(&test.bus));
}

static const Test tests[] = {
    {.name = "echo idle until expected", .run = echo_idle_until_expected},
    {.name = "echo completes on matching bytes", .run = echo_completes_on_matching_bytes},
    {.name = "echo reports collision on mismatch", .run = echo_reports_collision_on_mismatch},
    {.name = "bus waits startup before transmitting", .run = bus_waits_startup_before_transmitting},
    {.name = "bus waits backoff, master and priority delays", .run = bus_waits_backoff_master_and_priority_delays},
    {.name = "bus drops priority when another device seizes", .run = bus_drops_priority_when_another_device_seizes},
    {.name = "bus reports OK when echo completes", .run = bus_reports_ok_when_echo_completes},
    {.name = "bus writes each byte after its echo", .run = bus_writes_each_byte_after_its_echo},
    {.name = "bus writes nothing more after a collision", .run = bus_writes_nothing_more_after_a_collision},
    {.name = "bus breaks on collision and retries at same priority",
     .run = bus_breaks_on_collision_and_retries_at_same_priority},
    {.name = "bus gives up after 25 attempts and 375 ms", .run = bus_gives_up_after_25_attempts_and_375_ms},
    {.name = "bus gives up when never free", .run = bus_gives_up_when_never_free},
    {.name = "bus reports no echo", .run = bus_reports_no_echo},
    {.name = "bus reports disconnect after 100 ms at space", .run = bus_reports_disconnect_after_100_ms_at_space},
    {.name = "bus reports disconnect during startup", .run = bus_reports_disconnect_during_startup},
    {.name = "bus waits startup after line returns", .run = bus_waits_startup_after_line_returns},
    {.name = "bus counts received break as collision", .run = bus_counts_received_break_as_collision},
    {.name = "bus holds one packet", .run = bus_holds_one_packet},
    {.name = "bus cannot cancel packet on the wire", .run = bus_cannot_cancel_packet_on_the_wire},
};

const TestSuite bus_tests = {.name = "echo and bus", .tests = tests, .count = TEST_COUNT(tests)};
