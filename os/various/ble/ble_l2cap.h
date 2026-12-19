/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */

/**
 * @file    ble_l2cap.h
 * @brief   Basic L2CAP fragmentation and reassembly.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#ifndef BLE_L2CAP_H
#define BLE_L2CAP_H

#include <stdint.h>
#include <stddef.h>

/* Basic mode on the LE fixed channels, through an SMP Public Key. */
#define BLE_L2CAP_ATT       4U
#define BLE_L2CAP_SIGNAL    5U
#define BLE_L2CAP_SMP       6U
#define BLE_L2CAP_MAX       65U

typedef struct {
  uint8_t data[4U + BLE_L2CAP_MAX], have;
} ble_l2cap_rx_t;

typedef struct {
  uint16_t cid;
  const uint8_t *payload;
  size_t length;
} ble_l2cap_sdu_t;

/**
 * @brief   Appends one data fragment to the current service data unit.
 * @note    Feed each new, verified data fragment once in order. Start zeroed.
 *          Returns 1 for a complete SDU (borrowed until the next call), 0 for
 *          incomplete, -1 for invalid framing. Reset on disconnect.
 *
 * @param[in,out] rx       reassembly buffer
 * @param[in] llid         fragment identifier from the link header
 * @param[in] p            fragment bytes
 * @param[in] n            fragment length
 * @param[out] sdu         borrowed message on completion
 * @return                 One on completion, zero while incomplete or negative
 *                         on error.
 *
 * @api
 */
int bleL2capReceive(ble_l2cap_rx_t *rx, unsigned llid, const uint8_t *p,
                    size_t n, ble_l2cap_sdu_t *sdu);

/**
 * @brief   Encodes the next fragment of a basic L2CAP PDU.
 * @note    Build one fragment of a basic PDU. Offset counts PDU bytes,
 *          including the header. Start at 0 (LLID 2), advance by the return
 *          value and use LLID 1 for continuations. Zero means complete or
 *          invalid. First-fragment payload may already be at out + 4. Other
 *          inputs must not overlap out.
 *
 * @param[in] cid          channel identifier
 * @param[in] payload      service data unit
 * @param[in] length       payload length
 * @param[in] offset       position including the four-byte basic header
 * @param[out] out         fragment destination
 * @param[in] capacity     available bytes
 * @return                 Bytes written or zero on completion or failure.
 *
 * @api
 */
size_t bleL2capFragment(uint16_t cid, const uint8_t *payload, size_t length,
                        size_t offset, uint8_t *out, size_t capacity);

#endif

/** @} */
