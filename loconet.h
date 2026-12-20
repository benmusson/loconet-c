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

#ifdef __cplusplus
}
#endif

#endif
