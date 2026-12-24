/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */

/**
 * @file    radio_lld.h
 * @brief   CH572D and CH592F radio hardware interface.
 *
 * @addtogroup HAL_BLE_RADIO
 * @{
 */

#ifndef DEMO_RADIO_LLD_H
#define DEMO_RADIO_LLD_H

/* Included by radio.h after the portable types. */
#define RADIO_LISTEN_US 400U

/**
 * @brief   State shared by the owner and the LLE interrupt.
 * @details DMA always targets driver memory. The receive allocation
 *          includes the trailer even for a corrupt 255-byte length.
 *          TX holds the maximum accepted payload, a header and padding.
 *          @p arm_at and @p arm_by are absolute SysTick low words.
 *          @p timeout holds a relative LL25 count in half microseconds.
 *          @p phase determines how to decode LL2 on interrupt entry.
 * @see     @ref ble_hw, @ref ble_phases
 */
typedef struct {
  unsigned phase;
  uint32_t arm_at, arm_by, timeout;
  radio_match_t match;
  radio_select_t select;
  _Alignas(4) uint8_t tx[(RADIO_MAX_PAYLOAD + 5U) & ~3U];
  _Alignas(4) uint8_t reply[40];
  /* Even a length of 255 must leave room for status at length + 5. */
  _Alignas(4) uint8_t rx[264];
} radio_lld_state_t;

/**
 * @brief   Checks the chip and clock and calibrates the transceiver.
 * @details The PFIC vector stays disabled through the LL timing writes,
 *          tuning and filter sampling. Both calibration exits restore
 *          idle and clear pending interrupts.
 * @see     @ref ble_cal
 *
 * @param[in] rp           driver being started
 * @return                 HAL_RET_SUCCESS or HAL_RET_HW_FAILURE.
 *
 * @notapi
 */
msg_t radio_lld_start(RadioDriver *rp);

/**
 * @brief   Disables the LLE vector and quiesces the radio.
 *
 * @param[in] rp           driver being stopped
 *
 * @notapi
 */
void radio_lld_stop(RadioDriver *rp);

/**
 * @brief   Copies frame data and stages radio registers outside the system
 *          lock.
 *
 * @param[in] rp           idle driver owned by the calling thread
 * @param[in] plan         validated radio transaction
 *
 * @notapi
 */
void radio_lld_prepare(RadioDriver *rp, const radio_plan_t *plan);

/**
 * @brief   Arms LL24 or starts an immediate exchange under the system lock.
 * @details A scheduled success means that LL24 is counting. The handler
 *          checks the final deadline again before issuing RX. On false
 *          the caller must abort before dropping the lock.
 *
 * @param[in] rp           prepared driver
 * @param[in] plan         plan with absolute counter deadlines
 * @return                 True if the operation was armed before its deadline.
 *
 * @notapi
 */
bool radio_lld_trigger(RadioDriver *rp, const radio_plan_t *plan);

/**
 * @brief   Stops hardware and clears pending LLE flags.
 *
 * @param[in] rp           active or idle driver
 *
 * @notapi
 */
void radio_lld_abort(RadioDriver *rp);

/**
 * @brief   Publishes a terminal hardware outcome and wakes the owner.
 *
 * @param[in] rp           active driver
 * @param[in] status       final radio outcome
 *
 * @isr
 */
void radioCompleteISR(RadioDriver *rp, radio_status_t status);

#endif

/** @} */
