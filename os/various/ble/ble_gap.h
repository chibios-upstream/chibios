/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */

/**
 * @file    ble_gap.h
 * @brief   Advertising data and peer matching.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#ifndef BLE_GAP_H
#define BLE_GAP_H

#include "ble_gatt.h"

typedef struct {
  const char *name;
  uint16_t appearance;
  ble_uuid_t advertised;
  uint16_t minimum, maximum;  /* Preferred interval, 1.25 ms units. */
  uint16_t secondary; /* Optional second 16-bit service, with Appearance. */
} ble_gap_config_t;

typedef struct {
  uint8_t adv[39], scan[39];
} ble_gap_packets_t;

/* Static GAP service using the very same name as advertising. The config
   and the compound literals must outlive the GATT database. */
#define BLE_GAP_SERVICE(cfg)                                                \
  {BLE_UUID16(0x1800), (const ble_gatt_characteristic_t[]) {               \
    {BLE_UUID16(0x2A00), BLE_GATT_READ, 0, false, bleGapName, NULL, cfg, NULL, NULL},  \
    {BLE_UUID16(0x2A01), BLE_GATT_READ, 0, false, bleGapAppearance, NULL, cfg, NULL, NULL} \
  }, 2}

/**
 * @brief   Reads the GAP Device Name attribute.
 *
 * @param[in] arg          pointer to a GAP configuration
 * @param[out] out         attribute value buffer
 * @param[out] size        number of bytes returned
 * @return                 ATT status code.
 *
 * @api
 */
uint8_t bleGapName(const void *arg, uint8_t *out, size_t *size);

/**
 * @brief   Reads the two-byte GAP Appearance attribute.
 *
 * @param[in] arg          pointer to a GAP configuration
 * @param[out] out         little-endian appearance
 * @param[out] size        number of bytes returned
 * @return                 ATT status code.
 *
 * @api
 */
uint8_t bleGapAppearance(const void *arg, uint8_t *out, size_t *size);

/**
 * @brief   Encodes a legacy advertisement and scan response.
 * @note    Legacy connectable/scannable peripheral with a random address.
 *          Buffers include the two-byte link header, excluding CRC.
 * @details The complete name stays in the scan response when space is limited.
 *
 * @param[in] cfg          profile advertising fields
 * @param[in] address      six-byte local address in air order
 * @param[out] packets     caller-owned packet buffers
 * @return                 True if both PDUs fit.
 *
 * @api
 */
bool bleGapBuild(const ble_gap_config_t *cfg, const uint8_t address[6],
                 ble_gap_packets_t *packets);
typedef void (*ble_gap_aes_t)(const uint8_t *, const uint8_t *, uint8_t *);

/**
 * @brief   Matches a direct identity or resolves a private peer address.
 * @note    A null identity permits initial pairing. A saved identity contains
 *          the address type followed by six address bytes in wire order.
 *
 * @param[in] type         public or random address type
 * @param[in] address      observed peer address
 * @param[in] identity     saved type and six address bytes, or NULL before
 *                         bonding
 * @param[in] irk          peer identity resolving key
 * @param[in] aes          AES block encryption callback
 * @return                 True if admitted by the identity policy.
 *
 * @api
 */
bool bleGapPeer(unsigned type, const uint8_t address[6], const uint8_t identity[7],
                const uint8_t irk[16], ble_gap_aes_t aes);

#endif

/** @} */
