/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * One radio operation of the XHAL Bluetooth LE radio class per event.
 */

/**
 * @file    ble_radio_xhal.h
 * @brief   Events of a link layer on the XHAL Bluetooth LE radio.
 *
 * @addtogroup HAL_BLE_BINDINGS
 * @{
 */

#ifndef BLE_RADIO_XHAL_H
#define BLE_RADIO_XHAL_H

#include "hal.h"

#if HAL_USE_BLE_RADIO != TRUE
#error "XHAL BLE bindings require HAL_USE_BLE_RADIO"
#endif

#if BLE_RADIO_USE_SYNCHRONIZATION != TRUE
#error "XHAL BLE bindings require BLE_RADIO_USE_SYNCHRONIZATION"
#endif

/**
 * @brief   Access address and CRC initial value of the advertising channels.
 */
#define BLE_EVENT_ADV_ACCESS                0x8E89BED6U
#define BLE_EVENT_ADV_CRC                   0x555555U

/**
 * @brief   Longest frame of an event, a legacy advertising packet.
 */
#define BLE_EVENT_FRAME_SIZE                (BLE_RADIO_FRAME_HEADER_SIZE + 37U)

/**
 * @brief   Memory attribute of the reply callbacks.
 * @note    The radio class recommends RAM on devices with slow flash memory.
 */
#if !defined(BLE_EVENT_RAM) || defined(__DOXYGEN__)
#define BLE_EVENT_RAM                       CC_SECTION(".ramtext")
#endif

/**
 * @brief   Outcome of an event.
 * @details Only @p BLE_EVENT_REPLIED and @p BLE_EVENT_RECEIVED come with a
 *          frame. After @p BLE_EVENT_LATE nothing has been acknowledged, a
 *          packet received before that must be treated as lost. An event that
 *          begins with a receive window also ends like that, without using the
 *          radio, if the caller is too late for it. An advertisement may
 *          have been sent before its event ends late.
 */
typedef enum {
  BLE_EVENT_SENT,           /**< The frame was sent, none was expected.       */
  BLE_EVENT_REPLIED,        /**< A packet was received and answered.          */
  BLE_EVENT_RECEIVED,       /**< A packet was received and not answered.      */
  BLE_EVENT_BAD_CRC,        /**< A packet was damaged or too long.            */
  BLE_EVENT_MISSED,         /**< No packet arrived.                           */
  BLE_EVENT_LATE            /**< Too late to send a frame or to listen.       */
} ble_event_outcome_t;

/**
 * @brief   Checks and headers of the answer to a data packet.
 */
typedef struct {
  /** @brief Header bits that must be zero. */
  uint8_t mask;
  /** @brief Longest payload. */
  uint8_t maximum;
  /** @brief Reply header for each value of the NESN and SN bits. The lowest bit
      of that index also selects the frame. */
  uint8_t headers[4];
} ble_event_select_t;

/**
 * @brief   One event with its buffers and its result.
 * @details The caller fills the operation and the frames, bleRadioExchange()
 *          runs it. The object must be in RAM that the radio can access, the
 *          stack of the owner is fine. The operation refers to the buffers of
 *          the same object, do not copy it.
 */
typedef struct {
  /** @brief Operation given to the radio. */
  ble_radio_operation_t operation;
  /** @brief Delay of the receive window up to which the event still takes place,
      in microseconds. */
  uint32_t tolerance;
  /** @brief Checks of bleRadioAnswerData(). */
  ble_event_select_t select;
  /** @brief Exchange returned by the reply callback, set by
      bleRadioSetReply(). */
  ble_radio_exchange_t reply;
  /** @brief Frames to send. */
  uint32_t tx[2][(BLE_EVENT_FRAME_SIZE + 3U) / sizeof(uint32_t)];
  /** @brief Received frame. */
  uint32_t rx[(BLE_EVENT_FRAME_SIZE + 3U) / sizeof(uint32_t)];
  /** @brief Outcome, valid after bleRadioExchange(). */
  ble_event_outcome_t outcome;
  /** @brief Time of the received packet, its first preamble bit. */
  ble_radio_time_t start;
  /** @brief A packet has been received, possibly with a wrong CRC. */
  bool received;
  /** @brief The received frame can be used. */
  bool valid;
  /** @brief The reply callback has chosen a frame. */
  bool answered;
  /** @brief Signal strength of the received packet in dBm. */
  int8_t rssi;
#if defined(BLE_EVENT_TIMING) || defined(__DOXYGEN__)
  /** @brief Times of the reply callback, first and last instruction. */
  ble_radio_time_t entered, decided;
#endif
} ble_radio_event_t;

/**
 * @brief   Returns a frame to send as octets.
 *
 * @param[in] ep           event
 * @param[in] index        zero or one
 * @return                 Frame starting with its header.
 *
 * @api
 */
static inline uint8_t *bleRadioTxFrame(ble_radio_event_t *ep, unsigned index) {

  return (uint8_t *)ep->tx[index];
}

/**
 * @brief   Returns the received frame as octets.
 *
 * @param[in] ep           event
 * @return                 Frame starting with its header.
 *
 * @api
 */
static inline const uint8_t *bleRadioRxFrame(const ble_radio_event_t *ep) {

  return (const uint8_t *)ep->rx;
}

/**
 * @brief   Returns the time at which the received packet ended.
 * @details Preamble, access address and CRC take the time of 8 octets.
 *
 * @param[in] ep           event with a received packet
 * @return                 Time on the clock of the radio.
 *
 * @api
 */
static inline ble_radio_time_t bleRadioRxEnd(const ble_radio_event_t *ep) {

  return ep->start + (8U * (BLE_RADIO_FRAME_HEADER_SIZE + 8U +
                            (uint32_t)bleRadioRxFrame(ep)[1]));
}

/**
 * @brief   Prepares an event that begins with a frame.
 * @details The frame is copied. Without a reply callback the event ends when it
 *          has been sent.
 *
 * @param[out] ep          event
 * @param[in] channel      channel index
 * @param[in] frame        complete frame
 * @param[in] reply        reply callback or NULL
 *
 * @api
 */
void bleRadioPrepareSend(ble_radio_event_t *ep, uint8_t channel,
                         const uint8_t *frame, ble_radio_reply_t reply);

/**
 * @brief   Prepares an event that begins with a receive window.
 * @details The event takes place if any part of the window is left. Reduce the
 *          @p tolerance to give up a late event earlier.
 *
 * @param[out] ep          event
 * @param[in] channel      channel index
 * @param[in] window       time in which a packet must start, in microseconds
 * @param[in] reply        reply callback
 *
 * @api
 */
void bleRadioPrepareListen(ble_radio_event_t *ep, uint8_t channel,
                           uint32_t window, ble_radio_reply_t reply);

/**
 * @brief   Runs one event and waits for its end.
 * @note    Owner thread only. The caller starts and owns the driver, whose
 *          argument is overwritten.
 * @details An event that begins with a frame starts as soon as possible, one
 *          that listens starts at the time in its operation. The wait is
 *          bounded, a lost interrupt is reported as a hardware failure.
 *
 * @param[in] radiop       started radio locked by the caller
 * @param[in,out] ep       prepared event
 * @return                 The operation status.
 * @retval MSG_OK          if @p outcome is valid.
 * @retval HAL_RET_HW_FAILURE if the radio must be restarted.
 *
 * @api
 */
msg_t bleRadioExchange(hal_ble_radio_driver_c *radiop, ble_radio_event_t *ep);

/**
 * @brief   Records a received packet, to be called first by a reply callback.
 *
 * @param[in,out] ep       event
 * @param[in] rxp          packet from the driver
 * @return                 True if the frame can be used.
 *
 * @iclass
 */
CC_FORCE_INLINE
static inline bool bleRadioRecord(ble_radio_event_t *ep,
                                  const ble_radio_packet_t *rxp) {

  ep->start    = rxp->start;
  ep->rssi     = rxp->rssi;
  ep->valid    = rxp->crc_ok;
  ep->received = true;

  return rxp->crc_ok;
}

/**
 * @brief   Selects the frame to send, to be returned by a reply callback.
 *
 * @param[in,out] ep       event
 * @param[in] index        zero or one
 * @return                 The exchange.
 *
 * @iclass
 */
CC_FORCE_INLINE
static inline const ble_radio_exchange_t *bleRadioSetReply(ble_radio_event_t *ep,
                                                           unsigned index) {
  const uint8_t *frame = bleRadioTxFrame(ep, index);

  ep->reply.tx      = frame;
  ep->reply.tx_size = (size_t)frame[1] + BLE_RADIO_FRAME_HEADER_SIZE;
  ep->answered      = true;

  return &ep->reply;
}

/**
 * @brief   Reply callback that accepts any packet and does not answer.
 *
 * @param[in] radiop       radio with the event as argument
 * @param[in] rxp          packet from the driver
 * @return                 Always NULL.
 *
 * @iclass
 */
const ble_radio_exchange_t *bleRadioAnswerNone(hal_ble_radio_driver_c *radiop,
                                               const ble_radio_packet_t *rxp);

/**
 * @brief   Reply callback of an advertising event.
 * @details Answers a SCAN_REQ for the address in the first frame with the
 *          second frame.
 *
 * @param[in] radiop       radio with the event as argument
 * @param[in] rxp          packet from the driver
 * @return                 The scan response or NULL.
 *
 * @iclass
 */
const ble_radio_exchange_t *bleRadioAnswerScan(hal_ble_radio_driver_c *radiop,
                                               const ble_radio_packet_t *rxp);

/**
 * @brief   Reply callback of a connection event.
 * @details Chooses one of two prepared frames and its header from the sequence
 *          bits of the peer, using the @p select field of the event.
 *
 * @param[in] radiop       radio with the event as argument
 * @param[in] rxp          packet from the driver
 * @return                 The chosen frame or NULL if the packet is ignored.
 *
 * @iclass
 */
const ble_radio_exchange_t *bleRadioAnswerData(hal_ble_radio_driver_c *radiop,
                                               const ble_radio_packet_t *rxp);

#endif

/** @} */
