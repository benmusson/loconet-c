/* SPDX-License-Identifier: GPL-3.0-or-later */

#ifndef VIRTUAL_BUS_H
#define VIRTUAL_BUS_H

#include <stdbool.h>
#include <stdint.h>

#include "loconet.h"

#define VIRTUAL_BUS_MAX_NODES 4

typedef struct VirtualBus VirtualBus;

typedef struct VirtualNode {
    LocoNet loconet;
    LocoNetPort port;
    VirtualBus *bus;
    const char *name;
    uint8_t bit;
    int64_t wake_us;
} VirtualNode;

struct VirtualBus {
    VirtualNode nodes[VIRTUAL_BUS_MAX_NODES];
    int node_count;
    int64_t now_us;
    bool byte_on_line;
    uint8_t byte;
    int64_t byte_start_us;
    bool byte_seen;
    uint8_t writers;
    int64_t break_until_us;
    uint8_t breaker;
    uint32_t jitter_seed;
};

void virtual_bus_init(VirtualBus *bus, uint32_t jitter_seed);

VirtualNode *virtual_bus_add(
    VirtualBus *bus,
    const char *name,
    LocoNetMessageCallback on_message,
    LocoNetTransmittedCallback on_transmitted
);

bool virtual_bus_step(VirtualBus *bus);

void virtual_bus_run_until(VirtualBus *bus, int64_t until_us);

#endif
