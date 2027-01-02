/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * LE 1M peripheral controller. One owner, one exchange per event.
 * Times use wrapping 32-bit counters at an integral ticks per microsecond.
 */

/**
 * @file    ble_ll.h
 * @brief   Connection timing, channel selection and sequence tracking.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#ifndef BLE_LL_H
#define BLE_LL_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

typedef struct {
  bool prepared;
  uint8_t frame[33]; /* LL header, default payload, optional MIC. */
} ble_ll_slot_t;

typedef struct {
  ble_ll_slot_t slot[2];
  uint32_t access, crc, anchor, last_rx;
  uint32_t events, replies, duplicates, misses, late, crc_errors;
  uint8_t hop, channel, expected, current;
  bool pending;
} ble_ll_link_t;

typedef struct {
  uint16_t offset, interval, latency, timeout;
  uint8_t size;
} ble_ll_timing_t;

typedef struct {
  ble_ll_timing_t timing, update;
  uint16_t time_instant, map_instant;
  uint8_t map[5], remap[37], used, next_map[5];
  bool csa2, version, new_map, new_time;
  uint32_t window_us;
  uint8_t control[2][29], queued;
} ble_ll_connection_t;

/* Lead of the receive window without the allowance for clock drift.*/
#define BLE_LL_WINDOW_LEAD_US 700U

/* A packet of the central must start within window_us after start.*/
typedef struct {
  uint32_t start, window_us;
  uint8_t channel;
} ble_ll_window_t;

typedef enum {
  BLE_LL_REPLIED, BLE_LL_LATE, BLE_LL_BAD_CRC, BLE_LL_MISSED
} ble_ll_outcome_t;

typedef struct {
  ble_ll_outcome_t outcome;
  uint32_t rx_end;
  const uint8_t *frame;
  uint8_t length; /* On-air payload size, including MIC when present. */
} ble_ll_result_t;

/**
 * @brief   Validates a connection request and establishes the first anchor.
 * @note    Feed a CRC-checked CONNECT_IND including the two-byte header. The
 *          GAP owner filters peer addresses. Rate must fit 32 seconds in one
 *          wrap.
 *
 * @param[out] conn        negotiated connection parameters
 * @param[out] link        initial sequence and timing state
 * @param[in] frame        complete connection request
 * @param[in] size         request size including the link header
 * @param[in] local        local advertising address
 * @param[in] rx_end       receive completion timestamp in hardware ticks
 * @param[in] ticks_us     hardware counter ticks per microsecond
 * @return                 True for a supported connection and valid timing.
 *
 * @api
 */
bool bleLlConnect(ble_ll_connection_t *conn, ble_ll_link_t *link,
                  const uint8_t *frame, size_t size, const uint8_t local[6],
                  uint32_t rx_end, uint32_t ticks_us);

/**
 * @brief   Tests establishment and supervision limits.
 *
 * @param[in] conn         negotiated timing parameters
 * @param[in] link         last reception and event history
 * @param[in] now          current hardware timestamp
 * @param[in] ticks_us     hardware counter ticks per microsecond
 * @return                 True when the owner should leave the link.
 *
 * @api
 */
bool bleLlExpired(const ble_ll_connection_t *conn, const ble_ll_link_t *link,
                  uint32_t now, uint32_t ticks_us);

/**
 * @brief   Applies pending instants and selects the next channel and receive
 *          window.
 *
 * @param[in,out] conn     active and pending connection parameters
 * @param[in,out] link     link and channel state
 * @param[in] ticks_us     hardware counter ticks per microsecond
 * @return                 Absolute start with the window in microseconds.
 *
 * @api
 */
ble_ll_window_t bleLlNext(ble_ll_connection_t *conn, ble_ll_link_t *link,
                          uint32_t ticks_us);

/**
 * @brief   Consumes a fresh link control PDU and queues a response if needed.
 *
 * @param[in,out] conn     connection control procedures
 * @param[in] event        current event number modulo 65536
 * @param[in] data         control opcode and parameters
 * @param[in] size         control payload size
 * @param[in] encryption   whether encryption is available
 * @return                 Negative to terminate, otherwise zero.
 *
 * @api
 */
int bleLlControl(ble_ll_connection_t *conn, uint16_t event,
                 const uint8_t *data, size_t size, bool encryption);

/**
 * @brief   Stages pending control traffic before application data.
 *
 * @param[in,out] conn     connection holding the pending control response
 * @param[out] slot        transmit candidate
 * @return                 True if a control reply was staged.
 *
 * @api
 */
bool bleLlTakeControl(ble_ll_connection_t *conn, ble_ll_slot_t *slot);

/**
 * @brief   Selects the slot available for new transmit data.
 *
 * @param[in] link         current sequence and retransmission state
 * @return                 Candidate slot index.
 *
 * @api
 */
unsigned bleLlCandidate(const ble_ll_link_t *link);

/**
 * @brief   Precomputes reply headers for all four peer SN and NESN
 *          combinations.
 *
 * @param[in] link         transmit candidates
 * @param[out] headers     response headers indexed by peer bits two and three
 *
 * @api
 */
void bleLlHeaders(const ble_ll_link_t *link, uint8_t headers[4]);

/**
 * @brief   Advances the anchor and classifies an event result.
 * @note    Call once per event, only after successful MIC verification when
 *          needed. Returns 1 for fresh data, 0 for a miss or retry, -1 for
 *          invalid input.
 *
 * @param[in,out] link     link state including pending replies
 * @param[in] result       checked outcome for this event
 * @param[in] interval_ticks connection interval in hardware ticks
 * @param[in] ticks_us     hardware counter ticks per microsecond
 * @return                 Fresh data, retry or invalid event as described
 *                         above.
 *
 * @api
 */
int bleLlTrack(ble_ll_link_t *link, const ble_ll_result_t *result,
               uint32_t interval_ticks, uint32_t ticks_us);

#endif

/** @} */
