/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "fixtures.h"

#include <string.h>

#define FIXTURE_VARIABLE_OPCODE 0xE7

const uint8_t fixture_power_on[2] = {0x83, 0x7C};
const uint8_t fixture_power_off[2] = {0x82, 0x7D};
const uint8_t fixture_sensor_report[4] = {0xB2, 0x03, 0x70, 0x3E};

LocoNetMessageRaw fixture_message(const uint8_t *bytes, const uint8_t size) {
    LocoNetMessageRaw message = {.size = 0};
    memcpy(message.data, bytes, size);
    message.size = size;
    return message;
}

LocoNetMessageRaw fixture_largest_message(void) {
    LocoNetMessageRaw message = {.size = 0};
    loconet_message_raw_add(&message, FIXTURE_VARIABLE_OPCODE);
    loconet_message_raw_add(&message, LOCONET_MESSAGE_MAX_SIZE);
    while (message.size < LOCONET_MESSAGE_MAX_SIZE - 1) {
        loconet_message_raw_add(&message, message.size & LOCONET_MASK_DATA);
    }
    loconet_message_raw_seal(&message);
    return message;
}

bool fixture_message_equals(const LocoNetMessageRaw *message, const uint8_t *bytes, const uint8_t size) {
    return message->size == size && memcmp(message->data, bytes, size) == 0;
}
