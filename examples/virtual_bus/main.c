/* SPDX-License-Identifier: GPL-3.0-or-later */

#include <stdio.h>

#include "loconet.h"
#include "virtual_bus.h"

#define MS_US 1000
#define JITTER_SEED 4
#define EXPECTED_AT_YARD 3

static VirtualBus bus;
static int received_at_yard;

static void describe(const LocoNetMessageRaw *message, char *text, const size_t size) {
    LocoNetMessageSwitchRequest request;
    LocoNetMessageInputReport report;
    if (loconet_message_switch_request_decode(message, &request)) {
        snprintf(
            text,
            size,
            "switch %u %s",
            request.address,
            request.direction == LOCONET_SWITCH_DIRECTION_THROWN ? "thrown" : "closed"
        );
    } else if (loconet_message_input_report_decode(message, &report)) {
        snprintf(text, size, "sensor %u %s", report.address, report.state == LOCONET_INPUT_STATE_ON ? "on" : "off");
    } else {
        snprintf(text, size, "%s", loconet_opcode_to_string(loconet_message_raw_opcode(message)));
    }
}

static const char *result_text(const LocoNetTransmitResult result) {
    switch (result) {
    case LOCONET_TRANSMIT_OK:
        return "sent";
    case LOCONET_TRANSMIT_BUS_BUSY:
        return "gave up, bus busy";
    case LOCONET_TRANSMIT_NO_ECHO:
        return "no echo";
    case LOCONET_TRANSMIT_DISCONNECTED:
        return "bus disconnected";
    default:
        return "cancelled";
    }
}

static void on_message(void *ctx, const LocoNetMessageRaw *message) {
    const VirtualNode *const node = ctx;
    char text[48];
    describe(message, text, sizeof text);
    printf("%7.2f ms  %-6s received %s\n", (double)bus.now_us / MS_US, node->name, text);
    if (node == &bus.nodes[2]) received_at_yard++;
}

static void on_transmitted(void *ctx, const LocoNetMessageRaw *message, const LocoNetTransmitResult result) {
    const VirtualNode *const node = ctx;
    char text[48];
    describe(message, text, sizeof text);
    printf("%7.2f ms  %-6s %s: %s\n", (double)bus.now_us / MS_US, node->name, result_text(result), text);
}

static void send_switch(VirtualNode *node, const uint16_t address, const LocoNetSwitchDirection direction) {
    const LocoNetMessageSwitchRequest request = {
        .address = address,
        .direction = direction,
        .output = LOCONET_SWITCH_OUTPUT_ON,
    };
    LocoNetMessageRaw message;
    loconet_message_switch_request_encode(&request, &message);
    loconet_send(&node->loconet, &message);
}

static void send_sensor(VirtualNode *node, const uint16_t address, const LocoNetInputState state) {
    const LocoNetMessageInputReport report = {
        .address = address,
        .source = LOCONET_INPUT_SOURCE_SWITCH,
        .state = state,
    };
    LocoNetMessageRaw message;
    loconet_message_input_report_encode(&report, &message);
    loconet_send(&node->loconet, &message);
}

static void print_collisions(void) {
    for (int i = 0; i < bus.node_count; i++) {
        const LocoNetStats stats = loconet_stats(&bus.nodes[i].loconet);
        printf(
            "%-6s sent %lu, collisions %lu\n",
            bus.nodes[i].name,
            (unsigned long)stats.sent,
            (unsigned long)stats.collisions
        );
    }
}

int main(void) {
    virtual_bus_init(&bus, JITTER_SEED);
    VirtualNode *const panel = virtual_bus_add(&bus, "panel", on_message, on_transmitted);
    VirtualNode *const tower = virtual_bus_add(&bus, "tower", on_message, on_transmitted);
    virtual_bus_add(&bus, "yard", on_message, on_transmitted);
    virtual_bus_run_until(&bus, 300 * MS_US);

    printf("panel throws switch 7\n");
    send_switch(panel, 7, LOCONET_SWITCH_DIRECTION_THROWN);
    virtual_bus_run_until(&bus, 400 * MS_US);

    printf("\npanel and tower send at the same moment\n");
    send_switch(panel, 8, LOCONET_SWITCH_DIRECTION_CLOSED);
    send_sensor(tower, 12, LOCONET_INPUT_STATE_ON);
    virtual_bus_run_until(&bus, 600 * MS_US);

    printf("\n");
    print_collisions();
    return received_at_yard == EXPECTED_AT_YARD ? 0 : 1;
}
