/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Single-owner peripheral. No radio driver, scheduler or profile headers.
 */

/**
 * @file    ble_controller.h
 * @brief   Single-connection peripheral controller.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#ifndef BLE_CONTROLLER_H
#define BLE_CONTROLLER_H

#include "ble_ll_crypto.h"
#include "ble_channels.h"
#include "ble_gatt.h"

/**
 * @brief   Channel delivery and application callbacks for one link.
 * @details The controller owns retransmissions. A transmit callback
 *          supplies new traffic only. Its token is acknowledged once
 *          or abandoned when the session ends.
 */
typedef struct {
  ble_channel_ops_t receive;
  /* Pull once per new ATT slot. Return zero for an empty poll. */
  size_t (*transmit)(void *arg, uint8_t out[BLE_ATT_MTU], uint16_t *token);
  /* A nonzero application token is returned once, on peer acknowledgment.
     Disconnect abandons pending tokens. Do not reuse a retained slot. */
  void (*acknowledged)(void *arg, uint16_t token);
  /* All three security hooks are required for an encrypted endpoint.
     The key is borrowed only during LL_ENC_REQ processing. */
  const ble_crypto_t *crypto;
  const uint8_t *(*key)(void *arg);
  bool (*encrypted)(void *arg);
  /* Optional duration measurement around a full protected PDU. */
  void (*measure)(void *arg, bool begin);
} ble_controller_ops_t;

/**
 * @brief   Link, security and fixed-channel state owned by one caller.
 * @note    Do not share this object concurrently between threads or links.
 */
typedef struct {
  ble_ll_link_t ll;
  ble_ll_connection_t conn;
  ble_ll_crypto_t security;
  ble_channels_t channels;
  const ble_controller_ops_t *ops;
  uint32_t ticks_us;
  uint16_t tokens[2];
} ble_controller_t;

/**
 * @brief   Clears the connection and discards pending application tokens.
 * @note    The operations table and provider must outlive the link. Each
 *          operation passes its own callback context. Reset after any terminal
 *          error, before reusing the controller or releasing its storage.
 *
 * @param[in,out] c        controller to clear
 *
 * @api
 */
void bleControllerReset(ble_controller_t *c);

/**
 * @brief   Initializes a peripheral from a checked connection request.
 *
 * @param[in,out] c        controller storage
 * @param[in] ops          callbacks and optional cryptographic provider
 * @param[in] frame        connection request including its two-byte header
 * @param[in] size         frame length in bytes
 * @param[in] local        six-byte local address in air order
 * @param[in] rx_end       request end timestamp in hardware ticks
 * @param[in] ticks_us     hardware counter ticks per microsecond
 * @return                 True if the request is valid and the controller is
 *                         ready.
 *
 * @api
 */
bool bleControllerConnect(ble_controller_t *c, const ble_controller_ops_t *ops,
                          const uint8_t *frame, size_t size, const uint8_t local[6],
                          uint32_t rx_end, uint32_t ticks_us);

/**
 * @brief   Checks supervision timeout and terminal errors.
 *
 * @param[in] c            connection state
 * @param[in] now          current free-running timestamp
 * @return                 True if the owner should leave the event loop.
 *
 * @api
 */
bool bleControllerExpired(const ble_controller_t *c, uint32_t now);

/**
 * @brief   Computes the receive window and stages a candidate response.
 *
 * @param[in,out] c        connection and sequence state
 * @param[in] arg          application callback context
 * @param[out] window      absolute scheduling bounds and selected channel
 * @return                 True if the radio plan can be built.
 *
 * @api
 */
bool bleControllerNext(ble_controller_t *c, void *arg, ble_ll_window_t *window);

/**
 * @brief   Processes one completion before advancing to the next event.
 * @note    Once per event, including misses. A negative result terminates the
 *          connection. Positive results belong to the caller's receive
 *          callback.
 *
 * @param[in,out] c        connection and security state
 * @param[in] arg          application callback context
 * @param[in] r            radio outcome including a borrowed frame if available
 * @return                 Channel result or a negative value for a terminal
 *                         error.
 *
 * @api
 */
int bleControllerReceive(ble_controller_t *c, void *arg, const ble_ll_result_t *r);

#endif

/** @} */
