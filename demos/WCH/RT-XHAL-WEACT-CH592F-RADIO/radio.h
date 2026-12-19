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

/** @brief   First operation and optional automatic turnaround phases. */
typedef enum {
  RADIO_TX, RADIO_RX, RADIO_TX_RX_REPLY, RADIO_TX_RX, RADIO_RX_REPLY
} radio_op_t;

/**
 * @brief   Final outcome of a single packet plan.
 * @details RADIO_LATE indicates a missed deadline. RADIO_EXPIRED is a
 *          phase watchdog expiry. Neither grants permission to consume
 *          a received payload.
 */
typedef enum {
  RADIO_SENT, RADIO_RECEIVED, RADIO_NO_REQUEST, RADIO_REPLIED,
  RADIO_FILTERED, RADIO_BAD_CRC, RADIO_CRC_DISAGREE, RADIO_OVERSIZE,
  RADIO_LATE, RADIO_EXPIRED, RADIO_CANCELLED, RADIO_FAULT
} radio_status_t;

/* One masked header and a bounded byte match in a fixed-length payload.
   The controller computes these values. Offsets include the two-byte header.
   All interval fields here are in counter ticks after first TX completion. */
typedef struct {
  uint32_t earliest, latest, publish_by;
  /* A longer listen also admits nonmatching, CRC-checked requests to
     the controller, without allowing AUTO to transmit in response. */
  uint16_t listen_us;
  uint8_t mask, value, length, offset, count, bytes[12];
} radio_match_t;

/* RX-first pattern. With max_length zero match the exact length and
   up to four payload bytes. Otherwise match the inclusive [length,
   max_length] range and leave the payload to the controller. */
typedef struct {
  uint8_t mask, value, length, bytes[4], max_length;
} radio_pattern_t;

typedef struct {
  radio_pattern_t pattern[2];
  /* Two consecutive RX header bits index headers[]. Bit i of use_alt
     selects the second preloaded PDU for index i, including retransmits. */
  uint8_t shift, headers[4], use_alt;
} radio_select_t;

/**
 * @brief   One transaction on a whitened LE 1M channel with CRC24.
 * @details The initial phase lasts at most @p timeout_us microseconds.
 *          Times use wrapping HCLK ticks. Schedule RX within 32 ms of
 *          submission. The allowed interval includes @p arm_at and
 *          excludes @p arm_by. An immediate transfer uses only @p arm_by.
 * @note    TX sizes include two header bytes. The second byte holds the
 *          payload length. The driver copies every candidate at submit.
 */
typedef struct {
  radio_op_t op;
  uint32_t access, crc, arm_by, arm_at;
  bool scheduled;
  uint16_t timeout_us;
  uint8_t channel;
  const uint8_t *tx, *reply, *alternate;
  size_t tx_size, reply_size, alternate_size;
  radio_match_t match;
  radio_select_t select;
} radio_plan_t;

/**
 * @brief   Completion record for one ticket.
 * @details Timestamps use the same counter as the plan. Subtract them
 *          modulo 2^32. Only completed phases supply timestamps.
 *          The optional frame points into driver memory and remains
 *          valid until the next submission or driver restart.
 */
typedef struct {
  radio_status_t status;
  uint32_t ticket, armed, tx_end, rx_end, published, end;
#if defined(SC_SOAK)
  uint32_t released;
#endif
  uint8_t length;
  int8_t rssi;
  /* Valid only for a checked RX. Borrowed until next submit or restart. */
  const uint8_t *frame;
} radio_result_t;

typedef struct RadioDriver RadioDriver;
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

/**
 * @brief   Copies a plan and starts a transaction on the exclusively owned
 *          radio.
 * @details Collect every successful ticket once. A missed deadline returns
 *          MSG_TIMEOUT without issuing a ticket.
 *
 * @param[in] rp           started driver in the ready state
 * @param[in] plan         absolute deadlines, operation and frame buffers
 * @param[out] ticket      nonzero sequence identifying this transaction
 * @return                 HAL_RET_SUCCESS on acceptance or a driver error.
 *
 * @api
 */
msg_t radioSubmit(RadioDriver *rp, const radio_plan_t *plan, uint32_t *ticket);

/**
 * @brief   Collects the terminal result for a specific submission.
 * @details A timeout leaves the ticket active. Cancel it and collect the winner
 *          before reusing the radio. The next submission may overwrite the
 *          receive buffer.
 *
 * @param[in] rp           exclusively owned radio
 * @param[in] ticket       ticket returned by radioSubmit()
 * @param[in] timeout      maximum wait in system ticks
 * @param[out] result      outcome and borrowed receive buffer
 * @return                 MSG_OK on completion, MSG_TIMEOUT or an invalid state
 *                         error.
 *
 * @api
 */
msg_t radioWaitCompletion(RadioDriver *rp, uint32_t ticket, sysinterval_t timeout,
                          radio_result_t *result);

/**
 * @brief   Aborts an outstanding request if completion has not already won.
 *
 * @param[in] rp           exclusively owned radio
 * @param[in] ticket       ticket of the active transfer
 * @return                 HAL_RET_SUCCESS if cancelled, driver error otherwise.
 *
 * @api
 */
msg_t radioCancel(RadioDriver *rp, uint32_t ticket);

#endif

/** @} */
