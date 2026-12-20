/* SPDX-License-Identifier: GPL-3.0-or-later */

#ifndef LOCONET_TEST_FAKE_PORT_H
#define LOCONET_TEST_FAKE_PORT_H

#include <stdbool.h>
#include <stdint.h>

#include "loconet.h"

typedef struct FakePort {
    LocoNetPort port;
    int64_t now;
    int64_t wake;
    bool space;
    int packets;
    LocoNetMessageRaw written;
    int64_t written_at;
    int breaks;
    uint32_t break_us;
    int lock_depth;
    bool nested_lock;
} FakePort;

void fake_port_init(FakePort *fake);

#endif
