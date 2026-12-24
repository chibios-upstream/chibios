/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */

/**
 * @file    ble_peripheral_xhal.h
 * @brief   Peripheral owner loop and packet scheduling.
 *
 * @addtogroup HAL_BLE_BINDINGS
 * @{
 */

#ifndef BLE_PERIPHERAL_XHAL_H
#define BLE_PERIPHERAL_XHAL_H

#include "ble_radio_api.h"
#include "ble_controller.h"
#include "ble_gap.h"

/**
 * @brief   Identity, policy and callbacks for a single peripheral owner.
 * @details Keep the configuration and its referenced objects alive until
 *          blePeripheralRun() returns. Hooks run on the owner thread.
 *          Copy any received bytes needed after the hook returns.
 */
typedef struct {
  /** @brief Advertising data and preferred connection interval. */
  const ble_gap_config_t *gap;
  /** @brief Controller and application operations. */
  const ble_controller_ops_t *ops;
  /** @brief Static random local address in air order. */
  uint8_t address[6];
  /** @brief Optional admission check before accepting a peer. */
  bool (*allow)(unsigned type, const uint8_t *address);
  /** @brief Initializes the accepted peer before its first event. */
  void (*connected)(void *arg, unsigned type, const uint8_t *address);
  /** @brief Returns false to end this connection. */
  bool (*poll)(void *arg);
  /** @brief Observes each radio completion before dispatch. */
  void (*inspect)(void *arg, uint8_t channel, const radio_result_t *r);
  /** @brief Releases peer resources before the controller resets. */
  void (*disconnected)(void *arg);
} ble_peripheral_config_t;

/**
 * @brief   Advertises, accepts one peer and processes its connection events.
 * @note    The application supplies a started, exclusively owned radio. All
 *          callbacks are synchronous on the owner thread and must be bounded.
 *          Normal disconnects restart advertising. Radio errors return to
 *          caller.
 *
 * @param[in] rp           started packet radio locked by this thread
 * @param[in,out] c        controller storage for the lifetime of the loop
 * @param[in] cfg          stable profile configuration and operations
 * @param[in] arg          opaque application context passed to callbacks
 * @return                 Configuration or radio error if the owner must stop.
 *
 * @api
 */
msg_t blePeripheralRun(RadioDriver *rp, ble_controller_t *c,
                       const ble_peripheral_config_t *cfg, void *arg);

/**
 * @brief   Builds one advertising and scan response transaction.
 *
 * @param[in] cfg          profile and advertiser identity
 * @param[out] packets     storage retained until radio submission
 * @param[in] channel      advertising channel index from 37 through 39
 * @return                 Plan borrowing the packet buffers, with zero TX size
 *                         on failure.
 *
 * @api
 */
radio_plan_t blePeripheralAdvertise(const ble_peripheral_config_t *cfg,
                                     ble_gap_packets_t *packets, uint8_t channel);

/**
 * @brief   Checks a received connection request and initializes the controller.
 * @details The connected callback runs only after timing, address and peer
 *          checks.
 *
 * @param[in,out] c        controller to initialize
 * @param[in] cfg          advertising and peer admission settings
 * @param[in] arg          application callback context
 * @param[in] r            completed advertising transaction
 * @return                 True if this request started a connection.
 *
 * @api
 */
bool blePeripheralConnect(ble_controller_t *c, const ble_peripheral_config_t *cfg,
                          void *arg, const radio_result_t *r);

/**
 * @brief   Prepares both reply candidates for a scheduled receive window.
 *
 * @param[in,out] c        active controller
 * @param[in] arg          application callback context
 * @param[out] p           plan borrowing prepared controller slots
 * @return                 False if the connection must end.
 *
 * @api
 */
bool blePeripheralNext(ble_controller_t *c, void *arg, radio_plan_t *p);

/**
 * @brief   Completes one scheduled event before another radio submission.
 *
 * @param[in,out] c        active controller
 * @param[in] arg          application callback context
 * @param[in] r            outcome with its borrowed DMA data still valid
 * @param[in] arm_at       scheduled receive start in hardware counter ticks
 * @return                 A negative value on termination, otherwise the
 *                         channel result.
 *
 * @api
 */
int blePeripheralReceive(ble_controller_t *c, void *arg, const radio_result_t *r,
                         uint32_t arm_at);

#endif

/** @} */
