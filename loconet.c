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
