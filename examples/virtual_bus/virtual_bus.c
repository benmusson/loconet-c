/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "virtual_bus.h"

#include <string.h>

#define VIRTUAL_BYTE_US (LOCONET_BYTE_BITS * LOCONET_BIT_US)
#define VIRTUAL_SEEN_US LOCONET_BIT_US
#define VIRTUAL_JITTER_US 100
#define VIRTUAL_NEVER INT64_MAX

static uint32_t virtual_jitter_us(VirtualBus *bus) {
    bus->jitter_seed = bus->jitter_seed * 1103515245u + 12345u;
    return (bus->jitter_seed >> 16) % VIRTUAL_JITTER_US;
}

static bool virtual_line_space(void *ctx) {
    const VirtualNode *const node = ctx;
    const VirtualBus *const bus = node->bus;
    const bool byte_seen = bus->byte_on_line && bus->now_us - bus->byte_start_us >= VIRTUAL_SEEN_US;
    return byte_seen || bus->breaker != 0;
}

static int64_t virtual_now_us(void *ctx) {
    const VirtualNode *const node = ctx;
    return node->bus->now_us;
}

static void virtual_put_byte(VirtualNode *node, const uint8_t byte) {
    VirtualBus *const bus = node->bus;
    bus->writers |= node->bit;
    if (bus->byte_on_line) {
        bus->byte &= byte;
        return;
    }
    bus->byte_on_line = true;
    bus->byte = byte;
    bus->byte_start_us = bus->now_us;
    bus->byte_seen = false;
    bus->writers = node->bit;
}

static void virtual_write(void *ctx, const uint8_t *data, const uint8_t size) {
    for (uint8_t i = 0; i < size; i++) virtual_put_byte(ctx, data[i]);
}

static void virtual_send_break(void *ctx, const uint32_t duration_us) {
    const VirtualNode *const node = ctx;
    VirtualBus *const bus = node->bus;
    bus->byte_on_line = false;
    bus->breaker |= node->bit;
    bus->break_until_us = bus->now_us + duration_us;
}

static void virtual_wake_at(void *ctx, const int64_t at_us) {
    VirtualNode *const node = ctx;
    node->wake_us = at_us + virtual_jitter_us(node->bus);
}

static int64_t virtual_earliest(const int64_t a, const int64_t b) {
    return a < b ? a : b;
}

static int64_t virtual_next_event_us(const VirtualBus *bus) {
    int64_t next = VIRTUAL_NEVER;
    for (int i = 0; i < bus->node_count; i++) next = virtual_earliest(next, bus->nodes[i].wake_us);
    if (bus->byte_on_line && !bus->byte_seen) next = virtual_earliest(next, bus->byte_start_us + VIRTUAL_SEEN_US);
    if (bus->byte_on_line) next = virtual_earliest(next, bus->byte_start_us + VIRTUAL_BYTE_US);
    if (bus->breaker) next = virtual_earliest(next, bus->break_until_us);
    return next;
}

static void virtual_show_byte(VirtualBus *bus) {
    if (!bus->byte_on_line || bus->byte_seen || bus->now_us < bus->byte_start_us + VIRTUAL_SEEN_US) return;
    bus->byte_seen = true;
    for (int i = 0; i < bus->node_count; i++) {
        if (!(bus->writers & bus->nodes[i].bit)) loconet_port_line_active(&bus->nodes[i].loconet);
    }
}

static void virtual_finish_byte(VirtualBus *bus) {
    if (!bus->byte_on_line || bus->now_us < bus->byte_start_us + VIRTUAL_BYTE_US) return;
    const uint8_t byte = bus->byte;
    bus->byte_on_line = false;
    for (int i = 0; i < bus->node_count; i++) loconet_port_byte(&bus->nodes[i].loconet, byte);
}

static void virtual_finish_break(VirtualBus *bus) {
    if (!bus->breaker || bus->now_us < bus->break_until_us) return;
    const uint8_t breaker = bus->breaker;
    bus->breaker = 0;
    for (int i = 0; i < bus->node_count; i++) {
        if (!(breaker & bus->nodes[i].bit)) loconet_port_break(&bus->nodes[i].loconet);
    }
}

static void virtual_wake_nodes(VirtualBus *bus) {
    for (int i = 0; i < bus->node_count; i++) {
        VirtualNode *const node = &bus->nodes[i];
        if (node->wake_us > bus->now_us) continue;
        node->wake_us = VIRTUAL_NEVER;
        loconet_port_wake(&node->loconet);
    }
}

void virtual_bus_init(VirtualBus *bus, const uint32_t jitter_seed) {
    memset(bus, 0, sizeof *bus);
    bus->jitter_seed = jitter_seed;
}

VirtualNode *virtual_bus_add(
    VirtualBus *bus,
    const char *name,
    const LocoNetMessageCallback on_message,
    const LocoNetTransmittedCallback on_transmitted
) {
    if (bus->node_count == VIRTUAL_BUS_MAX_NODES) return NULL;
    VirtualNode *const node = &bus->nodes[bus->node_count];
    *node = (VirtualNode){
        .bus = bus,
        .name = name,
        .bit = (uint8_t)(1u << bus->node_count),
        .wake_us = VIRTUAL_NEVER,
        .port = {
            .ctx = node,
            .now_us = virtual_now_us,
            .write = virtual_write,
            .send_break = virtual_send_break,
            .wake_at = virtual_wake_at,
            .line_space = virtual_line_space,
        },
    };
    const LocoNetConfig config = {.on_message = on_message, .on_transmitted = on_transmitted, .ctx = node};
    loconet_init(&node->loconet, &config);
    bus->node_count++;
    loconet_port_attach(&node->loconet, &node->port);
    return node;
}

bool virtual_bus_step(VirtualBus *bus) {
    const int64_t next = virtual_next_event_us(bus);
    if (next == VIRTUAL_NEVER) return false;
    bus->now_us = next;
    virtual_show_byte(bus);
    virtual_finish_byte(bus);
    virtual_finish_break(bus);
    virtual_wake_nodes(bus);
    return true;
}

void virtual_bus_run_until(VirtualBus *bus, const int64_t until_us) {
    while (virtual_next_event_us(bus) <= until_us) virtual_bus_step(bus);
    bus->now_us = until_us;
}
