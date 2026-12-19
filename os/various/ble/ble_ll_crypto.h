/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */

/**
 * @file    ble_ll_crypto.h
 * @brief   Link encryption procedure and per-direction packet state.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#ifndef BLE_LL_CRYPTO_H
#define BLE_LL_CRYPTO_H

#include "ble_crypto.h"
#include "ble_ll.h"

#define BLE_LL_MIC_FAILURE   0x3DU
#define BLE_LL_CRYPTO_ERROR  4U

typedef enum {
  BLE_LL_CLEAR, BLE_LL_STARTING, BLE_LL_WAIT_START, BLE_LL_PROTECTED
} ble_ll_stage_t;

typedef struct {
  const ble_crypto_t *provider;
  uint64_t tx, rx;
  uint8_t key[16], iv[8];
  ble_ll_stage_t stage;
  uint8_t error;
  bool start_verified;
} ble_ll_crypto_t;

/**
 * @brief   Handles the encryption control procedure.
 * @note    Zero on disconnect. A null provider selects a clear link. The
 *          controller calls Control only for fresh, verified PDUs. Returns 1 if
 *          unhandled, 0 if consumed and -1 to terminate.
 *
 * @param[in,out] s        link encryption state
 * @param[in,out] conn     connection control queue
 * @param[in] p            checked control payload
 * @param[in] n            payload length
 * @param[in] ltk          long-term key or NULL when unavailable
 * @param[in] assembling   whether an incoming L2CAP message is incomplete
 * @return                 One when unhandled, zero when consumed or negative on
 *                         failure.
 *
 * @api
 */
int bleLlCryptoControl(ble_ll_crypto_t *s, ble_ll_connection_t *conn,
                       const uint8_t *p, size_t n, const uint8_t *ltk,
                       bool assembling);

/**
 * @brief   Applies an encryption transition after the staged reply was sent.
 *
 * @param[in,out] s        link encryption state
 * @param[in] sent         reply selected by the radio
 *
 * @api
 */
void bleLlCryptoReplied(ble_ll_crypto_t *s, const ble_ll_slot_t *sent);

/**
 * @brief   Checks whether encryption startup blocks ordinary data.
 *
 * @param[in] s            encryption state
 * @return                 True while only encryption control traffic may
 *                         proceed.
 *
 * @api
 */
bool bleLlCryptoPaused(const ble_ll_crypto_t *s);

/**
 * @brief   Protects a fresh candidate while preserving retries byte for byte.
 * @note    Protect only a newly staged slot, never a retained retransmission.
 *
 * @param[in,out] s        link encryption state and transmit counter
 * @param[in,out] slot     newly staged slot
 * @return                 True when the slot can be used for transmission.
 *
 * @api
 */
bool bleLlCryptoProtect(ble_ll_crypto_t *s, ble_ll_slot_t *slot);

/**
 * @brief   Checks an incoming protected PDU before channel delivery.
 *
 * @param[in,out] s        link encryption state and receive counter
 * @param[in] r            received frame and outcome
 * @param[in] expected     expected peer sequence bit
 * @param[out] plain       checked frame buffer
 * @return                 True if the controller can process the received data.
 *
 * @api
 */
bool bleLlCryptoOpen(ble_ll_crypto_t *s, const ble_ll_result_t *r,
                     uint8_t expected, uint8_t plain[33]);

#endif

/** @} */
