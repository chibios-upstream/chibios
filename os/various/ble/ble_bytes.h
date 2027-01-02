/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Internal byte helpers for BLE packet encoding.
 */

/**
 * @file    ble_bytes.h
 * @brief   Byte-order helpers and clearing of sensitive buffers.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#ifndef BLE_BYTES_H
#define BLE_BYTES_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/**
 * @brief   Clears the complete buffer with volatile stores.
 *
 * @param[out] data        storage to clear
 * @param[in] n            byte count
 *
 * @api
 */
static inline void bleWipe(void *data, size_t n) {
  volatile uint8_t *p = data;

  while (n--) {
    *p++ = 0U;
  }
}

/**
 * @brief   Compares all bytes without returning at the first difference.
 *
 * @param[in] a            first byte string
 * @param[in] b            second byte string
 * @param[in] n            byte count
 * @return                 True if both strings of bytes match.
 *
 * @api
 */
static inline bool bleSame(const uint8_t *a, const uint8_t *b, size_t n) {
  volatile unsigned diff = 0U;

  while (n--) {
    diff |= *a++ ^ *b++;
  }
  return diff == 0U;
}

/**
 * @brief   Copies bytes in reverse order between separate buffers.
 *
 * @param[out] out         destination
 * @param[in] in           source
 * @param[in] n            byte count
 *
 * @api
 */
static inline void bleReverse(uint8_t *out, const uint8_t *in, size_t n) {

  while (n) {
    *out++ = in[--n];
  }
}

/**
 * @brief   Reads a little-endian value without alignment assumptions.
 *
 * @param[in] p            two readable bytes
 * @return                 Decoded 16-bit value.
 *
 * @api
 */
static inline uint16_t bleGet16(const uint8_t *p) {

  return p[0] | ((uint16_t)p[1] << 8);
}

#endif

/** @} */
