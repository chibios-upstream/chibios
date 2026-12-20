/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */

/**
 * @file    ble_radio_xhal.h
 * @brief   Synchronous execution of one timed radio transaction.
 *
 * @addtogroup HAL_BLE_BINDINGS
 * @{
 */

#ifndef BLE_RADIO_XHAL_H
#define BLE_RADIO_XHAL_H

#include "ble_radio_api.h"

/**
 * @brief   Runs one plan and collects the winning completion.
 * @note    Owner thread only. The caller starts and owns the driver. On MSG_OK
 *          inspect result->status, including RADIO_LATE and RADIO_CANCELLED. A
 *          received frame is borrowed until the next submission or restart.
 *          guard bounds the completion wait, excluding any coarse pre-arm
 *          sleep.
 * @details A missed submission deadline yields RADIO_LATE with no active
 *          ticket. A wait timeout cancels an active ticket and collects the
 *          terminal result.
 *
 * @param[in] rp           started radio held exclusively by the caller
 * @param[in,out] plan     exchange plan, updated with the immediate deadline
 * @param[in] guard        completion guard in system ticks
 * @param[out] result      outcome and borrowed receive buffer
 * @return                 MSG_OK for a collected outcome or a driver error.
 *
 * @api
 */
msg_t bleRadioExchange(RadioDriver *rp, radio_plan_t *plan, sysinterval_t guard,
                       radio_result_t *result);

#endif

/** @} */
