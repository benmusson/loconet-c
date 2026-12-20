# Changelog

## Unreleased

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
