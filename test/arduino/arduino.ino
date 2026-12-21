/* SPDX-License-Identifier: GPL-3.0-or-later */

#include <loconet.h>

static LocoNet loconet;
static const LocoNetConfig config = {};

void setup() {
    loconet_init(&loconet, &config);
    LocoNetMessageRaw message;
    loconet_message_power_on_encode(&message);
    loconet_send(&loconet, &message);
}

void loop() {
}
