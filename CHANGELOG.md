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
