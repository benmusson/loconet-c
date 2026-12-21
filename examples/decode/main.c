/* SPDX-License-Identifier: GPL-3.0-or-later */

#include <stdio.h>
#include <stdlib.h>

#include "loconet.h"

typedef bool (*Describer)(const LocoNetMessageRaw *message);

static const char *const samples[] = {
    "B0 06 10 59",
    "B2 05 50 18",
    "A0 03 1E 42",
    "A1 03 21 7C",
    "83 7C",
    "B0 07 30 79",
};

static bool describe_switch(const LocoNetMessageRaw *message) {
    LocoNetMessageSwitchRequest request;
    if (!loconet_message_switch_request_decode(message, &request)) return false;
    printf(
        "  switch %u, %s, output %s\n",
        request.address,
        request.direction == LOCONET_SWITCH_DIRECTION_THROWN ? "thrown" : "closed",
        request.output == LOCONET_SWITCH_OUTPUT_ON ? "on" : "off"
    );
    return true;
}

static bool describe_input(const LocoNetMessageRaw *message) {
    LocoNetMessageInputReport report;
    if (!loconet_message_input_report_decode(message, &report)) return false;
    printf(
        "  sensor %u, %s input, %s\n",
        report.address,
        report.source == LOCONET_INPUT_SOURCE_SWITCH ? "switch" : "aux",
        report.state == LOCONET_INPUT_STATE_ON ? "on" : "off"
    );
    return true;
}

static bool describe_speed(const LocoNetMessageRaw *message) {
    LocoNetMessageLocoSpeed speed;
    if (!loconet_message_loco_speed_decode(message, &speed)) return false;
    printf("  slot %u, speed %u\n", speed.slot, speed.speed);
    return true;
}

static bool describe_dirf(const LocoNetMessageRaw *message) {
    LocoNetMessageLocoDirf dirf;
    if (!loconet_message_loco_dirf_decode(message, &dirf)) return false;
    printf(
        "  slot %u, %s, functions 0x%02lx\n",
        dirf.slot,
        dirf.direction == LOCONET_DIRECTION_FORWARD ? "forward" : "reverse",
        (unsigned long)dirf.functions
    );
    return true;
}

static const Describer describers[] = {describe_switch, describe_input, describe_speed, describe_dirf};

static bool parse(const char *text, LocoNetMessageRaw *message) {
    *message = (LocoNetMessageRaw){0};
    const char *at = text;
    while (*at != '\0') {
        char *end = NULL;
        const unsigned long byte = strtoul(at, &end, 16);
        if (end == at || byte > 0xFF || !loconet_message_raw_add(message, (uint8_t)byte)) return false;
        at = end;
        while (*at == ' ') at++;
    }
    return message->size > 0;
}

static const char *join(int count, char **words, char *text, const size_t size) {
    size_t used = 0;
    for (int i = 0; i < count && used + 1 < size; i++) {
        used += (size_t)snprintf(text + used, size - used, i == 0 ? "%s" : " %s", words[i]);
    }
    return text;
}

static void decode(const char *text) {
    LocoNetMessageRaw message;
    printf("%s\n", text);
    if (!parse(text, &message)) {
        printf("  not hex bytes\n");
        return;
    }
    printf("  %s\n", loconet_opcode_to_string(loconet_message_raw_opcode(&message)));
    if (!loconet_message_raw_valid(&message)) {
        printf("  %s\n", loconet_message_raw_checksum_ok(&message) ? "malformed" : "bad checksum");
        return;
    }
    for (size_t i = 0; i < sizeof describers / sizeof describers[0]; i++) {
        if (describers[i](&message)) return;
    }
}

int main(int argc, char **argv) {
    if (argc > 1) {
        char text[LOCONET_MESSAGE_MAX_SIZE * 3];
        decode(join(argc - 1, argv + 1, text, sizeof text));
        return 0;
    }
    for (size_t i = 0; i < sizeof samples / sizeof samples[0]; i++) decode(samples[i]);
    return 0;
}
