/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "fixtures.h"
#include "loconet.h"
#include "test.h"

#define ENUM_OUT_OF_RANGE 7

static const uint8_t speed_slot_3[] = {0xA0, 0x03, 0x40, 0x1C};
static const uint8_t dirf_slot_3_forward_f0_f2[] = {0xA1, 0x03, 0x12, 0x4F};
static const uint8_t dirf_slot_3_reverse[] = {0xA1, 0x03, 0x20, 0x7D};
static const uint8_t sound_slot_3_f5_f8[] = {0xA2, 0x03, 0x09, 0x57};
static const uint8_t f912_slot_3_f12[] = {0xA3, 0x03, 0x08, 0x57};
static const uint8_t loco_address_1234[] = {0xBF, 0x09, 0x52, 0x1B};
static const uint8_t slot_5_read[] =
    {0xE7, 0x0E, 0x05, 0x33, 0x52, 0x40, 0x11, 0x07, 0x00, 0x09, 0x09, 0x2C, 0x02, 0x0A};
static const uint8_t immediate_three_bytes[] = {0xED, 0x0B, 0x7F, 0x32, 0x25, 0x03, 0x3F, 0x3C, 0x00, 0x00, 0x71};

static bool encoded_as(const bool encoded, const LocoNetMessageRaw *out, const uint8_t *bytes, const uint8_t size) {
    return encoded && fixture_message_equals(out, bytes, size) && loconet_message_raw_checksum_ok(out);
}

static LocoNetMessageSlotData slot_5(void) {
    return (LocoNetMessageSlotData){
        .slot = 5,
        .status =
            {
                .activity = LOCONET_SLOT_ACTIVITY_IN_USE,
                .consist = LOCONET_SLOT_CONSIST_NONE,
                .speed_steps = LOCONET_SPEED_STEPS_128,
                .advanced_consisting = false,
            },
        .address = 1234,
        .speed = 0x40,
        .direction = LOCONET_DIRECTION_FORWARD,
        .functions = LOCONET_FUNCTION(0) | LOCONET_FUNCTION(1) | LOCONET_FUNCTION(5) | LOCONET_FUNCTION(8),
        .track = {.power = true, .running = true, .loconet_1_1 = true, .programming_busy = false},
        .status2 = {.expansion = false, .not_id = false, .advanced_consist_suppressed = false},
        .throttle_id = 300,
    };
}

static bool slot_data_equal(const LocoNetMessageSlotData *a, const LocoNetMessageSlotData *b) {
    return a->slot == b->slot
        && a->status.activity == b->status.activity
        && a->status.consist == b->status.consist
        && a->status.speed_steps == b->status.speed_steps
        && a->status.advanced_consisting == b->status.advanced_consisting
        && a->address == b->address
        && a->speed == b->speed
        && a->direction == b->direction
        && a->functions == b->functions
        && a->track.power == b->track.power
        && a->track.running == b->track.running
        && a->track.loconet_1_1 == b->track.loconet_1_1
        && a->track.programming_busy == b->track.programming_busy
        && a->status2.expansion == b->status2.expansion
        && a->status2.not_id == b->status2.not_id
        && a->status2.advanced_consist_suppressed == b->status2.advanced_consist_suppressed
        && a->throttle_id == b->throttle_id;
}

static LocoNetMessageRaw slot_5_read_with_byte(const uint8_t index, const uint8_t value) {
    LocoNetMessageRaw raw = fixture_message(slot_5_read, FIXTURE_SIZE(slot_5_read) - 1);
    raw.data[index] = value;
    loconet_message_raw_seal(&raw);
    return raw;
}

static void loco_speed_round_trips(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageLocoSpeed speed = {.slot = 3, .speed = 0x40};
    LocoNetMessageLocoSpeed decoded;
    TEST_ASSERT(
        encoded_as(loconet_message_loco_speed_encode(&speed, &out), &out, speed_slot_3, FIXTURE_SIZE(speed_slot_3))
    );
    TEST_ASSERT(loconet_message_loco_speed_decode(&out, &decoded));
    TEST_ASSERT(decoded.slot == 3 && decoded.speed == 0x40);
}

static void loco_speed_rejects_out_of_range(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageLocoSpeed slot_too_high = {.slot = 128, .speed = 0};
    const LocoNetMessageLocoSpeed speed_too_high = {.slot = 3, .speed = 128};
    TEST_ASSERT(!loconet_message_loco_speed_encode(&slot_too_high, &out));
    TEST_ASSERT(!loconet_message_loco_speed_encode(&speed_too_high, &out));
}

static void loco_dirf_clears_d5_for_forward(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageLocoDirf dirf =
        {.slot = 3, .direction = LOCONET_DIRECTION_FORWARD, .functions = LOCONET_FUNCTION(0) | LOCONET_FUNCTION(2)};
    LocoNetMessageLocoDirf decoded;
    TEST_ASSERT(encoded_as(
        loconet_message_loco_dirf_encode(&dirf, &out),
        &out,
        dirf_slot_3_forward_f0_f2,
        FIXTURE_SIZE(dirf_slot_3_forward_f0_f2)
    ));
    TEST_ASSERT(loconet_message_loco_dirf_decode(&out, &decoded));
    TEST_ASSERT(decoded.slot == 3);
    TEST_ASSERT(decoded.direction == LOCONET_DIRECTION_FORWARD);
    TEST_ASSERT(decoded.functions == (LOCONET_FUNCTION(0) | LOCONET_FUNCTION(2)));
}

static void loco_dirf_sets_d5_for_reverse(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageLocoDirf dirf = {.slot = 3, .direction = LOCONET_DIRECTION_REVERSE, .functions = 0};
    LocoNetMessageLocoDirf decoded;
    TEST_ASSERT(encoded_as(
        loconet_message_loco_dirf_encode(&dirf, &out),
        &out,
        dirf_slot_3_reverse,
        FIXTURE_SIZE(dirf_slot_3_reverse)
    ));
    TEST_ASSERT(loconet_message_loco_dirf_decode(&out, &decoded));
    TEST_ASSERT(decoded.direction == LOCONET_DIRECTION_REVERSE);
    TEST_ASSERT(decoded.functions == 0);
}

static void loco_dirf_rejects_out_of_range(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageLocoDirf f5 =
        {.slot = 3, .direction = LOCONET_DIRECTION_FORWARD, .functions = LOCONET_FUNCTION(5)};
    const LocoNetMessageLocoDirf bad_direction =
        {.slot = 3, .direction = (LocoNetDirection)ENUM_OUT_OF_RANGE, .functions = 0};
    TEST_ASSERT(!loconet_message_loco_dirf_encode(&f5, &out));
    TEST_ASSERT(!loconet_message_loco_dirf_encode(&bad_direction, &out));
}

static void loco_sound_uses_spec_bits(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageLocoSound sound = {.slot = 3, .functions = LOCONET_FUNCTION(5) | LOCONET_FUNCTION(8)};
    LocoNetMessageLocoSound decoded;
    const LocoNetMessageLocoSound f4 = {.slot = 3, .functions = LOCONET_FUNCTION(4)};
    TEST_ASSERT(encoded_as(
        loconet_message_loco_sound_encode(&sound, &out),
        &out,
        sound_slot_3_f5_f8,
        FIXTURE_SIZE(sound_slot_3_f5_f8)
    ));
    TEST_ASSERT(loconet_message_loco_sound_decode(&out, &decoded));
    TEST_ASSERT(decoded.functions == (LOCONET_FUNCTION(5) | LOCONET_FUNCTION(8)));
    TEST_ASSERT(!loconet_message_loco_sound_encode(&f4, &out));
}

static void loco_f912_round_trips(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageLocoF912 f912 = {.slot = 3, .functions = LOCONET_FUNCTION(12)};
    LocoNetMessageLocoF912 decoded;
    const LocoNetMessageLocoF912 f13 = {.slot = 3, .functions = LOCONET_FUNCTION(13)};
    TEST_ASSERT(
        encoded_as(loconet_message_loco_f912_encode(&f912, &out), &out, f912_slot_3_f12, FIXTURE_SIZE(f912_slot_3_f12))
    );
    TEST_ASSERT(loconet_message_loco_f912_decode(&out, &decoded));
    TEST_ASSERT(decoded.functions == LOCONET_FUNCTION(12));
    TEST_ASSERT(!loconet_message_loco_f912_encode(&f13, &out));
}

static void loco_address_carries_high_bits(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageLocoAddress address = {.address = 1234};
    LocoNetMessageLocoAddress decoded;
    const LocoNetMessageLocoAddress too_high = {.address = LOCONET_LOCO_ADDRESS_MAX + 1};
    TEST_ASSERT(encoded_as(
        loconet_message_loco_address_encode(&address, &out),
        &out,
        loco_address_1234,
        FIXTURE_SIZE(loco_address_1234)
    ));
    TEST_ASSERT(loconet_message_loco_address_decode(&out, &decoded));
    TEST_ASSERT(decoded.address == 1234);
    TEST_ASSERT(!loconet_message_loco_address_encode(&too_high, &out));
}

static void slot_requests_round_trip(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageSlotDataRequest request = {.slot = 5};
    LocoNetMessageSlotDataRequest decoded_request;
    const LocoNetMessageMoveSlots move = {.source = 5, .destination = 0};
    LocoNetMessageMoveSlots decoded_move;
    TEST_ASSERT(loconet_message_slot_data_request_encode(&request, &out));
    TEST_ASSERT(loconet_message_slot_data_request_decode(&out, &decoded_request) && decoded_request.slot == 5);
    TEST_ASSERT(loconet_message_move_slots_encode(&move, &out));
    TEST_ASSERT(loconet_message_move_slots_decode(&out, &decoded_move));
    TEST_ASSERT(decoded_move.source == 5 && decoded_move.destination == 0);
}

static void slot_link_and_unlink_differ(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageSlotLink link = {.slave = 5, .master = 7};
    LocoNetMessageSlotLink decoded;
    const LocoNetMessageSlotLink too_high = {.slave = 128, .master = 7};
    TEST_ASSERT(loconet_message_link_slots_encode(&link, &out));
    TEST_ASSERT(!loconet_message_unlink_slots_decode(&out, &decoded));
    TEST_ASSERT(loconet_message_link_slots_decode(&out, &decoded));
    TEST_ASSERT(decoded.slave == 5 && decoded.master == 7);
    TEST_ASSERT(loconet_message_unlink_slots_encode(&link, &out));
    TEST_ASSERT(loconet_message_unlink_slots_decode(&out, &decoded));
    TEST_ASSERT(!loconet_message_link_slots_encode(&too_high, &out));
}

static bool slot_status_round_trips(const LocoNetSlotStatus status) {
    LocoNetMessageRaw out;
    const LocoNetMessageSlotStatus message = {.slot = 5, .status = status};
    LocoNetMessageSlotStatus decoded;
    return loconet_message_slot_status_encode(&message, &out)
        && loconet_message_slot_status_decode(&out, &decoded)
        && decoded.status.activity == status.activity
        && decoded.status.consist == status.consist
        && decoded.status.speed_steps == status.speed_steps
        && decoded.status.advanced_consisting == status.advanced_consisting;
}

static void slot_status_round_trips_every_field(void) {
    bool all_round_trip = true;
    for (int activity = LOCONET_SLOT_ACTIVITY_FREE; activity <= LOCONET_SLOT_ACTIVITY_IN_USE; activity++) {
        for (int consist = LOCONET_SLOT_CONSIST_NONE; consist <= LOCONET_SLOT_CONSIST_MEMBER; consist++) {
            for (int steps = LOCONET_SPEED_STEPS_28; steps <= LOCONET_SPEED_STEPS_128; steps++) {
                const LocoNetSlotStatus status = {
                    .activity = (LocoNetSlotActivity)activity,
                    .consist = (LocoNetSlotConsist)consist,
                    .speed_steps = (LocoNetSpeedSteps)steps,
                    .advanced_consisting = false
                };
                all_round_trip = all_round_trip && slot_status_round_trips(status);
            }
        }
    }
    TEST_ASSERT(all_round_trip);
    TEST_ASSERT(slot_status_round_trips((LocoNetSlotStatus){.activity = LOCONET_SLOT_ACTIVITY_IN_USE,
                                                            .consist = LOCONET_SLOT_CONSIST_NONE,
                                                            .speed_steps = LOCONET_SPEED_STEPS_28,
                                                            .advanced_consisting = true}));
    TEST_ASSERT(slot_status_round_trips((LocoNetSlotStatus){.activity = LOCONET_SLOT_ACTIVITY_IN_USE,
                                                            .consist = LOCONET_SLOT_CONSIST_NONE,
                                                            .speed_steps = LOCONET_SPEED_STEPS_128,
                                                            .advanced_consisting = true}));
}

static void slot_status_uses_spec_consist_bits(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageSlotStatus top = {
        .slot = 5,
        .status = {
            .activity = LOCONET_SLOT_ACTIVITY_FREE,
            .consist = LOCONET_SLOT_CONSIST_TOP,
            .speed_steps = LOCONET_SPEED_STEPS_28,
            .advanced_consisting = false
        }
    };
    const LocoNetMessageSlotStatus member = {
        .slot = 5,
        .status = {
            .activity = LOCONET_SLOT_ACTIVITY_FREE,
            .consist = LOCONET_SLOT_CONSIST_MEMBER,
            .speed_steps = LOCONET_SPEED_STEPS_28,
            .advanced_consisting = false
        }
    };
    TEST_ASSERT(loconet_message_slot_status_encode(&top, &out) && out.data[2] == LOCONET_MASK_STAT1_CONDN);
    TEST_ASSERT(loconet_message_slot_status_encode(&member, &out) && out.data[2] == LOCONET_MASK_STAT1_CONUP);
}

static void slot_status_rejects_advanced_consisting_with_14_steps(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageSlotStatus status = {
        .slot = 5,
        .status = {
            .activity = LOCONET_SLOT_ACTIVITY_IN_USE,
            .consist = LOCONET_SLOT_CONSIST_NONE,
            .speed_steps = LOCONET_SPEED_STEPS_14,
            .advanced_consisting = true
        }
    };
    TEST_ASSERT(!loconet_message_slot_status_encode(&status, &out));
}

static void slot_data_read_matches_spec_layout(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageSlotData data = slot_5();
    LocoNetMessageSlotData decoded;
    TEST_ASSERT(
        encoded_as(loconet_message_slot_data_read_encode(&data, &out), &out, slot_5_read, FIXTURE_SIZE(slot_5_read))
    );
    TEST_ASSERT(loconet_message_slot_data_read_decode(&out, &decoded));
    TEST_ASSERT(slot_data_equal(&decoded, &data));
}

static void slot_data_write_uses_its_own_opcode(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageSlotData data = slot_5();
    LocoNetMessageSlotData decoded;
    TEST_ASSERT(loconet_message_slot_data_write_encode(&data, &out));
    TEST_ASSERT(loconet_message_raw_opcode(&out) == LOCONET_OPC_WR_SL_DATA);
    TEST_ASSERT(!loconet_message_slot_data_read_decode(&out, &decoded));
    TEST_ASSERT(loconet_message_slot_data_write_decode(&out, &decoded));
    TEST_ASSERT(slot_data_equal(&decoded, &data));
}

static void slot_data_refuses_special_slots(void) {
    LocoNetMessageRaw out;
    LocoNetMessageSlotData data = slot_5();
    LocoNetMessageSlotData decoded;
    LocoNetMessageRaw programmer = slot_5_read_with_byte(2, LOCONET_SLOT_PROGRAMMER);
    LocoNetMessageRaw fast_clock = slot_5_read_with_byte(2, LOCONET_SLOT_FAST_CLOCK);
    LocoNetMessageRaw master_config = slot_5_read_with_byte(2, LOCONET_SLOT_MASTER_CONFIG);
    data.slot = LOCONET_SLOT_PROGRAMMER;
    TEST_ASSERT(!loconet_message_slot_data_read_encode(&data, &out));
    TEST_ASSERT(!loconet_message_slot_data_read_decode(&programmer, &decoded));
    TEST_ASSERT(!loconet_message_slot_data_read_decode(&fast_clock, &decoded));
    TEST_ASSERT(!loconet_message_slot_data_read_decode(&master_config, &decoded));
}

static void slot_data_refuses_reserved_decoder_type(void) {
    LocoNetMessageRaw reserved = slot_5_read_with_byte(3, 0x35);
    LocoNetMessageSlotData decoded;
    TEST_ASSERT(!loconet_message_slot_data_read_decode(&reserved, &decoded));
}

static void slot_data_rejects_out_of_range(void) {
    LocoNetMessageRaw out;
    LocoNetMessageSlotData address = slot_5();
    LocoNetMessageSlotData speed = slot_5();
    LocoNetMessageSlotData functions = slot_5();
    LocoNetMessageSlotData throttle = slot_5();
    address.address = LOCONET_LOCO_ADDRESS_MAX + 1;
    speed.speed = LOCONET_SPEED_MAX + 1;
    functions.functions = LOCONET_FUNCTION(9);
    throttle.throttle_id = LOCONET_THROTTLE_ID_MAX + 1;
    TEST_ASSERT(!loconet_message_slot_data_read_encode(&address, &out));
    TEST_ASSERT(!loconet_message_slot_data_read_encode(&speed, &out));
    TEST_ASSERT(!loconet_message_slot_data_read_encode(&functions, &out));
    TEST_ASSERT(!loconet_message_slot_data_read_encode(&throttle, &out));
}

static void immediate_packet_moves_bit_7_into_dhi(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageImmediatePacket packet = {.packet = {0x83, 0x3F, 0xBC, 0, 0}, .size = 3, .repeat = 2};
    LocoNetMessageImmediatePacket decoded;
    TEST_ASSERT(encoded_as(
        loconet_message_immediate_packet_encode(&packet, &out),
        &out,
        immediate_three_bytes,
        FIXTURE_SIZE(immediate_three_bytes)
    ));
    TEST_ASSERT(loconet_message_immediate_packet_decode(&out, &decoded));
    TEST_ASSERT(decoded.size == 3 && decoded.repeat == 2);
    TEST_ASSERT(decoded.packet[0] == 0x83 && decoded.packet[1] == 0x3F && decoded.packet[2] == 0xBC);
}

static void immediate_packet_rejects_out_of_range(void) {
    LocoNetMessageRaw out;
    const LocoNetMessageImmediatePacket empty = {.size = 0, .repeat = 0};
    const LocoNetMessageImmediatePacket too_long = {.size = LOCONET_IMM_PACKET_MAX_BYTES + 1, .repeat = 0};
    const LocoNetMessageImmediatePacket too_many_repeats = {.size = 3, .repeat = LOCONET_IMM_PACKET_MAX_REPEAT + 1};
    TEST_ASSERT(!loconet_message_immediate_packet_encode(&empty, &out));
    TEST_ASSERT(!loconet_message_immediate_packet_encode(&too_long, &out));
    TEST_ASSERT(!loconet_message_immediate_packet_encode(&too_many_repeats, &out));
}

static void immediate_packet_decode_requires_marker(void) {
    LocoNetMessageRaw raw = fixture_message(immediate_three_bytes, FIXTURE_SIZE(immediate_three_bytes) - 1);
    LocoNetMessageImmediatePacket decoded;
    raw.data[2] = 0x00;
    loconet_message_raw_seal(&raw);
    TEST_ASSERT(!loconet_message_immediate_packet_decode(&raw, &decoded));
}

static const Test tests[] = {
    {.name = "loco speed round trips", .run = loco_speed_round_trips},
    {.name = "loco speed rejects out of range", .run = loco_speed_rejects_out_of_range},
    {.name = "loco dirf clears d5 for forward", .run = loco_dirf_clears_d5_for_forward},
    {.name = "loco dirf sets d5 for reverse", .run = loco_dirf_sets_d5_for_reverse},
    {.name = "loco dirf rejects out of range", .run = loco_dirf_rejects_out_of_range},
    {.name = "loco sound uses spec bits", .run = loco_sound_uses_spec_bits},
    {.name = "loco f912 round trips", .run = loco_f912_round_trips},
    {.name = "loco address carries high bits", .run = loco_address_carries_high_bits},
    {.name = "slot requests round trip", .run = slot_requests_round_trip},
    {.name = "slot link and unlink differ", .run = slot_link_and_unlink_differ},
    {.name = "slot status round trips every field", .run = slot_status_round_trips_every_field},
    {.name = "slot status uses spec consist bits", .run = slot_status_uses_spec_consist_bits},
    {.name = "slot status rejects advanced consisting with 14 steps",
     .run = slot_status_rejects_advanced_consisting_with_14_steps},
    {.name = "slot data read matches spec layout", .run = slot_data_read_matches_spec_layout},
    {.name = "slot data write uses its own opcode", .run = slot_data_write_uses_its_own_opcode},
    {.name = "slot data refuses special slots", .run = slot_data_refuses_special_slots},
    {.name = "slot data refuses reserved decoder type", .run = slot_data_refuses_reserved_decoder_type},
    {.name = "slot data rejects out of range", .run = slot_data_rejects_out_of_range},
    {.name = "immediate packet moves bit 7 into DHI", .run = immediate_packet_moves_bit_7_into_dhi},
    {.name = "immediate packet rejects out of range", .run = immediate_packet_rejects_out_of_range},
    {.name = "immediate packet decode requires marker", .run = immediate_packet_decode_requires_marker},
};

const TestSuite loco_slot_tests = {.name = "loco and slot", .tests = tests, .count = TEST_COUNT(tests)};
