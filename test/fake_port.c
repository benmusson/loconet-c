/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "fake_port.h"

#include <string.h>

static int64_t fake_now_us(void *ctx) {
    const FakePort *const fake = ctx;
    return fake->now;
}

static void fake_start_packet(FakePort *fake) {
    fake->written.size = 0;
    fake->written_at = fake->now;
    fake->packets++;
}

static void fake_write(void *ctx, const uint8_t *data, const uint8_t size) {
    FakePort *const fake = ctx;
    if (size > 0 && (data[0] & LOCONET_MASK_ANY_OPCODE)) fake_start_packet(fake);
    memcpy(&fake->written.data[fake->written.size], data, size);
    fake->written.size += size;
}

static void fake_send_break(void *ctx, const uint32_t duration_us) {
    FakePort *const fake = ctx;
    fake->break_us = duration_us;
    fake->breaks++;
}

static void fake_wake_at(void *ctx, const int64_t at_us) {
    FakePort *const fake = ctx;
    fake->wake = at_us;
}

static bool fake_line_space(void *ctx) {
    const FakePort *const fake = ctx;
    return fake->space;
}

static void fake_lock(void *ctx) {
    FakePort *const fake = ctx;
    if (fake->lock_depth > 0) fake->nested_lock = true;
    fake->lock_depth++;
}

static void fake_unlock(void *ctx) {
    FakePort *const fake = ctx;
    fake->lock_depth--;
}

void fake_port_init(FakePort *fake) {
    const LocoNetPort port = {
        .ctx = fake,
        .now_us = fake_now_us,
        .write = fake_write,
        .send_break = fake_send_break,
        .wake_at = fake_wake_at,
        .line_space = fake_line_space,
        .lock = fake_lock,
        .unlock = fake_unlock,
    };
    *fake = (FakePort){.port = port};
}
