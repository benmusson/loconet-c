# Changelog

## 0.2.1 - 2026-12-25

- DIRF D5 set now means reverse, in `OPC_LOCO_DIRF` and slot data. The specification says it means forward,
  but command stations run a loco backwards that way.

## 0.2.0 - 2026-12-21

- `loconet.c` and `loconet.h` moved to `src/`. The CMake and ESP-IDF builds take them from there.
- `library.properties` for the Arduino IDE and `library.json` for PlatformIO, both for any architecture.
- Tested with arduino-cli and PlatformIO on the Arduino Uno, ESP32 and Raspberry Pi Pico.
- Two examples in plain C99, built and run with the tests: `virtual_bus`, three nodes on a simulated bus
  that doubles as a template for a port, and `decode`, which decodes LocoNet hex bytes.

## 0.1.1 - 2026-12-20

- API reference built with Doxygen, published to GitHub Pages from each release tag.
- The bus writes a packet one byte at a time, each after the previous byte's echo matched. A collision
  then leaves nothing queued in the UART, so the BREAK isn't followed by the rest of the packet. The
  ESP32 can only clear UART0's TX FIFO.
- A packet held during the start-up backoff ends as `LOCONET_TRANSMIT_DISCONNECTED` once the line
  has been at space for 100 ms, instead of waiting until the line returns.

## 0.1.0 - 2026-12-20

- CMake builds for a PC and for ESP-IDF, a host test runner and CI.
- `LocoNetMessageRaw`, with opcode length rules, checksum check and `loconet_message_raw_seal`.
- `LocoNetFramer`, which splits received bytes into packets.
- `LocoNetOPCode`, named as in the LocoNet Personal Use Edition 1.0 opcode summary, plus later
  extensions marked as outside it. Extension bytes with several meanings have one primary name and
  aliases defined from it. `loconet_opcode_to_string` gives every name of a byte, joined by `/`.
- Encode and decode for power (GPON, GPOFF, IDLE, BUSY), switch (SW_REQ, SW_ACK, SW_STATE and both
  SW_REP forms), sensor (INPUT_REP) and LONG_ACK messages. Addresses are the specification's
  A10..A0 plus one, 1 to 2048.
- Fixes over the original library: the input report's I bit is the source and its L bit the
  state (the masks were swapped); DIR=1 decodes as closed; SW_STATE encodes its own opcode.
- Encode and decode for loco messages (LOCO_SPD, LOCO_DIRF, LOCO_SND and the LOCO_F912
  extension), slot messages (LOCO_ADR, RQ_SL_DATA, MOVE_SLOTS, LINK_SLOTS, UNLINK_SLOTS,
  SLOT_STAT1), slot data (SL_RD_DATA, WR_SL_DATA) and IMM_PACKET. Functions are a mask with bit n
  for Fn. Direction follows the specification: DIRF D5=1 is forward.
- Encode and decode for CONSIST_FUNC, programming tasks and replies (slot 124) and the fast clock
  (slot 123). CV numbers are the specification's 10-bit CV address plus one, 1 to 1024. Fast clock
  minutes and hours count up from (256 - 60) and (256 - 24), the reading command stations send.
- `LocoNetEcho`, which compares bytes read back against the packet being sent without consuming
  them.
- `LocoNetPort`, the hooks a board provides, and `LocoNetBus`, which sends one packet at a time
  following pages 3 to 5 of the specification: 250 ms start-up backoff, carrier detect backoff,
  master and priority delays, priority drop when another device seizes the bus, 15-bit BREAK on a
  collision, at least 25 attempts over at least 375 ms, no-echo timeout and disconnect after 100 ms
  at space.
- `LocoNet`: `loconet_init`, `loconet_send` with a queue of `LOCONET_SEND_QUEUE_SIZE` packets,
  `on_message` and `on_transmitted` callbacks, port events, `loconet_port_detach`, which cancels
  queued packets, `loconet_stats` and names for send and transmit results. BUSY messages are
  dropped and counted.
- `loconet_message_raw_valid`, which checks a message's opcode, length, data bytes and checksum.
- Ports must make `now_us` and `wake_at` safe to call from any task, because `loconet_send` calls
  them.
- `.clang-format` and a CI job that fails when a C file isn't formatted with clang-format 21.1.8.
