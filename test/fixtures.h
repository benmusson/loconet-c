/* SPDX-License-Identifier: GPL-3.0-or-later */

#ifndef LOCONET_TEST_FIXTURES_H
#define LOCONET_TEST_FIXTURES_H

#include <stdbool.h>
#include <stdint.h>

#include "loconet.h"

#define FIXTURE_SIZE(bytes) ((uint8_t)sizeof(bytes))

extern const uint8_t fixture_power_on[2];
extern const uint8_t fixture_power_off[2];
extern const uint8_t fixture_sensor_report[4];

LocoNetMessageRaw fixture_message(const uint8_t *bytes, uint8_t size);
LocoNetMessageRaw fixture_largest_message(void);
bool fixture_message_equals(const LocoNetMessageRaw *message, const uint8_t *bytes, uint8_t size);

#endif
