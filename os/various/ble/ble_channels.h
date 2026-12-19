/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */

/**
 * @file    ble_channels.h
 * @brief   Fixed channel dispatch and bounded transmit queue.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#ifndef BLE_CHANNELS_H
#define BLE_CHANNELS_H

#include <stdbool.h>
#include "ble_l2cap.h"

#define BLE_CHANNEL_DEPTH 6U
#define BLE_CHANNEL_FRAME 29U

/* One zeroed instance per connection. Ownership is serialized. A complete
   SDU is consumed synchronously by its handler. A missing SMP handler
   means pairing is disabled. The return value is forwarded to the caller. */
typedef int (*ble_channel_handler_t)(void *arg, const uint8_t *data, size_t size);
typedef struct {
  ble_channel_handler_t att;
  ble_channel_handler_t smp;
} ble_channel_ops_t;

typedef struct {
  ble_l2cap_rx_t rx;
  uint8_t frames[BLE_CHANNEL_DEPTH][BLE_CHANNEL_FRAME];
  uint8_t head, count;
} ble_channels_t;

/**
 * @brief   Reassembles and dispatches incoming ATT, signaling or SMP data.
 *
 * @param[in,out] channels per-connection channel state
 * @param[in] ops          receive callbacks
 * @param[in] arg          handler context
 * @param[in] llid         link layer fragment identifier
 * @param[in] p            fragment payload
 * @param[in] n            fragment size in bytes
 * @return                 Handler result or a negative value on failure.
 *
 * @api
 */
int bleChannelsReceive(ble_channels_t *channels, const ble_channel_ops_t *ops,
                       void *arg, unsigned llid, const uint8_t *p, size_t n);

/**
 * @brief   Queues a complete message as link layer fragments.
 * @note    Commit all fragments or none. Take transfers a single unencrypted
 *          fragment including LLID and length to a controller-owned reply slot.
 *
 * @param[in,out] channels channel transmit queue
 * @param[in] cid          destination channel identifier
 * @param[in] p            message bytes
 * @param[in] n            message size
 * @return                 False if invalid or if the entire message cannot fit.
 *
 * @api
 */
bool bleChannelsSend(ble_channels_t *channels, uint16_t cid,
                      const uint8_t *p, size_t n);

/**
 * @brief   Takes the oldest queued link layer frame.
 *
 * @param[in,out] channels channel transmit queue
 * @param[out] out         frame with two-byte header
 * @return                 False when the queue is empty.
 *
 * @api
 */
bool bleChannelsTake(ble_channels_t *channels, uint8_t out[BLE_CHANNEL_FRAME]);

#endif

/** @} */
