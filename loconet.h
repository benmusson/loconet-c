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

#ifdef __cplusplus
}
#endif

#endif
