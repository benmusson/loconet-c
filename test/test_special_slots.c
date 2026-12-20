/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "fixtures.h"
#include "loconet.h"
#include "test.h"

#define ENUM_OUT_OF_RANGE 99
#define PCMD_INDEX 3
#define PCMD_SERVICE_RESERVED 0x18

static const uint8_t consist_functions_slot_5_f0_f1[] = {0xB6, 0x05, 0x11, 0x5D};
static const uint8_t programmer_direct_write_cv29[] = {
    0xEF, 0x0E, 0x7C, 0x68, 0x00, 0x00, 0x00, 0x07, 0x00, 0x1C, 0x26, 0x00, 0x00, 0x37};
static const uint8_t fast_clock_14_35[] = {
    0xE7, 0x0E, 0x7B, 0x0A, 0x00, 0x00, 0x67, 0x07, 0x76, 0x02, 0x40, 0x00, 0x00, 0x33};

static const LocoNetTrackStatus track_running = {
    .power = true, .running = true, .loconet_1_1 = true, .programming_busy = false};

static bool encoded_as(const bool encoded, const LocoNetMessageRaw *out, const uint8_t *bytes, const uint8_t size) {
    return encoded && fixture_message_equals(out, bytes, size) && loconet_message_raw_checksum_ok(out);
}

static LocoNetMessageProgrammerTask direct_write_cv29(void) {
    return (LocoNetMessageProgrammerTask){
        .mode = LOCONET_PROGRAMMER_DIRECT_BYTE,
        .operation = LOCONET_PROGRAMMER_WRITE,
        .address = 0,
        .track = track_running,
        .cv = 29,
        .data = 0x26,
    };
}

static bool tasks_equal(const LocoNetMessageProgrammerTask *a, const LocoNetMessageProgrammerTask *b) {
    return a->mode == b->mode
        && a->operation == b->operation
        && a->address == b->address
        && a->track.power == b->track.power
        && a->track.running == b->track.running
        && a->track.loconet_1_1 == b->track.loconet_1_1
        && a->track.programming_busy == b->track.programming_busy
        && a->cv == b->cv
        && a->data == b->data;
}

static bool task_round_trips(const LocoNetMessageProgrammerTask *task) {
    LocoNetMessageRaw out;
    LocoNetMessageProgrammerTask decoded;
    return loconet_message_programmer_task_encode(task, &out)
        && loconet_message_programmer_task_decode(&out, &decoded)
        && tasks_equal(&decoded, task);
}

static LocoNetMessageFastClock clock_14_35(void) {
    return (LocoNetMessageFastClock){
        .rate = 10,
        .fraction = 0,
        .minutes = 35,
        .hours = 14,
        .days = 2,
        .track = track_running,
        .valid = true,
        .id = 0,
    };
}

static bool clocks_equal(const LocoNetMessageFastClock *a, const LocoNetMessageFastClock *b) {
    return a->rate == b->rate
        && a->fraction == b->fraction
        && a->minutes == b->minutes
        && a->hours == b->hours
        && a->days == b->days
        && a->track.power == b->track.power
        && a->valid == b->valid
        && a->id == b->id;
}

static void consist_functions_round_trip(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageConsistFunctions functions = {.slot = 5,
                                                      .functions = LOCONET_FUNCTION(0) | LOCONET_FUNCTION(1)};
    const LocoNetMessageConsistFunctions f5 = {.slot = 5, .functions = LOCONET_FUNCTION(5)};
    LocoNetMessageConsistFunctions decoded;
    TEST_ASSERT(encoded_as(loconet_message_consist_functions_encode(&functions, &out),
                           &out,
                           consist_functions_slot_5_f0_f1,
                           FIXTURE_SIZE(consist_functions_slot_5_f0_f1)));
    TEST_ASSERT(loconet_message_consist_functions_decode(&out, &decoded));
    TEST_ASSERT(decoded.slot == 5 && decoded.functions == functions.functions);
    TEST_ASSERT(!loconet_message_consist_functions_encode(&f5, &out));
}

static void programmer_task_matches_spec_layout(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageProgrammerTask task = direct_write_cv29();
    LocoNetMessageProgrammerTask decoded;
    TEST_ASSERT(encoded_as(loconet_message_programmer_task_encode(&task, &out),
                           &out,
                           programmer_direct_write_cv29,
                           FIXTURE_SIZE(programmer_direct_write_cv29)));
    TEST_ASSERT(loconet_message_programmer_task_decode(&out, &decoded));
    TEST_ASSERT(tasks_equal(&decoded, &task));
}

static void programmer_task_carries_high_cv_and_data_bits(void) {
    const LocoNetMessageProgrammerTask highest = {
        .mode = LOCONET_PROGRAMMER_OPS_BIT_FEEDBACK,
        .operation = LOCONET_PROGRAMMER_READ,
        .address = 1234,
        .track = track_running,
        .cv = LOCONET_CV_MAX,
        .data = 0xFF,
    };
    TEST_ASSERT(task_round_trips(&highest));
}

static void programmer_task_round_trips_every_mode(void) {
    bool all_round_trip = true;
    for (int mode = LOCONET_PROGRAMMER_PAGED; mode <= LOCONET_PROGRAMMER_OPS_BIT_FEEDBACK; mode++) {
        LocoNetMessageProgrammerTask task = direct_write_cv29();
        task.mode = (LocoNetProgrammerMode)mode;
        all_round_trip = all_round_trip && task_round_trips(&task);
    }
    TEST_ASSERT(all_round_trip);
}

static void programmer_abort_encodes_pcmd_zero(void) {
    LocoNetMessageRaw out;
    LocoNetMessageProgrammerTask abort = direct_write_cv29();
    LocoNetMessageProgrammerTask decoded;
    abort.mode = LOCONET_PROGRAMMER_ABORT;
    TEST_ASSERT(loconet_message_programmer_task_encode(&abort, &out));
    TEST_ASSERT(out.data[PCMD_INDEX] == 0);
    TEST_ASSERT(loconet_message_programmer_task_decode(&out, &decoded));
    TEST_ASSERT(decoded.mode == LOCONET_PROGRAMMER_ABORT);
}

static void programmer_task_refuses_reserved_type(void) {
    LocoNetMessageRaw reserved =
        fixture_message(programmer_direct_write_cv29, FIXTURE_SIZE(programmer_direct_write_cv29) - 1);
    LocoNetMessageProgrammerTask decoded;
    reserved.data[PCMD_INDEX] = PCMD_SERVICE_RESERVED;
    loconet_message_raw_seal(&reserved);
    TEST_ASSERT(!loconet_message_programmer_task_decode(&reserved, &decoded));
}

static void programmer_task_rejects_out_of_range(void) {
    LocoNetMessageRaw out;
    LocoNetMessageProgrammerTask cv_zero = direct_write_cv29();
    LocoNetMessageProgrammerTask cv_too_high = direct_write_cv29();
    LocoNetMessageProgrammerTask address_too_high = direct_write_cv29();
    LocoNetMessageProgrammerTask bad_mode = direct_write_cv29();
    cv_zero.cv = 0;
    cv_too_high.cv = LOCONET_CV_MAX + 1;
    address_too_high.address = LOCONET_LOCO_ADDRESS_MAX + 1;
    bad_mode.mode = (LocoNetProgrammerMode)ENUM_OUT_OF_RANGE;
    TEST_ASSERT(!loconet_message_programmer_task_encode(&cv_zero, &out));
    TEST_ASSERT(!loconet_message_programmer_task_encode(&cv_too_high, &out));
    TEST_ASSERT(!loconet_message_programmer_task_encode(&address_too_high, &out));
    TEST_ASSERT(!loconet_message_programmer_task_encode(&bad_mode, &out));
}

static void programmer_reply_carries_status(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageProgrammerReply reply = {
        .task = direct_write_cv29(),
        .status = {.aborted = false, .no_read_ack = false, .no_write_ack = true, .no_decoder = true},
    };
    LocoNetMessageProgrammerReply decoded;
    LocoNetMessageProgrammerTask task;
    LocoNetMessageSlotData slot_data;
    TEST_ASSERT(loconet_message_programmer_reply_encode(&reply, &out));
    TEST_ASSERT(loconet_message_raw_opcode(&out) == LOCONET_OPC_SL_RD_DATA);
    TEST_ASSERT(!loconet_message_programmer_task_decode(&out, &task));
    TEST_ASSERT(!loconet_message_slot_data_read_decode(&out, &slot_data));
    TEST_ASSERT(loconet_message_programmer_reply_decode(&out, &decoded));
    TEST_ASSERT(tasks_equal(&decoded.task, &reply.task));
    TEST_ASSERT(!decoded.status.aborted && !decoded.status.no_read_ack);
    TEST_ASSERT(decoded.status.no_write_ack && decoded.status.no_decoder);
}

static void fast_clock_counts_up_from_256(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageFastClock clock = clock_14_35();
    LocoNetMessageFastClock decoded;
    TEST_ASSERT(encoded_as(
        loconet_message_fast_clock_read_encode(&clock, &out), &out, fast_clock_14_35, FIXTURE_SIZE(fast_clock_14_35)));
    TEST_ASSERT(loconet_message_fast_clock_read_decode(&out, &decoded));
    TEST_ASSERT(clocks_equal(&decoded, &clock));
}

static void fast_clock_round_trips_every_time(void) {
    bool all_round_trip = true;
    for (uint8_t hours = 0; hours < LOCONET_FAST_CLOCK_HOURS; hours++) {
        for (uint8_t minutes = 0; minutes < LOCONET_FAST_CLOCK_MINUTES; minutes++) {
            LocoNetMessageRaw out;
            LocoNetMessageFastClock clock = clock_14_35();
            LocoNetMessageFastClock decoded;
            clock.hours = hours;
            clock.minutes = minutes;
            all_round_trip = all_round_trip
                          && loconet_message_fast_clock_write_encode(&clock, &out)
                          && loconet_message_fast_clock_write_decode(&out, &decoded)
                          && clocks_equal(&decoded, &clock);
        }
    }
    TEST_ASSERT(all_round_trip);
}

static void fast_clock_write_uses_its_own_opcode(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageFastClock clock = clock_14_35();
    LocoNetMessageFastClock decoded;
    LocoNetMessageSlotData slot_data;
    TEST_ASSERT(loconet_message_fast_clock_write_encode(&clock, &out));
    TEST_ASSERT(loconet_message_raw_opcode(&out) == LOCONET_OPC_WR_SL_DATA);
    TEST_ASSERT(!loconet_message_fast_clock_read_decode(&out, &decoded));
    TEST_ASSERT(!loconet_message_slot_data_write_decode(&out, &slot_data));
    TEST_ASSERT(loconet_message_fast_clock_write_decode(&out, &decoded));
}

static void fast_clock_rejects_out_of_range(void) {
    LocoNetMessageRaw out;
    LocoNetMessageFastClock minutes = clock_14_35();
    LocoNetMessageFastClock hours = clock_14_35();
    LocoNetMessageFastClock rate = clock_14_35();
    minutes.minutes = LOCONET_FAST_CLOCK_MINUTES;
    hours.hours = LOCONET_FAST_CLOCK_HOURS;
    rate.rate = LOCONET_FAST_CLOCK_RATE_MAX + 1;
    TEST_ASSERT(!loconet_message_fast_clock_read_encode(&minutes, &out));
    TEST_ASSERT(!loconet_message_fast_clock_read_encode(&hours, &out));
    TEST_ASSERT(!loconet_message_fast_clock_read_encode(&rate, &out));
}

static const Test tests[] = {
    {.name = "consist functions round trip", .run = consist_functions_round_trip},
    {.name = "programmer task matches spec layout", .run = programmer_task_matches_spec_layout},
    {.name = "programmer task carries high CV and data bits", .run = programmer_task_carries_high_cv_and_data_bits},
    {.name = "programmer task round trips every mode", .run = programmer_task_round_trips_every_mode},
    {.name = "programmer abort encodes PCMD 0", .run = programmer_abort_encodes_pcmd_zero},
    {.name = "programmer task refuses reserved type", .run = programmer_task_refuses_reserved_type},
    {.name = "programmer task rejects out of range", .run = programmer_task_rejects_out_of_range},
    {.name = "programmer reply carries status", .run = programmer_reply_carries_status},
    {.name = "fast clock counts up from 256", .run = fast_clock_counts_up_from_256},
    {.name = "fast clock round trips every time", .run = fast_clock_round_trips_every_time},
    {.name = "fast clock write uses its own opcode", .run = fast_clock_write_uses_its_own_opcode},
    {.name = "fast clock rejects out of range", .run = fast_clock_rejects_out_of_range},
};

const TestSuite special_slot_tests = {.name = "special slots", .tests = tests, .count = TEST_COUNT(tests)};
