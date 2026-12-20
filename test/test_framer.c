/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "fixtures.h"
#include "loconet.h"
#include "test.h"

#define FRAMER_RUN_MAX_PACKETS 4

typedef struct FramerRun {
    LocoNetFramer framer;
    LocoNetMessageRaw packets[FRAMER_RUN_MAX_PACKETS];
    int packet_count;
    int dropped_count;
} FramerRun;

static void framer_run_record(FramerRun *run, const LocoNetFramerResult result, const LocoNetMessageRaw *packet) {
    if (result == LOCONET_FRAMER_DROPPED) run->dropped_count++;
    if (result != LOCONET_FRAMER_PACKET) return;
    if (run->packet_count < FRAMER_RUN_MAX_PACKETS) run->packets[run->packet_count] = *packet;
    run->packet_count++;
}

static void framer_run_feed(FramerRun *run, const uint8_t *bytes, const int count) {
    for (int i = 0; i < count; i++) {
        LocoNetMessageRaw packet;
        const LocoNetFramerResult result = loconet_framer_push(&run->framer, bytes[i], &packet);
        framer_run_record(run, result, &packet);
    }
}

static bool framer_run_packet_is(const FramerRun *run, const int index, const uint8_t *bytes, const uint8_t size) {
    return index < run->packet_count && fixture_message_equals(&run->packets[index], bytes, size);
}

static FramerRun framer_run_new(void) {
    return (FramerRun){.packet_count = 0, .dropped_count = 0};
}

static void framer_frames_whole_packet(void) {
    FramerRun run = framer_run_new();
    framer_run_feed(&run, fixture_sensor_report, FIXTURE_SIZE(fixture_sensor_report));
    TEST_ASSERT(run.packet_count == 1);
    TEST_ASSERT(run.dropped_count == 0);
    TEST_ASSERT(framer_run_packet_is(&run, 0, fixture_sensor_report, FIXTURE_SIZE(fixture_sensor_report)));
}

static void framer_frames_split_reads(void) {
    FramerRun run = framer_run_new();
    framer_run_feed(&run, fixture_sensor_report, 1);
    framer_run_feed(&run, fixture_sensor_report + 1, 2);
    TEST_ASSERT(run.packet_count == 0);
    framer_run_feed(&run, fixture_sensor_report + 3, 1);
    TEST_ASSERT(run.packet_count == 1);
    TEST_ASSERT(framer_run_packet_is(&run, 0, fixture_sensor_report, FIXTURE_SIZE(fixture_sensor_report)));
}

static void framer_frames_merged_reads(void) {
    const uint8_t merged[] = {0xB2, 0x03, 0x70, 0x3E, 0x83, 0x7C};
    FramerRun run = framer_run_new();
    framer_run_feed(&run, merged, FIXTURE_SIZE(merged));
    TEST_ASSERT(run.packet_count == 2);
    TEST_ASSERT(framer_run_packet_is(&run, 0, fixture_sensor_report, FIXTURE_SIZE(fixture_sensor_report)));
    TEST_ASSERT(framer_run_packet_is(&run, 1, fixture_power_on, FIXTURE_SIZE(fixture_power_on)));
}

static void framer_frames_back_to_back_two_byte_packets(void) {
    const uint8_t stream[] = {0x83, 0x7C, 0x82, 0x7D, 0x83, 0x7C};
    FramerRun run = framer_run_new();
    framer_run_feed(&run, stream, FIXTURE_SIZE(stream));
    TEST_ASSERT(run.packet_count == 3);
    TEST_ASSERT(run.dropped_count == 0);
    TEST_ASSERT(framer_run_packet_is(&run, 0, fixture_power_on, FIXTURE_SIZE(fixture_power_on)));
    TEST_ASSERT(framer_run_packet_is(&run, 1, fixture_power_off, FIXTURE_SIZE(fixture_power_off)));
    TEST_ASSERT(framer_run_packet_is(&run, 2, fixture_power_on, FIXTURE_SIZE(fixture_power_on)));
}

static void framer_frames_largest_packet(void) {
    const LocoNetMessageRaw largest = fixture_largest_message();
    FramerRun run = framer_run_new();
    framer_run_feed(&run, largest.data, largest.size);
    TEST_ASSERT(run.packet_count == 1);
    TEST_ASSERT(framer_run_packet_is(&run, 0, largest.data, largest.size));
}

static void framer_drops_bad_length_byte(void) {
    const uint8_t stream[] = {0xE7, 0x02, 0x55, 0x83, 0x7C};
    FramerRun run = framer_run_new();
    framer_run_feed(&run, stream, FIXTURE_SIZE(stream));
    TEST_ASSERT(run.dropped_count == 1);
    TEST_ASSERT(run.packet_count == 1);
    TEST_ASSERT(framer_run_packet_is(&run, 0, fixture_power_on, FIXTURE_SIZE(fixture_power_on)));
}

static void framer_ignores_noise_before_opcode(void) {
    const uint8_t stream[] = {0x12, 0x34, 0x7F, 0x83, 0x7C};
    FramerRun run = framer_run_new();
    framer_run_feed(&run, stream, FIXTURE_SIZE(stream));
    TEST_ASSERT(run.dropped_count == 0);
    TEST_ASSERT(run.packet_count == 1);
    TEST_ASSERT(framer_run_packet_is(&run, 0, fixture_power_on, FIXTURE_SIZE(fixture_power_on)));
}

static void framer_drops_packet_interrupted_by_opcode(void) {
    const uint8_t stream[] = {0xB2, 0x03, 0x83, 0x7C};
    FramerRun run = framer_run_new();
    framer_run_feed(&run, stream, FIXTURE_SIZE(stream));
    TEST_ASSERT(run.dropped_count == 1);
    TEST_ASSERT(run.packet_count == 1);
    TEST_ASSERT(framer_run_packet_is(&run, 0, fixture_power_on, FIXTURE_SIZE(fixture_power_on)));
}

static void framer_reset_discards_partial_packet(void) {
    FramerRun run = framer_run_new();
    framer_run_feed(&run, fixture_sensor_report, 2);
    loconet_framer_reset(&run.framer);
    framer_run_feed(&run, fixture_sensor_report + 2, 2);
    TEST_ASSERT(run.packet_count == 0);
    TEST_ASSERT(run.dropped_count == 0);
}

static void framer_leaves_out_untouched_without_packet(void) {
    LocoNetFramer framer = {.expected = LOCONET_MESSAGE_LENGTH_NOT_FIXED};
    LocoNetMessageRaw out = fixture_message(fixture_power_off, FIXTURE_SIZE(fixture_power_off));
    loconet_framer_push(&framer, fixture_sensor_report[0], &out);
    loconet_framer_push(&framer, fixture_sensor_report[1], &out);
    TEST_ASSERT(fixture_message_equals(&out, fixture_power_off, FIXTURE_SIZE(fixture_power_off)));
}

static const Test tests[] = {
    {.name = "frames whole packet", .run = framer_frames_whole_packet},
    {.name = "frames split reads", .run = framer_frames_split_reads},
    {.name = "frames merged reads", .run = framer_frames_merged_reads},
    {.name = "frames back-to-back 2-byte packets", .run = framer_frames_back_to_back_two_byte_packets},
    {.name = "frames largest packet", .run = framer_frames_largest_packet},
    {.name = "drops bad length byte", .run = framer_drops_bad_length_byte},
    {.name = "ignores noise before opcode", .run = framer_ignores_noise_before_opcode},
    {.name = "drops packet interrupted by opcode", .run = framer_drops_packet_interrupted_by_opcode},
    {.name = "reset discards partial packet", .run = framer_reset_discards_partial_packet},
    {.name = "leaves out untouched without packet", .run = framer_leaves_out_untouched_without_packet},
};

const TestSuite framer_tests = {.name = "framer", .tests = tests, .count = TEST_COUNT(tests)};
