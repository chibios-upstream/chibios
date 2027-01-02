/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Synchronous crypto provider for one controller. All calls are made by
 * its owner. No OS, radio, passkey, identity store or service dependencies.
 */

/**
 * @file    ble_crypto.h
 * @brief   AES provider and authenticated data PDU interface.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#ifndef BLE_CRYPTO_H
#define BLE_CRYPTO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BLE_CCM_MIC_SIZE    4U
#define BLE_CCM_PAYLOAD_MAX 27U
#define BLE_CCM_LIMIT       (UINT64_C(1) << 39)

typedef struct {
  void *arg;
  /* MSB-first AES block encryption. Input and output may alias. */
  bool (*encrypt)(void *arg, const uint8_t *key, const uint8_t *in, uint8_t *out);
  bool (*random)(void *arg, uint8_t *out, size_t n);
} ble_crypto_t;

/**
 * @brief   Seals or authenticates one nonempty link layer payload.
 * @note    Default-length LE data PDU, excluding the two-byte link header.
 *          Length excludes the MIC. Capacity includes the MIC. Empty polls
 *          bypass CCM. On success, seal appends the MIC and open releases the
 *          plaintext. Failure leaves the caller's entire buffer unchanged.
 *
 * @param[in] crypto       AES provider
 * @param[in] key          session key
 * @param[in] iv           connection initialization vector
 * @param[in] counter      39-bit packet counter for the selected direction
 * @param[in] from_central true for central to peripheral data
 * @param[in] header       first link header byte
 * @param[in,out] data     payload and four-byte authentication field
 * @param[in] length       payload size excluding the MIC
 * @param[in] capacity     buffer size including space for the MIC
 * @param[in] decrypt      true to open, false to seal
 * @return                 True on success, false for invalid bounds or
 *                         authentication failure.
 *
 * @api
 */
bool bleCryptoCcm(const ble_crypto_t *crypto, const uint8_t key[16],
                  const uint8_t iv[8], uint64_t counter, bool from_central,
                  uint8_t header, uint8_t *data, size_t length, size_t capacity,
                  bool decrypt);

#endif

/** @} */
