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
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Major version of the library. */
#define LOCONET_VERSION_MAJOR 0
/** @brief Minor version of the library. */
#define LOCONET_VERSION_MINOR 1
/** @brief Patch version of the library. */
#define LOCONET_VERSION_PATCH 0
/** @brief Version of the library as a "major.minor.patch" string. */
#define LOCONET_VERSION "0.1.0"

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
    /** @brief Same byte as LOCONET_OPC_ALM_READ; the bytes after the opcode tell them apart. Not in the specification. */
    LOCONET_OPC_EXP_RD_SL_DATA = LOCONET_OPC_ALM_READ,
    LOCONET_OPC_SL_RD_DATA = 0xE7,
    LOCONET_OPC_IMM_PACKET = 0xED,
    /** @brief Not in the LocoNet Personal Use Edition 1.0 specification. */
    LOCONET_OPC_IMM_PACKET_2 = 0xEE,
    /** @brief Same byte as LOCONET_OPC_IMM_PACKET_2; the bytes after the opcode tell them apart. Not in the specification. */
    LOCONET_OPC_ALM_WRITE = LOCONET_OPC_IMM_PACKET_2,
    /** @brief Same byte as LOCONET_OPC_IMM_PACKET_2; the bytes after the opcode tell them apart. Not in the specification. */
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

#ifdef __cplusplus
}
#endif

#endif
