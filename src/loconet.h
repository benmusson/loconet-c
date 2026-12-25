/* SPDX-License-Identifier: GPL-3.0-or-later */

/**
 * @file loconet.h
 * @brief Portable LocoNet wire format and transport.
 *
 * The library never allocates and never calls the operating system. Every
 * object is a struct owned by the caller.
 */

#ifndef LOCONET_H
#define LOCONET_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Major version of the library. */
#define LOCONET_VERSION_MAJOR 0
/** @brief Minor version of the library. */
#define LOCONET_VERSION_MINOR 2
/** @brief Patch version of the library. */
#define LOCONET_VERSION_PATCH 0
/** @brief Version of the library as a "major.minor.patch" string. */
#define LOCONET_VERSION "0.2.1"

/**
 * @brief The version of the compiled library.
 * @return The library's version as a "major.minor.patch" string, equal to
 *         LOCONET_VERSION when the header and source match.
 */
const char *loconet_version(void);

/** @brief LocoNet's bit rate, in bits per second. */
#define LOCONET_BAUD_RATE 16667

/** @brief The largest packet the length byte can express, checksum included. */
#define LOCONET_MESSAGE_MAX_SIZE 127
/** @brief The smallest packet: an opcode and a checksum. */
#define LOCONET_MESSAGE_MIN_SIZE 2
/** @brief The smallest variable-length packet: an opcode, the length byte and a checksum. */
#define LOCONET_MESSAGE_MIN_VARIABLE_SIZE 3
/** @brief Returned by loconet_opcode_length() when the opcode doesn't fix the length. */
#define LOCONET_MESSAGE_LENGTH_NOT_FIXED 0
/** @brief The XOR of every byte of a valid packet, checksum included. */
#define LOCONET_CHECKSUM_RESULT 0xFF

/** @brief Bit 7, set in an opcode and clear in every other byte of a packet. */
#define LOCONET_MASK_ANY_OPCODE 0x80
/** @brief The seven bits a data byte carries. */
#define LOCONET_MASK_DATA 0x7F
/** @brief Opcode bits 6..5, which encode the packet length. */
#define LOCONET_MASK_OPCODE_LENGTH 0x60
/** @brief Shift that brings the opcode length bits down to 0..3. */
#define LOCONET_SHIFT_OPCODE_LENGTH 5

/**
 * @brief LocoNet opcodes.
 *
 * Names follow the opcode summary of the LocoNet Personal Use Edition 1.0 specification. Opcodes
 * the specification doesn't list are later extensions, and are marked.
 *
 * Some extension bytes carry more than one message, and the bytes after the opcode tell them
 * apart. Each such byte has one primary name, and its other names are aliases defined from it.
 * Two aliases of the same byte can't both be case labels in one switch.
 */
typedef enum LocoNetOPCode {
    LOCONET_OPC_BUSY = 0x81,
    LOCONET_OPC_GPOFF = 0x82,
    LOCONET_OPC_GPON = 0x83,
    LOCONET_OPC_IDLE = 0x85,
    /** @brief Not in the LocoNet Personal Use Edition 1.0 specification. */
    LOCONET_OPC_RE_LOCORESET_BUTTON = 0x8A,
    LOCONET_OPC_LOCO_SPD = 0xA0,
    LOCONET_OPC_LOCO_DIRF = 0xA1,
    LOCONET_OPC_LOCO_SND = 0xA2,
    /** @brief Not in the LocoNet Personal Use Edition 1.0 specification. */
    LOCONET_OPC_LOCO_F912 = 0xA3,
    LOCONET_OPC_SW_REQ = 0xB0,
    LOCONET_OPC_SW_REP = 0xB1,
    LOCONET_OPC_INPUT_REP = 0xB2,
    LOCONET_OPC_LONG_ACK = 0xB4,
    LOCONET_OPC_SLOT_STAT1 = 0xB5,
    LOCONET_OPC_CONSIST_FUNC = 0xB6,
    LOCONET_OPC_UNLINK_SLOTS = 0xB8,
    LOCONET_OPC_LINK_SLOTS = 0xB9,
    LOCONET_OPC_MOVE_SLOTS = 0xBA,
    LOCONET_OPC_RQ_SL_DATA = 0xBB,
    LOCONET_OPC_SW_STATE = 0xBC,
    LOCONET_OPC_SW_ACK = 0xBD,
    /** @brief Not in the LocoNet Personal Use Edition 1.0 specification. */
    LOCONET_OPC_EXP_REQ_SLOT = 0xBE,
    LOCONET_OPC_LOCO_ADR = 0xBF,
    /** @brief Not in the LocoNet Personal Use Edition 1.0 specification. */
    LOCONET_OPC_MULTI_SENSE = 0xD0,
    /** @brief Not in the LocoNet Personal Use Edition 1.0 specification. */
    LOCONET_OPC_EXP_SLOT_MOVE = 0xD4,
    /** @brief Not in the LocoNet Personal Use Edition 1.0 specification. */
    LOCONET_OPC_PANEL_RESPONSE = 0xD7,
    /** @brief Not in the LocoNet Personal Use Edition 1.0 specification. */
    LOCONET_OPC_PANEL_QUERY = 0xDF,
    /** @brief Not in the LocoNet Personal Use Edition 1.0 specification. */
    LOCONET_OPC_MULTI_SENSE_LONG = 0xE0,
    /** @brief Not in the LocoNet Personal Use Edition 1.0 specification. */
    LOCONET_OPC_LISSY_UPDATE = 0xE4,
    LOCONET_OPC_PEER_XFER = 0xE5,
    /** @brief Not in the LocoNet Personal Use Edition 1.0 specification. */
    LOCONET_OPC_ALM_READ = 0xE6,
    /**
     * @brief Same byte as LOCONET_OPC_ALM_READ; the bytes after the opcode tell them apart. Not in the
     *        specification.
     */
    LOCONET_OPC_EXP_RD_SL_DATA = LOCONET_OPC_ALM_READ,
    LOCONET_OPC_SL_RD_DATA = 0xE7,
    LOCONET_OPC_IMM_PACKET = 0xED,
    /** @brief Not in the LocoNet Personal Use Edition 1.0 specification. */
    LOCONET_OPC_IMM_PACKET_2 = 0xEE,
    /**
     * @brief Same byte as LOCONET_OPC_IMM_PACKET_2; the bytes after the opcode tell them apart. Not in the
     *        specification.
     */
    LOCONET_OPC_ALM_WRITE = LOCONET_OPC_IMM_PACKET_2,
    /**
     * @brief Same byte as LOCONET_OPC_IMM_PACKET_2; the bytes after the opcode tell them apart. Not in the
     *        specification.
     */
    LOCONET_OPC_EXP_WR_SL_DATA = LOCONET_OPC_IMM_PACKET_2,
    LOCONET_OPC_WR_SL_DATA = 0xEF,
} LocoNetOPCode;

/**
 * @brief The name of an opcode, for logs.
 * @param opcode Any byte.
 * @return The name without its LOCONET_OPC_ prefix, such as "SW_REQ". A byte with aliases gives
 *         every name, joined by '/'. A byte that isn't a known opcode gives "UNKNOWN".
 */
const char *loconet_opcode_to_string(uint8_t opcode);

/**
 * @brief The packet length an opcode implies, from its bits 6..5.
 * @param opcode The first byte of a packet.
 * @return 2, 4 or 6 bytes, checksum included, or LOCONET_MESSAGE_LENGTH_NOT_FIXED when the
 *         second byte holds the length or @p opcode isn't an opcode.
 */
int loconet_opcode_length(uint8_t opcode);

/**
 * @brief One raw LocoNet packet, from the opcode through the checksum.
 *
 * A zero-initialised message is empty and ready for loconet_message_raw_add().
 */
typedef struct LocoNetMessageRaw {
    /** @brief The packet's bytes. Only the first @ref size are meaningful. */
    uint8_t data[LOCONET_MESSAGE_MAX_SIZE];
    /** @brief The number of bytes in @ref data. */
    uint8_t size;
} LocoNetMessageRaw;

/**
 * @brief The opcode of a message.
 * @param raw The message.
 * @return The first byte, or 0 when the message is empty.
 */
uint8_t loconet_message_raw_opcode(const LocoNetMessageRaw *raw);

/**
 * @brief Append one byte to a message.
 * @param raw  The message.
 * @param byte The byte to append.
 * @return false when the message already holds LOCONET_MESSAGE_MAX_SIZE bytes, leaving it unchanged.
 */
bool loconet_message_raw_add(LocoNetMessageRaw *raw, uint8_t byte);

/**
 * @brief Whether a message's checksum is correct.
 * @param raw The message, checksum included.
 * @return true when the message has at least LOCONET_MESSAGE_MIN_SIZE bytes and they XOR to
 *         LOCONET_CHECKSUM_RESULT.
 */
bool loconet_message_raw_checksum_ok(const LocoNetMessageRaw *raw);

/**
 * @brief Whether a message is well formed: an opcode first, the length its opcode or count byte
 *        gives, data bytes with bit 7 clear, and a correct checksum.
 * @param raw The message, checksum included.
 * @return true when every rule holds.
 */
bool loconet_message_raw_valid(const LocoNetMessageRaw *raw);

/**
 * @brief Compute the checksum of the bytes added so far and append it.
 * @param raw The message without its checksum.
 * @return false when the message is already full, leaving it unchanged.
 */
bool loconet_message_raw_seal(LocoNetMessageRaw *raw);

/**
 * @brief Splits a stream of received bytes into LocoNet packets.
 *
 * A zero-initialised framer is ready to use:
 * @code
 * LocoNetFramer framer = {0};
 * @endcode
 * Fields are private.
 */
typedef struct LocoNetFramer {
    LocoNetMessageRaw partial;
    uint8_t expected;
} LocoNetFramer;

/** @brief The outcome of feeding one byte to a framer. */
typedef enum LocoNetFramerResult {
    /** @brief No packet completed. */
    LOCONET_FRAMER_NEED_MORE = 0,
    /** @brief A packet completed and was copied out. */
    LOCONET_FRAMER_PACKET,
    /** @brief An incomplete packet was discarded. */
    LOCONET_FRAMER_DROPPED,
} LocoNetFramerResult;

/**
 * @brief Feed one received byte to the framer.
 * @param framer The framer. A zero-initialised framer is ready to use.
 * @param byte   The byte read from the bus.
 * @param out    Receives the packet when the result is LOCONET_FRAMER_PACKET; untouched otherwise.
 * @return LOCONET_FRAMER_PACKET when @p out holds a complete packet (checksum not verified),
 *         LOCONET_FRAMER_DROPPED when this byte abandoned an incomplete packet or was an invalid
 *         length (the byte itself has still been used), LOCONET_FRAMER_NEED_MORE otherwise,
 *         including a data byte with no packet in progress, which is ignored.
 */
LocoNetFramerResult loconet_framer_push(LocoNetFramer *framer, uint8_t byte, LocoNetMessageRaw *out);

/**
 * @brief Discard any incomplete packet. Call on a BREAK or a UART error.
 * @param framer The framer.
 */
void loconet_framer_reset(LocoNetFramer *framer);

/** @brief The 7 least significant address bits, carried in the first data byte. */
#define LOCONET_MASK_ADDRESS_LSB 0x7F
/** @brief The 4 most significant address bits, carried in the low bits of the second data byte. */
#define LOCONET_MASK_ADDRESS_MSB 0x0F
/** @brief Shift that moves the most significant address bits above the 7 least significant. */
#define LOCONET_SHIFT_ADDRESS_MSB 7

/** @brief Switch request DIR bit: 1 for closed (green), 0 for thrown (red). */
#define LOCONET_MASK_SW_DIRECTION 0x20
/** @brief Switch request ON bit: 1 for output on, 0 for output off. */
#define LOCONET_MASK_SW_OUTPUT 0x10
/** @brief Switch report bit 6: 1 for an input report, 0 for an output report. */
#define LOCONET_MASK_SW_REPORT_INPUT 0x40
/** @brief Switch output report C bit: 1 when the closed output line is on. */
#define LOCONET_MASK_SW_REPORT_CLOSED 0x20
/** @brief Switch output report T bit: 1 when the thrown output line is on. */
#define LOCONET_MASK_SW_REPORT_THROWN 0x10

/** @brief Input report X bit. Always 1; 0 is reserved by the specification. */
#define LOCONET_MASK_INPUT_CONTROL 0x40
/** @brief Input I bit: 1 for a switch input, 0 for an aux input. */
#define LOCONET_MASK_INPUT_SOURCE 0x20
/** @brief Input L bit: 1 when the input is high, 0 when it is low. */
#define LOCONET_MASK_INPUT_STATE 0x10

/** @brief The lowest switch or input address: the specification's A10..A0 of 0, plus one. */
#define LOCONET_ADDRESS_MIN 1
/** @brief The highest switch or input address: the specification's A10..A0 of 2047, plus one. */
#define LOCONET_ADDRESS_MAX 2048

/** @brief The position a switch is set to. */
typedef enum LocoNetSwitchDirection {
    LOCONET_SWITCH_DIRECTION_THROWN = 0,
    LOCONET_SWITCH_DIRECTION_CLOSED = 1,
} LocoNetSwitchDirection;

/** @brief Whether a switch output is driven. */
typedef enum LocoNetSwitchOutput {
    LOCONET_SWITCH_OUTPUT_OFF = 0,
    LOCONET_SWITCH_OUTPUT_ON = 1,
} LocoNetSwitchOutput;

/** @brief The I bit: whether a report comes from a DS54 switch input or aux input. */
typedef enum LocoNetInputSource {
    LOCONET_INPUT_SOURCE_AUX = 0,
    LOCONET_INPUT_SOURCE_SWITCH = 1,
} LocoNetInputSource;

/** @brief The level of an input. */
typedef enum LocoNetInputState {
    LOCONET_INPUT_STATE_OFF = 0,
    LOCONET_INPUT_STATE_ON = 1,
} LocoNetInputState;

/**
 * @brief Encode OPC_GPON, which asks for global track power on.
 * @param out Receives the message.
 * @return true; the message has no fields that can be out of range.
 */
bool loconet_message_power_on_encode(LocoNetMessageRaw *out);

/**
 * @brief Whether a message is OPC_GPON.
 * @param in The message.
 * @return true when the opcode and length match.
 */
bool loconet_message_power_on_decode(const LocoNetMessageRaw *in);

/**
 * @brief Encode OPC_GPOFF, which asks for global track power off.
 * @param out Receives the message.
 * @return true; the message has no fields that can be out of range.
 */
bool loconet_message_power_off_encode(LocoNetMessageRaw *out);

/**
 * @brief Whether a message is OPC_GPOFF.
 * @param in The message.
 * @return true when the opcode and length match.
 */
bool loconet_message_power_off_decode(const LocoNetMessageRaw *in);

/**
 * @brief Encode OPC_IDLE, which forces the idle state and broadcasts an emergency stop.
 * @param out Receives the message.
 * @return true; the message has no fields that can be out of range.
 */
bool loconet_message_idle_encode(LocoNetMessageRaw *out);

/**
 * @brief Whether a message is OPC_IDLE.
 * @param in The message.
 * @return true when the opcode and length match.
 */
bool loconet_message_idle_decode(const LocoNetMessageRaw *in);

/**
 * @brief Encode OPC_BUSY, the master's busy code.
 * @param out Receives the message.
 * @return true; the message has no fields that can be out of range.
 */
bool loconet_message_busy_encode(LocoNetMessageRaw *out);

/**
 * @brief Whether a message is OPC_BUSY.
 * @param in The message.
 * @return true when the opcode and length match.
 */
bool loconet_message_busy_decode(const LocoNetMessageRaw *in);

/** @brief Sets a switch: OPC_SW_REQ, or OPC_SW_ACK when an acknowledgement is wanted. */
typedef struct LocoNetMessageSwitchRequest {
    /** @brief 1 to 2048: the specification's A10..A0, plus one. */
    uint16_t address;
    LocoNetSwitchDirection direction;
    LocoNetSwitchOutput output;
} LocoNetMessageSwitchRequest;

/**
 * @brief Encode OPC_SW_REQ.
 * @param in  The request.
 * @param out Receives the message.
 * @return false when the address or an enum value is out of range.
 */
bool loconet_message_switch_request_encode(const LocoNetMessageSwitchRequest *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_SW_REQ.
 * @param in  The message.
 * @param out Receives the request.
 * @return false when the message isn't OPC_SW_REQ.
 */
bool loconet_message_switch_request_decode(const LocoNetMessageRaw *in, LocoNetMessageSwitchRequest *out);

/**
 * @brief Encode OPC_SW_ACK, a switch request the command station acknowledges with OPC_LONG_ACK.
 * @param in  The request.
 * @param out Receives the message.
 * @return false when the address or an enum value is out of range.
 */
bool loconet_message_switch_ack_encode(const LocoNetMessageSwitchRequest *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_SW_ACK.
 * @param in  The message.
 * @param out Receives the request.
 * @return false when the message isn't OPC_SW_ACK.
 */
bool loconet_message_switch_ack_decode(const LocoNetMessageRaw *in, LocoNetMessageSwitchRequest *out);

/** @brief Asks for a switch's state: OPC_SW_STATE. The answer comes as OPC_LONG_ACK. */
typedef struct LocoNetMessageSwitchStateRequest {
    /** @brief 1 to 2048: the specification's A10..A0, plus one. */
    uint16_t address;
} LocoNetMessageSwitchStateRequest;

/**
 * @brief Encode OPC_SW_STATE.
 * @param in  The request.
 * @param out Receives the message.
 * @return false when the address is out of range.
 */
bool loconet_message_switch_state_request_encode(const LocoNetMessageSwitchStateRequest *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_SW_STATE.
 * @param in  The message.
 * @param out Receives the request.
 * @return false when the message isn't OPC_SW_STATE.
 */
bool loconet_message_switch_state_request_decode(const LocoNetMessageRaw *in, LocoNetMessageSwitchStateRequest *out);

/** @brief The level of a turnout feedback input: OPC_SW_REP with bit 6 set. */
typedef struct LocoNetMessageSwitchInputReport {
    /** @brief 1 to 2048: the turnout the input belongs to, as the specification's A10..A0 plus one. */
    uint16_t address;
    LocoNetInputSource source;
    LocoNetInputState state;
} LocoNetMessageSwitchInputReport;

/**
 * @brief Encode an OPC_SW_REP input report.
 * @param in  The report.
 * @param out Receives the message.
 * @return false when the address or an enum value is out of range.
 */
bool loconet_message_switch_input_report_encode(const LocoNetMessageSwitchInputReport *in, LocoNetMessageRaw *out);

/**
 * @brief Decode an OPC_SW_REP input report.
 * @param in  The message.
 * @param out Receives the report.
 * @return false when the message isn't OPC_SW_REP or is an output report.
 */
bool loconet_message_switch_input_report_decode(const LocoNetMessageRaw *in, LocoNetMessageSwitchInputReport *out);

/** @brief The levels of a switch's two output lines: OPC_SW_REP with bit 6 clear. */
typedef struct LocoNetMessageSwitchOutputReport {
    /** @brief 1 to 2048: the specification's A10..A0, plus one. */
    uint16_t address;
    LocoNetSwitchOutput closed;
    LocoNetSwitchOutput thrown;
} LocoNetMessageSwitchOutputReport;

/**
 * @brief Encode an OPC_SW_REP output report.
 * @param in  The report.
 * @param out Receives the message.
 * @return false when the address or an enum value is out of range.
 */
bool loconet_message_switch_output_report_encode(const LocoNetMessageSwitchOutputReport *in, LocoNetMessageRaw *out);

/**
 * @brief Decode an OPC_SW_REP output report.
 * @param in  The message.
 * @param out Receives the report.
 * @return false when the message isn't OPC_SW_REP or is an input report.
 */
bool loconet_message_switch_output_report_decode(const LocoNetMessageRaw *in, LocoNetMessageSwitchOutputReport *out);

/** @brief The level of a sensor input: OPC_INPUT_REP. */
typedef struct LocoNetMessageInputReport {
    /** @brief 1 to 2048: the specification's A10..A0, plus one. */
    uint16_t address;
    LocoNetInputSource source;
    LocoNetInputState state;
} LocoNetMessageInputReport;

/**
 * @brief Encode OPC_INPUT_REP.
 * @param in  The report.
 * @param out Receives the message.
 * @return false when the address or an enum value is out of range.
 */
bool loconet_message_input_report_encode(const LocoNetMessageInputReport *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_INPUT_REP.
 * @param in  The message.
 * @param out Receives the report.
 * @return false when the message isn't OPC_INPUT_REP.
 */
bool loconet_message_input_report_decode(const LocoNetMessageRaw *in, LocoNetMessageInputReport *out);

/** @brief A response to a request: OPC_LONG_ACK. */
typedef struct LocoNetMessageLongAck {
    /** @brief The opcode being answered, with bit 7 set. 0x80 is a valid failure code. */
    uint8_t opcode;
    /** @brief The response code, 0 to 127. Its meaning depends on @ref opcode. */
    uint8_t response;
} LocoNetMessageLongAck;

/**
 * @brief Encode OPC_LONG_ACK.
 * @param in  The acknowledgement.
 * @param out Receives the message.
 * @return false when @ref LocoNetMessageLongAck::opcode lacks bit 7 or the response is over 127.
 */
bool loconet_message_long_ack_encode(const LocoNetMessageLongAck *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_LONG_ACK.
 * @param in  The message.
 * @param out Receives the acknowledgement.
 * @return false when the message isn't OPC_LONG_ACK.
 */
bool loconet_message_long_ack_decode(const LocoNetMessageRaw *in, LocoNetMessageLongAck *out);

/** @brief The highest slot number: slots are 7-bit values. */
#define LOCONET_SLOT_MAX 127
/** @brief Slot 0: an OPC_SL_RD_DATA from it returns the master's configuration instead of loco data. */
#define LOCONET_SLOT_MASTER_CONFIG 0
/** @brief Slot 123 (0x7B): the fast clock, with its own layout. */
#define LOCONET_SLOT_FAST_CLOCK 123
/** @brief Slot 124 (0x7C): the programming track, with its own layout. */
#define LOCONET_SLOT_PROGRAMMER 124

/** @brief Speed 0, stopping with inertia. */
#define LOCONET_SPEED_STOP 0
/** @brief Speed 0, stopping at once. */
#define LOCONET_SPEED_EMERGENCY_STOP 1
/** @brief The highest speed. */
#define LOCONET_SPEED_MAX 127

/** @brief The highest loco address: 7 low bits in ADR and 7 high bits in ADR2. */
#define LOCONET_LOCO_ADDRESS_MAX 16383
/** @brief The highest throttle ID: 7 low bits in ID1 and 7 high bits in ID2. */
#define LOCONET_THROTTLE_ID_MAX 16383
/** @brief Shift that moves the high 7 bits of a 14-bit value above the low 7. */
#define LOCONET_SHIFT_DATA_HIGH 7

/** @brief The bit for function @p n in a functions mask: F0 is bit 0, F12 is bit 12. */
#define LOCONET_FUNCTION(n) ((uint32_t)1 << (n))

/**
 * @brief DIRF D5 (SL_DIR): 1 for reverse.
 *
 * The specification says 1 is forward, but command stations and decoders run a loco in reverse when it is set.
 */
#define LOCONET_MASK_DIRF_DIRECTION 0x20
/** @brief DIRF D4 (SL_F0): 1 when F0, the directional lighting, is on. */
#define LOCONET_MASK_DIRF_F0 0x10
/** @brief DIRF D3..D0: F4 to F1. */
#define LOCONET_MASK_DIRF_F1_F4 0x0F
/** @brief SND D3..D0: F8 to F5. */
#define LOCONET_MASK_SND_F5_F8 0x0F
/** @brief OPC_LOCO_F912 D3..D0: F12 to F9. Not in the specification. */
#define LOCONET_MASK_F912_F9_F12 0x0F

/** @brief STAT1 D6 (SL_CONUP): this slot is linked up to another slot in a consist. */
#define LOCONET_MASK_STAT1_CONUP 0x40
/** @brief STAT1 D5..D4 (SL_BUSY, SL_ACTIVE): the slot's activity. */
#define LOCONET_MASK_STAT1_ACTIVITY 0x30
/** @brief Shift that brings the STAT1 activity bits down to 0..3. */
#define LOCONET_SHIFT_STAT1_ACTIVITY 4
/** @brief STAT1 D3 (SL_CONDN): another slot is linked into this slot. */
#define LOCONET_MASK_STAT1_CONDN 0x08
/** @brief STAT1 D2..D0: the decoder type. */
#define LOCONET_MASK_STAT1_DECODER_TYPE 0x07

/** @brief TRK D0 (GTRK_POWER): 1 when DCC packets are on. */
#define LOCONET_MASK_TRK_POWER 0x01
/** @brief TRK D1 (GTRK_IDLE): 0 when the track is paused by an emergency stop broadcast. */
#define LOCONET_MASK_TRK_IDLE 0x02
/** @brief TRK D2 (GTRK_MLOK1): 1 when the master implements LocoNet 1.1. */
#define LOCONET_MASK_TRK_MLOK1 0x04
/** @brief TRK D3 (GTRK_PROG_BUSY): 1 when the programming track is busy. */
#define LOCONET_MASK_TRK_PROG_BUSY 0x08

/** @brief SS2 D3: 1 when ID1/ID2 hold an expansion, 0 when they hold an encoded alias. */
#define LOCONET_MASK_SS2_EXPANSION 0x08
/** @brief SS2 D2: 1 when the expansion in ID1/ID2 isn't an ID. */
#define LOCONET_MASK_SS2_NOT_ID 0x04
/** @brief SS2 D0: 1 when this slot has suppressed advanced consisting. */
#define LOCONET_MASK_SS2_ADVANCED_CONSIST_SUPPRESSED 0x01

/** @brief The count byte of OPC_SL_RD_DATA and OPC_WR_SL_DATA: the whole message is 14 bytes. */
#define LOCONET_SLOT_DATA_SIZE 0x0E
/** @brief The count byte of OPC_IMM_PACKET: the whole message is 11 bytes. */
#define LOCONET_IMM_PACKET_SIZE 0x0B
/** @brief The fixed third byte of OPC_IMM_PACKET. */
#define LOCONET_IMM_PACKET_MARKER 0x7F
/** @brief REPS D6..D4: the number of IM bytes. */
#define LOCONET_MASK_IMM_REPS_COUNT 0x70
/** @brief Shift that brings the REPS byte count down to 0..7. */
#define LOCONET_SHIFT_IMM_REPS_COUNT 4
/** @brief REPS D2..D0: the repeat count. */
#define LOCONET_MASK_IMM_REPS_REPEAT 0x07
/** @brief DHI D5: always 1. */
#define LOCONET_MASK_IMM_DHI_FIXED 0x20
/** @brief The most DCC bytes OPC_IMM_PACKET carries: IM1 to IM5. */
#define LOCONET_IMM_PACKET_MAX_BYTES 5
/** @brief The highest repeat count. */
#define LOCONET_IMM_PACKET_MAX_REPEAT 7

/** @brief Which way a loco is set to move. */
typedef enum LocoNetDirection {
    LOCONET_DIRECTION_REVERSE = 0,
    LOCONET_DIRECTION_FORWARD = 1,
} LocoNetDirection;

/** @brief STAT1 SL_BUSY and SL_ACTIVE: whether a slot holds a loco and is refreshed. */
typedef enum LocoNetSlotActivity {
    /** @brief No valid data, not refreshed. */
    LOCONET_SLOT_ACTIVITY_FREE = 0,
    /** @brief Loco address in the slot, refreshed. */
    LOCONET_SLOT_ACTIVITY_COMMON = 1,
    /** @brief Loco address in the slot, not refreshed. */
    LOCONET_SLOT_ACTIVITY_IDLE = 2,
    /** @brief Loco address in the slot, refreshed. */
    LOCONET_SLOT_ACTIVITY_IN_USE = 3,
} LocoNetSlotActivity;

/** @brief STAT1 SL_CONUP and SL_CONDN: a slot's place in a consist. */
typedef enum LocoNetSlotConsist {
    /** @brief Not in a consist. */
    LOCONET_SLOT_CONSIST_NONE = 0,
    /** @brief Top of a consist, linked downwards only. Its speed and direction drive the consist. */
    LOCONET_SLOT_CONSIST_TOP,
    /** @brief Middle of a consist, linked up and down. */
    LOCONET_SLOT_CONSIST_MID,
    /** @brief Member of a consist, linked upwards only. */
    LOCONET_SLOT_CONSIST_MEMBER,
} LocoNetSlotConsist;

/** @brief The speed step mode in STAT1's decoder type. */
typedef enum LocoNetSpeedSteps {
    LOCONET_SPEED_STEPS_28 = 0,
    /** @brief 28 steps, sent as trinary packets. */
    LOCONET_SPEED_STEPS_28_TRINARY,
    LOCONET_SPEED_STEPS_14,
    LOCONET_SPEED_STEPS_128,
} LocoNetSpeedSteps;

/** @brief A slot's STAT1 byte. SL_SPURGE is internal to the master and never sent. */
typedef struct LocoNetSlotStatus {
    LocoNetSlotActivity activity;
    LocoNetSlotConsist consist;
    LocoNetSpeedSteps speed_steps;
    /** @brief Advanced DCC consisting allowed. Only with 28 or 128 steps. */
    bool advanced_consisting;
} LocoNetSlotStatus;

/** @brief The master's global track status: the TRK byte. */
typedef struct LocoNetTrackStatus {
    /** @brief DCC packets are on: global power up. */
    bool power;
    /** @brief The track runs: false while paused by an emergency stop broadcast. */
    bool running;
    /** @brief The master implements LocoNet 1.1. */
    bool loconet_1_1;
    /** @brief The programming track is busy. */
    bool programming_busy;
} LocoNetTrackStatus;

/** @brief A slot's SS2 byte. */
typedef struct LocoNetSlotStatus2 {
    /** @brief ID1/ID2 hold an expansion rather than an encoded alias. */
    bool expansion;
    /** @brief The expansion in ID1/ID2 isn't an ID. */
    bool not_id;
    /** @brief Advanced consisting is suppressed for this slot. */
    bool advanced_consist_suppressed;
} LocoNetSlotStatus2;

/** @brief Sets a slot's speed: OPC_LOCO_SPD. */
typedef struct LocoNetMessageLocoSpeed {
    uint8_t slot;
    /** @brief LOCONET_SPEED_STOP, LOCONET_SPEED_EMERGENCY_STOP, or 2 to LOCONET_SPEED_MAX. */
    uint8_t speed;
} LocoNetMessageLocoSpeed;

/**
 * @brief Encode OPC_LOCO_SPD.
 * @param in  The speed.
 * @param out Receives the message.
 * @return false when the slot or speed is over 127.
 */
bool loconet_message_loco_speed_encode(const LocoNetMessageLocoSpeed *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_LOCO_SPD.
 * @param in  The message.
 * @param out Receives the speed.
 * @return false when the message isn't OPC_LOCO_SPD.
 */
bool loconet_message_loco_speed_decode(const LocoNetMessageRaw *in, LocoNetMessageLocoSpeed *out);

/** @brief Sets a slot's direction and F0 to F4: OPC_LOCO_DIRF. */
typedef struct LocoNetMessageLocoDirf {
    uint8_t slot;
    LocoNetDirection direction;
    /** @brief F0 to F4, as LOCONET_FUNCTION() bits. */
    uint32_t functions;
} LocoNetMessageLocoDirf;

/**
 * @brief Encode OPC_LOCO_DIRF.
 * @param in  The direction and functions.
 * @param out Receives the message.
 * @return false when the slot is over 127, the direction is out of range, or a function above F4
 *         is set.
 */
bool loconet_message_loco_dirf_encode(const LocoNetMessageLocoDirf *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_LOCO_DIRF.
 * @param in  The message.
 * @param out Receives the direction and functions.
 * @return false when the message isn't OPC_LOCO_DIRF.
 */
bool loconet_message_loco_dirf_decode(const LocoNetMessageRaw *in, LocoNetMessageLocoDirf *out);

/** @brief Sets a slot's F5 to F8: OPC_LOCO_SND. */
typedef struct LocoNetMessageLocoSound {
    uint8_t slot;
    /** @brief F5 to F8, as LOCONET_FUNCTION() bits. */
    uint32_t functions;
} LocoNetMessageLocoSound;

/**
 * @brief Encode OPC_LOCO_SND.
 * @param in  The functions.
 * @param out Receives the message.
 * @return false when the slot is over 127 or a function outside F5 to F8 is set.
 */
bool loconet_message_loco_sound_encode(const LocoNetMessageLocoSound *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_LOCO_SND.
 * @param in  The message.
 * @param out Receives the functions.
 * @return false when the message isn't OPC_LOCO_SND.
 */
bool loconet_message_loco_sound_decode(const LocoNetMessageRaw *in, LocoNetMessageLocoSound *out);

/** @brief Sets a slot's F9 to F12: OPC_LOCO_F912. Not in the specification. */
typedef struct LocoNetMessageLocoF912 {
    uint8_t slot;
    /** @brief F9 to F12, as LOCONET_FUNCTION() bits. */
    uint32_t functions;
} LocoNetMessageLocoF912;

/**
 * @brief Encode OPC_LOCO_F912.
 * @param in  The functions.
 * @param out Receives the message.
 * @return false when the slot is over 127 or a function outside F9 to F12 is set.
 */
bool loconet_message_loco_f912_encode(const LocoNetMessageLocoF912 *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_LOCO_F912.
 * @param in  The message.
 * @param out Receives the functions.
 * @return false when the message isn't OPC_LOCO_F912.
 */
bool loconet_message_loco_f912_decode(const LocoNetMessageRaw *in, LocoNetMessageLocoF912 *out);

/**
 * @brief Asks the master for a loco's slot: OPC_LOCO_ADR. The answer is OPC_SL_RD_DATA.
 *
 * The first argument is the address's high 7 bits and the second its low 7 bits. A high byte of
 * 0 is a short address, and an address of 0 selects the analog loco.
 */
typedef struct LocoNetMessageLocoAddress {
    /** @brief 0 to LOCONET_LOCO_ADDRESS_MAX. 0 is the analog loco. */
    uint16_t address;
} LocoNetMessageLocoAddress;

/**
 * @brief Encode OPC_LOCO_ADR.
 * @param in  The address.
 * @param out Receives the message.
 * @return false when the address is over LOCONET_LOCO_ADDRESS_MAX.
 */
bool loconet_message_loco_address_encode(const LocoNetMessageLocoAddress *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_LOCO_ADR.
 * @param in  The message.
 * @param out Receives the address.
 * @return false when the message isn't OPC_LOCO_ADR.
 */
bool loconet_message_loco_address_decode(const LocoNetMessageRaw *in, LocoNetMessageLocoAddress *out);

/** @brief Asks for a slot's data: OPC_RQ_SL_DATA. The answer is OPC_SL_RD_DATA. */
typedef struct LocoNetMessageSlotDataRequest {
    uint8_t slot;
} LocoNetMessageSlotDataRequest;

/**
 * @brief Encode OPC_RQ_SL_DATA.
 * @param in  The request.
 * @param out Receives the message.
 * @return false when the slot is over 127.
 */
bool loconet_message_slot_data_request_encode(const LocoNetMessageSlotDataRequest *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_RQ_SL_DATA.
 * @param in  The message.
 * @param out Receives the request.
 * @return false when the message isn't OPC_RQ_SL_DATA.
 */
bool loconet_message_slot_data_request_decode(const LocoNetMessageRaw *in, LocoNetMessageSlotDataRequest *out);

/**
 * @brief Moves a slot's data to another slot: OPC_MOVE_SLOTS.
 *
 * A source of 0 is a dispatch get. A destination of 0 is a dispatch put. Equal source and
 * destination mark the slot in use.
 */
typedef struct LocoNetMessageMoveSlots {
    uint8_t source;
    uint8_t destination;
} LocoNetMessageMoveSlots;

/**
 * @brief Encode OPC_MOVE_SLOTS.
 * @param in  The move.
 * @param out Receives the message.
 * @return false when a slot is over 127.
 */
bool loconet_message_move_slots_encode(const LocoNetMessageMoveSlots *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_MOVE_SLOTS.
 * @param in  The message.
 * @param out Receives the move.
 * @return false when the message isn't OPC_MOVE_SLOTS.
 */
bool loconet_message_move_slots_decode(const LocoNetMessageRaw *in, LocoNetMessageMoveSlots *out);

/** @brief Links one slot to another in a consist: OPC_LINK_SLOTS, or unlinks them: OPC_UNLINK_SLOTS. */
typedef struct LocoNetMessageSlotLink {
    /** @brief SL1, the slot linked or unlinked. */
    uint8_t slave;
    /** @brief SL2, the slot it is linked to or unlinked from. */
    uint8_t master;
} LocoNetMessageSlotLink;

/**
 * @brief Encode OPC_LINK_SLOTS.
 * @param in  The link.
 * @param out Receives the message.
 * @return false when a slot is over 127.
 */
bool loconet_message_link_slots_encode(const LocoNetMessageSlotLink *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_LINK_SLOTS.
 * @param in  The message.
 * @param out Receives the link.
 * @return false when the message isn't OPC_LINK_SLOTS.
 */
bool loconet_message_link_slots_decode(const LocoNetMessageRaw *in, LocoNetMessageSlotLink *out);

/**
 * @brief Encode OPC_UNLINK_SLOTS.
 * @param in  The link to remove.
 * @param out Receives the message.
 * @return false when a slot is over 127.
 */
bool loconet_message_unlink_slots_encode(const LocoNetMessageSlotLink *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_UNLINK_SLOTS.
 * @param in  The message.
 * @param out Receives the link to remove.
 * @return false when the message isn't OPC_UNLINK_SLOTS.
 */
bool loconet_message_unlink_slots_decode(const LocoNetMessageRaw *in, LocoNetMessageSlotLink *out);

/** @brief Writes a slot's STAT1 byte: OPC_SLOT_STAT1. */
typedef struct LocoNetMessageSlotStatus {
    uint8_t slot;
    LocoNetSlotStatus status;
} LocoNetMessageSlotStatus;

/**
 * @brief Encode OPC_SLOT_STAT1.
 * @param in  The status.
 * @param out Receives the message.
 * @return false when the slot is over 127, an enum value is out of range, or advanced
 *         consisting is set with 14 steps or 28 trinary.
 */
bool loconet_message_slot_status_encode(const LocoNetMessageSlotStatus *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_SLOT_STAT1.
 * @param in  The message.
 * @param out Receives the status.
 * @return false when the message isn't OPC_SLOT_STAT1 or its decoder type is reserved.
 */
bool loconet_message_slot_status_decode(const LocoNetMessageRaw *in, LocoNetMessageSlotStatus *out);

/**
 * @brief A loco slot's data: OPC_SL_RD_DATA from the master, or OPC_WR_SL_DATA to it.
 *
 * Slots 0, 123 and 124 have their own layouts, so they are refused here. Slot 124 is
 * LocoNetMessageProgrammerTask and LocoNetMessageProgrammerReply; slot 123 is
 * LocoNetMessageFastClock.
 */
typedef struct LocoNetMessageSlotData {
    /** @brief 1 to 127, except LOCONET_SLOT_FAST_CLOCK and LOCONET_SLOT_PROGRAMMER. */
    uint8_t slot;
    LocoNetSlotStatus status;
    /** @brief 0 to LOCONET_LOCO_ADDRESS_MAX. ADR2 of 0 means a short address. */
    uint16_t address;
    /** @brief LOCONET_SPEED_STOP, LOCONET_SPEED_EMERGENCY_STOP, or 2 to LOCONET_SPEED_MAX. */
    uint8_t speed;
    LocoNetDirection direction;
    /** @brief F0 to F8, as LOCONET_FUNCTION() bits. */
    uint32_t functions;
    LocoNetTrackStatus track;
    LocoNetSlotStatus2 status2;
    /** @brief The device using the slot, 0 to LOCONET_THROTTLE_ID_MAX. 0 means none. */
    uint16_t throttle_id;
} LocoNetMessageSlotData;

/**
 * @brief Encode OPC_SL_RD_DATA.
 * @param in  The slot data.
 * @param out Receives the message.
 * @return false when a value is out of range or the slot has its own layout.
 */
bool loconet_message_slot_data_read_encode(const LocoNetMessageSlotData *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_SL_RD_DATA.
 * @param in  The message.
 * @param out Receives the slot data.
 * @return false when the message isn't OPC_SL_RD_DATA, its slot has its own layout, or its
 *         decoder type is reserved.
 */
bool loconet_message_slot_data_read_decode(const LocoNetMessageRaw *in, LocoNetMessageSlotData *out);

/**
 * @brief Encode OPC_WR_SL_DATA.
 * @param in  The slot data.
 * @param out Receives the message.
 * @return false when a value is out of range or the slot has its own layout.
 */
bool loconet_message_slot_data_write_encode(const LocoNetMessageSlotData *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_WR_SL_DATA.
 * @param in  The message.
 * @param out Receives the slot data.
 * @return false when the message isn't OPC_WR_SL_DATA, its slot has its own layout, or its
 *         decoder type is reserved.
 */
bool loconet_message_slot_data_write_decode(const LocoNetMessageRaw *in, LocoNetMessageSlotData *out);

/** @brief Sends a DCC packet to the track at once: OPC_IMM_PACKET. */
typedef struct LocoNetMessageImmediatePacket {
    /** @brief The DCC packet's bytes, IM1 first. Only the first @ref size are used. */
    uint8_t packet[LOCONET_IMM_PACKET_MAX_BYTES];
    /** @brief 1 to LOCONET_IMM_PACKET_MAX_BYTES. */
    uint8_t size;
    /** @brief The repeat count, 0 to LOCONET_IMM_PACKET_MAX_REPEAT. */
    uint8_t repeat;
} LocoNetMessageImmediatePacket;

/**
 * @brief Encode OPC_IMM_PACKET. Bit 7 of each DCC byte moves into DHI, and DHI's D5 is set.
 * @param in  The packet.
 * @param out Receives the message.
 * @return false when the size or repeat count is out of range.
 */
bool loconet_message_immediate_packet_encode(const LocoNetMessageImmediatePacket *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_IMM_PACKET.
 * @param in  The message.
 * @param out Receives the packet.
 * @return false when the message isn't OPC_IMM_PACKET or its byte count is out of range.
 */
bool loconet_message_immediate_packet_decode(const LocoNetMessageRaw *in, LocoNetMessageImmediatePacket *out);

/** @brief Sets the function bits of a consist's uplinked slot: OPC_CONSIST_FUNC. */
typedef struct LocoNetMessageConsistFunctions {
    /** @brief The slot, in uplinked slot space. */
    uint8_t slot;
    /** @brief F0 to F4, as LOCONET_FUNCTION() bits. */
    uint32_t functions;
} LocoNetMessageConsistFunctions;

/**
 * @brief Encode OPC_CONSIST_FUNC.
 * @param in  The functions.
 * @param out Receives the message.
 * @return false when the slot is over 127 or a function above F4 is set.
 */
bool loconet_message_consist_functions_encode(const LocoNetMessageConsistFunctions *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_CONSIST_FUNC.
 * @param in  The message.
 * @param out Receives the functions.
 * @return false when the message isn't OPC_CONSIST_FUNC.
 */
bool loconet_message_consist_functions_decode(const LocoNetMessageRaw *in, LocoNetMessageConsistFunctions *out);

/** @brief PCMD D6: 1 to write, 0 to read. */
#define LOCONET_MASK_PCMD_WRITE 0x40
/** @brief PCMD D5: 1 for a byte operation, 0 for a bit operation. */
#define LOCONET_MASK_PCMD_BYTE 0x20
/** @brief PCMD D4: TY1, the high programming type bit. */
#define LOCONET_MASK_PCMD_TY1 0x10
/** @brief PCMD D3: TY0, the low programming type bit. */
#define LOCONET_MASK_PCMD_TY0 0x08
/** @brief PCMD D2: 1 for operations mode on the main line, 0 for service mode. */
#define LOCONET_MASK_PCMD_OPS 0x04
/** @brief CVH D5..D4: CV9 and CV8. */
#define LOCONET_MASK_CVH_CV9_CV8 0x30
/** @brief Shift that moves CVH's CV9 and CV8 down to bits 1..0. */
#define LOCONET_SHIFT_CVH_CV9_CV8 4
/** @brief CVH D1: bit 7 of the data. */
#define LOCONET_MASK_CVH_D7 0x02
/** @brief CVH D0: CV7. */
#define LOCONET_MASK_CVH_CV7 0x01
/** @brief PSTAT D3: the user aborted the task. */
#define LOCONET_MASK_PSTAT_ABORTED 0x08
/** @brief PSTAT D2: no read compare acknowledgement from the decoder. */
#define LOCONET_MASK_PSTAT_NO_READ_ACK 0x04
/** @brief PSTAT D1: no write acknowledgement from the decoder. */
#define LOCONET_MASK_PSTAT_NO_WRITE_ACK 0x02
/** @brief PSTAT D0: the programming track is empty: no decoder detected. */
#define LOCONET_MASK_PSTAT_NO_DECODER 0x01
/** @brief The lowest CV number: the specification's 10-bit CV address of 0, plus one. */
#define LOCONET_CV_MIN 1
/** @brief The highest CV number: the specification's 10-bit CV address of 1023, plus one. */
#define LOCONET_CV_MAX 1024

/** @brief A programming task's type, from PCMD's byte, ops, TY1 and TY0 bits. */
typedef enum LocoNetProgrammerMode {
    /** @brief PCMD of 0: abort the current service mode task. */
    LOCONET_PROGRAMMER_ABORT = 0,
    /** @brief Paged mode byte read or write on the service track. */
    LOCONET_PROGRAMMER_PAGED,
    /** @brief Direct mode byte read or write on the service track. */
    LOCONET_PROGRAMMER_DIRECT_BYTE,
    /** @brief Direct mode bit read or write on the service track. */
    LOCONET_PROGRAMMER_DIRECT_BIT,
    /** @brief Physical register byte read or write on the service track. */
    LOCONET_PROGRAMMER_PHYSICAL_REGISTER,
    /** @brief Operations mode byte program on the main line, no feedback. */
    LOCONET_PROGRAMMER_OPS_BYTE,
    /** @brief Operations mode byte program on the main line, with feedback. */
    LOCONET_PROGRAMMER_OPS_BYTE_FEEDBACK,
    /** @brief Operations mode bit program on the main line, no feedback. */
    LOCONET_PROGRAMMER_OPS_BIT,
    /** @brief Operations mode bit program on the main line, with feedback. */
    LOCONET_PROGRAMMER_OPS_BIT_FEEDBACK,
} LocoNetProgrammerMode;

/** @brief PCMD D6: whether a programming task reads or writes. */
typedef enum LocoNetProgrammerOperation {
    LOCONET_PROGRAMMER_READ = 0,
    LOCONET_PROGRAMMER_WRITE = 1,
} LocoNetProgrammerOperation;

/** @brief How a programming task ended: the PSTAT byte. All false means it succeeded. */
typedef struct LocoNetProgrammerStatus {
    bool aborted;
    bool no_read_ack;
    bool no_write_ack;
    bool no_decoder;
} LocoNetProgrammerStatus;

/**
 * @brief A programming task: OPC_WR_SL_DATA to slot 124 starts it.
 *
 * The master answers with OPC_LONG_ACK at once, and with a LocoNetMessageProgrammerReply when
 * the task ends.
 */
typedef struct LocoNetMessageProgrammerTask {
    LocoNetProgrammerMode mode;
    /** @brief Read or write. Ignored for LOCONET_PROGRAMMER_ABORT, which encodes as PCMD 0. */
    LocoNetProgrammerOperation operation;
    /** @brief HOPSA and LOPSA: the loco to program in operations mode, 0 in service mode. */
    uint16_t address;
    LocoNetTrackStatus track;
    /** @brief LOCONET_CV_MIN to LOCONET_CV_MAX: the specification's 10-bit CV address, plus one. */
    uint16_t cv;
    /** @brief The byte to write, or to compare when reading. */
    uint8_t data;
} LocoNetMessageProgrammerTask;

/** @brief The end of a programming task: OPC_SL_RD_DATA from slot 124. */
typedef struct LocoNetMessageProgrammerReply {
    /** @brief The task, echoed. When a read succeeds, data holds the value read. */
    LocoNetMessageProgrammerTask task;
    LocoNetProgrammerStatus status;
} LocoNetMessageProgrammerReply;

/**
 * @brief Encode a programming task: OPC_WR_SL_DATA to slot 124.
 * @param in  The task.
 * @param out Receives the message.
 * @return false when a value is out of range.
 */
bool loconet_message_programmer_task_encode(const LocoNetMessageProgrammerTask *in, LocoNetMessageRaw *out);

/**
 * @brief Decode a programming task.
 * @param in  The message.
 * @param out Receives the task.
 * @return false when the message isn't OPC_WR_SL_DATA to slot 124 or its PCMD is undefined.
 */
bool loconet_message_programmer_task_decode(const LocoNetMessageRaw *in, LocoNetMessageProgrammerTask *out);

/**
 * @brief Encode a programming task's reply: OPC_SL_RD_DATA from slot 124.
 * @param in  The reply.
 * @param out Receives the message.
 * @return false when a value is out of range.
 */
bool loconet_message_programmer_reply_encode(const LocoNetMessageProgrammerReply *in, LocoNetMessageRaw *out);

/**
 * @brief Decode a programming task's reply.
 * @param in  The message.
 * @param out Receives the reply.
 * @return false when the message isn't OPC_SL_RD_DATA from slot 124 or its PCMD is undefined.
 */
bool loconet_message_programmer_reply_decode(const LocoNetMessageRaw *in, LocoNetMessageProgrammerReply *out);

/** @brief CLK_CNTRL D6: 1 when the clock information is valid. */
#define LOCONET_MASK_CLK_CNTRL_VALID 0x40
/** @brief The highest fast clock rate: 127 to 1. */
#define LOCONET_FAST_CLOCK_RATE_MAX 127
/** @brief Minutes in a fast clock hour. */
#define LOCONET_FAST_CLOCK_MINUTES 60
/** @brief Hours in a fast clock day. */
#define LOCONET_FAST_CLOCK_HOURS 24
/** @brief The highest fast clock day count. */
#define LOCONET_FAST_CLOCK_DAYS_MAX 127
/** @brief The highest sub-minute counter value: 7 bits each in FRAC_MINSL and FRAC_MINSH. */
#define LOCONET_FAST_CLOCK_FRACTION_MAX 16383

/**
 * @brief The system fast clock, held in slot 123.
 *
 * The specification gives the minutes byte as minutes "subtracted from 256", modulo 60, and the
 * hours byte the same way with 24. A 7-bit byte can't hold that, so the library uses the reading
 * command stations send: the byte counts up from (256 - 60) & 0x7F, so 0x44 is minute 0 and 0x7F
 * is minute 59. Hours count up from (256 - 24) & 0x7F, so 0x68 is hour 0.
 */
typedef struct LocoNetMessageFastClock {
    /** @brief 0 freezes the clock, 1 is real time, 10 is ten times faster, up to 127. */
    uint8_t rate;
    /** @brief FRAC_MINSL and FRAC_MINSH, a sub-minute counter. The specification says it isn't for external use. */
    uint16_t fraction;
    /** @brief 0 to 59. */
    uint8_t minutes;
    /** @brief 0 to 23. */
    uint8_t hours;
    /** @brief How many times the clock has passed midnight, 0 to 127. */
    uint8_t days;
    LocoNetTrackStatus track;
    /** @brief CLK_CNTRL D6: the clock information is valid. When false, ignore the reply. */
    bool valid;
    /** @brief The device that last set the clock, 0 to LOCONET_THROTTLE_ID_MAX. 0 means none has. */
    uint16_t id;
} LocoNetMessageFastClock;

/**
 * @brief Encode the fast clock as OPC_SL_RD_DATA from slot 123.
 * @param in  The clock.
 * @param out Receives the message.
 * @return false when a value is out of range.
 */
bool loconet_message_fast_clock_read_encode(const LocoNetMessageFastClock *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_SL_RD_DATA from slot 123.
 * @param in  The message.
 * @param out Receives the clock.
 * @return false when the message isn't OPC_SL_RD_DATA from slot 123.
 */
bool loconet_message_fast_clock_read_decode(const LocoNetMessageRaw *in, LocoNetMessageFastClock *out);

/**
 * @brief Encode a fast clock setting: OPC_WR_SL_DATA to slot 123.
 * @param in  The clock.
 * @param out Receives the message.
 * @return false when a value is out of range.
 */
bool loconet_message_fast_clock_write_encode(const LocoNetMessageFastClock *in, LocoNetMessageRaw *out);

/**
 * @brief Decode OPC_WR_SL_DATA to slot 123.
 * @param in  The message.
 * @param out Receives the clock.
 * @return false when the message isn't OPC_WR_SL_DATA to slot 123.
 */
bool loconet_message_fast_clock_write_decode(const LocoNetMessageRaw *in, LocoNetMessageFastClock *out);

/**
 * @brief Compares bytes read from the bus against the packet being transmitted.
 *
 * Zero-initialised means not transmitting. Fields are private.
 */
typedef struct LocoNetEcho {
    LocoNetMessageRaw expected;
    uint8_t matched;
} LocoNetEcho;

/** @brief The outcome of checking one byte against the expected echo. */
typedef enum LocoNetEchoResult {
    /** @brief No echo is expected. */
    LOCONET_ECHO_IDLE = 0,
    /** @brief The byte matched and more are expected. */
    LOCONET_ECHO_MATCH,
    /** @brief The byte matched and the whole packet has come back. */
    LOCONET_ECHO_COMPLETE,
    /** @brief The byte differs from the one sent: another device transmitted at the same time. */
    LOCONET_ECHO_COLLISION,
} LocoNetEchoResult;

/**
 * @brief Start expecting the echo of a packet. Call just before writing it to the bus.
 * @param echo    The echo check.
 * @param message The packet about to be written.
 */
void loconet_echo_expect(LocoNetEcho *echo, const LocoNetMessageRaw *message);

/**
 * @brief Check one byte read from the bus. The byte isn't consumed: pass it to the framer too.
 * @param echo The echo check.
 * @param byte The byte read from the bus.
 * @return LOCONET_ECHO_IDLE when no echo is expected, LOCONET_ECHO_MATCH when the byte matched and
 *         more are expected, LOCONET_ECHO_COMPLETE when the whole packet matched, or
 *         LOCONET_ECHO_COLLISION on a mismatch. After COMPLETE or COLLISION the check is idle again.
 */
LocoNetEchoResult loconet_echo_check(LocoNetEcho *echo, uint8_t byte);

/**
 * @brief Stop expecting an echo, for example after a timeout.
 * @param echo The echo check.
 */
void loconet_echo_cancel(LocoNetEcho *echo);

/** @brief One bit time, in microseconds: 16.66 kbaud. */
#define LOCONET_BIT_US 60
/** @brief Bits in one byte on the wire: start, 8 data and stop. */
#define LOCONET_BYTE_BITS 10
/** @brief Carrier detect backoff: the line must be at mark this long after the last space. */
#define LOCONET_CD_BACKOFF_BITS 20
/** @brief The delay every device except the master adds after the carrier detect backoff. */
#define LOCONET_MASTER_DELAY_BITS 6
/** @brief The priority delay on the first attempt to send a packet. */
#define LOCONET_PRIORITY_BITS 20
/** @brief The length of the BREAK a transmitter sends after a collision. */
#define LOCONET_BREAK_BITS 15
/** @brief The fewest transmit attempts before a packet may fail. */
#define LOCONET_TRANSMIT_ATTEMPTS 25
/** @brief The shortest time each transmit attempt tries to get the bus. */
#define LOCONET_ATTEMPT_US 15000
/** @brief A line held at space longer than this means the device is disconnected. */
#define LOCONET_DISCONNECT_US 100000
/** @brief The wait after start-up or a disconnect before transmitting. */
#define LOCONET_STARTUP_US 250000

/** @brief What happened to a packet put on the wire. */
typedef enum LocoNetTransmitResult {
    /** @brief It went out on the bus and its echo matched. */
    LOCONET_TRANSMIT_OK = 0,
    /** @brief The bus stayed busy or kept colliding for every attempt. */
    LOCONET_TRANSMIT_BUS_BUSY,
    /** @brief Nothing, or only part of the packet, came back. Is the bus connected and powered? */
    LOCONET_TRANSMIT_NO_ECHO,
    /** @brief The line was held at space for over 100 ms. */
    LOCONET_TRANSMIT_DISCONNECTED,
    /** @brief The packet was dropped before it went out. */
    LOCONET_TRANSMIT_CANCELLED,
} LocoNetTransmitResult;

/**
 * @brief The hooks a board provides to the core.
 *
 * Every hook gets @ref LocoNetPort::ctx as its first argument.
 */
typedef struct LocoNetPort {
    /** @brief Passed to every hook. */
    void *ctx;
    /** @brief The time in microseconds from a clock that never goes backwards. */
    int64_t (*now_us)(void *ctx);
    /**
     * @brief Write bytes to the bus at once. The core writes a packet one byte at a time, each after the previous
     *        byte's echo matched, so a collision leaves nothing queued in the UART.
     */
    void (*write)(void *ctx, const uint8_t *data, uint8_t size);
    /** @brief Hold the line at space for @p duration_us. */
    void (*send_break)(void *ctx, uint32_t duration_us);
    /** @brief Call the core's wake event at or after @p at_us. Replaces any wake already set. */
    void (*wake_at)(void *ctx, int64_t at_us);
    /** @brief Whether the line is at space (low) right now. */
    bool (*line_space)(void *ctx);
    /** @brief Take the lock that guards the send queue. May be NULL on single-threaded targets. */
    void (*lock)(void *ctx);
    /** @brief Release the lock that guards the send queue. May be NULL on single-threaded targets. */
    void (*unlock)(void *ctx);
} LocoNetPort;

/** @brief Where a bus is in sending a packet. */
typedef enum LocoNetBusPhase {
    /** @brief Waiting out the start-up backoff. */
    LOCONET_BUS_STARTUP = 0,
    /** @brief No packet to send. */
    LOCONET_BUS_IDLE,
    /** @brief Waiting for the line to be free long enough to seize it. */
    LOCONET_BUS_WAITING,
    /** @brief The packet is written; checking its echo. */
    LOCONET_BUS_TRANSMITTING,
    /** @brief Sending a BREAK after a collision. */
    LOCONET_BUS_BREAKING,
} LocoNetBusPhase;

/**
 * @brief Bus access for one packet at a time, following LocoNet Personal Use Edition 1.0, pages 3
 *        to 5.
 *
 * Start it with loconet_bus_start(). Fields are private.
 */
typedef struct LocoNetBus {
    const LocoNetPort *port;
    LocoNetBusPhase phase;
    LocoNetEcho echo;
    LocoNetMessageRaw packet;
    bool holding;
    bool access_lost;
    bool low_seen;
    uint8_t attempts;
    uint8_t priority_bits;
    int64_t last_space_us;
    int64_t low_since_us;
    int64_t deadline_us;
    int64_t attempt_deadline_us;
    int64_t first_attempt_us;
    uint32_t collisions;
} LocoNetBus;

/**
 * @brief Start the bus: wait LOCONET_STARTUP_US before the first transmission.
 * @param bus  The bus.
 * @param port The board's hooks. It must outlive the bus.
 */
void loconet_bus_start(LocoNetBus *bus, const LocoNetPort *port);

/**
 * @brief Whether the bus holds a packet it is still trying to send.
 * @param bus The bus.
 * @return true from loconet_bus_transmit() until a result is reported.
 */
bool loconet_bus_busy(const LocoNetBus *bus);

/**
 * @brief Hand the bus a packet to send. It is sent from a later wake, never from this call.
 * @param bus     The bus.
 * @param message The packet, checksum included.
 * @return false when the bus already holds a packet.
 */
bool loconet_bus_transmit(LocoNetBus *bus, const LocoNetMessageRaw *message);

/**
 * @brief A byte arrived from the bus.
 * @param bus    The bus.
 * @param byte   The byte.
 * @param result Receives the outcome when a transmission ended.
 * @return true when a transmission ended with this byte.
 */
bool loconet_bus_byte(LocoNetBus *bus, uint8_t byte, LocoNetTransmitResult *result);

/**
 * @brief The line went to space: another device has started using it.
 * @param bus The bus.
 */
void loconet_bus_line_active(LocoNetBus *bus);

/**
 * @brief A BREAK arrived from the bus.
 * @param bus    The bus.
 * @param result Receives the outcome when a transmission ended.
 * @return true when a transmission ended with this BREAK.
 */
bool loconet_bus_break(LocoNetBus *bus, LocoNetTransmitResult *result);

/**
 * @brief The time set with the port's wake_at hook has come.
 * @param bus    The bus.
 * @param result Receives the outcome when a transmission ended.
 * @return true when a transmission ended.
 */
bool loconet_bus_wake(LocoNetBus *bus, LocoNetTransmitResult *result);

/**
 * @brief Drop the packet the bus holds, unless it is on the wire.
 * @param bus The bus.
 * @return true when a packet was dropped. Its result is LOCONET_TRANSMIT_CANCELLED.
 */
bool loconet_bus_cancel(LocoNetBus *bus);

#ifndef LOCONET_SEND_QUEUE_SIZE
/**
 * @brief How many packets loconet_send() can hold, the one on the wire included. Define it before including
 *        loconet.h to change it.
 */
#define LOCONET_SEND_QUEUE_SIZE 8
#endif

/** @brief What happened when a message was handed to loconet_send(). */
typedef enum LocoNetSendResult {
    /** @brief Accepted. on_transmitted reports what happens on the bus. */
    LOCONET_SEND_QUEUED = 0,
    /** @brief LOCONET_SEND_QUEUE_SIZE packets are already waiting. Try again later. */
    LOCONET_SEND_QUEUE_FULL,
    /** @brief The message's opcode, length, data bytes or checksum are wrong. */
    LOCONET_SEND_INVALID_MESSAGE,
    /** @brief No port is attached. */
    LOCONET_SEND_NOT_ATTACHED,
} LocoNetSendResult;

/** @brief Receives every valid message on the bus, the ones this device sent included. */
typedef void (*LocoNetMessageCallback)(void *ctx, const LocoNetMessageRaw *message);

/** @brief Receives what happened to each message given to loconet_send(). */
typedef void (*LocoNetTransmittedCallback)(void *ctx, const LocoNetMessageRaw *message, LocoNetTransmitResult result);

/** @brief The application's callbacks. Both may be NULL. */
typedef struct LocoNetConfig {
    LocoNetMessageCallback on_message;
    LocoNetTransmittedCallback on_transmitted;
    /** @brief Passed to both callbacks. */
    void *ctx;
} LocoNetConfig;

/** @brief Counters for diagnostics. */
typedef struct LocoNetStats {
    /** @brief Valid messages passed to on_message. */
    uint32_t received;
    /** @brief Messages that went out on the bus with a matching echo. */
    uint32_t sent;
    /** @brief Received packets whose checksum was wrong. */
    uint32_t bad_checksums;
    /** @brief Incomplete packets the framer discarded. */
    uint32_t dropped_packets;
    /** @brief OPC_BUSY messages, which are dropped as the specification asks. */
    uint32_t busy_messages;
    /** @brief Collisions while transmitting. */
    uint32_t collisions;
} LocoNetStats;

/**
 * @brief One LocoNet connection: framer, bus access, send queue and callbacks.
 *
 * Set it up with loconet_init(), then give it a port with loconet_port_attach(). Fields are
 * private.
 */
typedef struct LocoNet {
    LocoNetConfig config;
    const LocoNetPort *port;
    LocoNetFramer framer;
    LocoNetBus bus;
    LocoNetMessageRaw queue[LOCONET_SEND_QUEUE_SIZE];
    uint8_t queue_head;
    uint8_t queue_count;
    LocoNetStats stats;
} LocoNet;

/**
 * @brief Set up a LocoNet connection. It sends nothing until a port is attached.
 * @param loconet The connection.
 * @param config  The callbacks. Copied, so it may be a temporary.
 */
void loconet_init(LocoNet *loconet, const LocoNetConfig *config);

/**
 * @brief Queue a message for the bus. Never blocks, and is safe from any task and from both
 *        callbacks.
 * @param loconet The connection.
 * @param message The message, checksum included.
 * @return LOCONET_SEND_QUEUED when accepted; on_transmitted reports the outcome later.
 */
LocoNetSendResult loconet_send(LocoNet *loconet, const LocoNetMessageRaw *message);

/**
 * @brief A copy of the diagnostic counters.
 * @param loconet The connection.
 * @return The counters.
 */
LocoNetStats loconet_stats(const LocoNet *loconet);

/**
 * @brief A name for a send result, for logs.
 * @param result The result.
 * @return The name without its LOCONET_SEND_ prefix, or "UNKNOWN".
 */
const char *loconet_send_result_name(LocoNetSendResult result);

/**
 * @brief A name for a transmit result, for logs.
 * @param result The result.
 * @return The name without its LOCONET_TRANSMIT_ prefix, or "UNKNOWN".
 */
const char *loconet_transmit_result_name(LocoNetTransmitResult result);

/**
 * @brief Attach a board's port and start the bus. Call on the task that reports port events.
 * @param loconet The connection.
 * @param port    The hooks. It must outlive the attachment. now_us and wake_at must be safe to call
 *                from any task, because loconet_send() calls them.
 */
void loconet_port_attach(LocoNet *loconet, const LocoNetPort *port);

/**
 * @brief Detach the port. Every queued message ends with LOCONET_TRANSMIT_CANCELLED.
 * @param loconet The connection.
 */
void loconet_port_detach(LocoNet *loconet);

/**
 * @brief Port event: a byte arrived from the bus.
 * @param loconet The connection.
 * @param byte    The byte.
 */
void loconet_port_byte(LocoNet *loconet, uint8_t byte);

/**
 * @brief Port event: the line went to space.
 * @param loconet The connection.
 */
void loconet_port_line_active(LocoNet *loconet);

/**
 * @brief Port event: a BREAK, or a UART error that broke a byte, arrived from the bus.
 * @param loconet The connection.
 */
void loconet_port_break(LocoNet *loconet);

/**
 * @brief Port event: the time set with wake_at has come.
 * @param loconet The connection.
 */
void loconet_port_wake(LocoNet *loconet);

#ifdef __cplusplus
}
#endif

#endif
