/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Demo-local XHAL packet radio. Single owner, one outstanding operation.
 */

/**
 * @file    radio.h
 * @brief   Single-owner timed packet radio.
 *
 * @addtogroup HAL_BLE_RADIO
 * @{
 */

#ifndef DEMO_RADIO_H
#define DEMO_RADIO_H

#include "ch.h"
#include "hal.h"

#if defined(DEMO_CH572)
/* Legacy advertising and encrypted 27-byte data PDUs fit in 37 bytes.*/
#define RADIO_MAX_PAYLOAD  37U
#else
#define RADIO_MAX_PAYLOAD  251U
#endif
#define RADIO_MAX_REPLY    37U

#include "ble_radio_api.h"
#include "radio_lld.h"

/**
 * @brief   XHAL callback driver with one waiter and one DMA transaction.
 * @details A completed ticket stays pending until collected, even when
 *          the base driver state is already READY.
 */
struct RadioDriver {
  hal_cb_driver_c base;
  thread_reference_t waiter;
  bool pending;
  radio_result_t result;
  radio_lld_state_t hw;
};

extern RadioDriver RADIOD1;

/**
 * @brief   Initializes the single driver object before the first drvStart().
 * @note    Call once after chSysInit. Serialize lifecycle and submissions with
 *          drvLock/Unlock. The only cross-thread operation is ticket
 *          cancellation. Wait timeout does not abort or release the operation.
 *
 * @api
 */
void radioInit(void);

#endif

/** @} */
