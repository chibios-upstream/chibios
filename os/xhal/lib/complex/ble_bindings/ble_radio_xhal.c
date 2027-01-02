/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */
#include "ble_radio_xhal.h"
#include <string.h>

/* Time from the call to the first frame. The driver needs its lead time after
   the start of the operation is computed, the rest covers an interrupt in
   between.*/
#define SEND_DELAY_US           (BLE_RADIO_START_LEAD_TIME + 150U)

/* An operation ends well within this time after its window. Only a lost
   interrupt makes the owner wait for so long.*/
#define GUARD_MS                50U

#if defined(BLE_EVENT_TIMING)
#define EVENT_TIME(field)       ep->field = bleradioGetTimeX(radiop)
#else
#define EVENT_TIME(field)
#endif

/* SCAN_REQ to a random address. The address type of the scanner and the
   reserved bits are ignored. The payload is ScanA and AdvA.*/
#define SCAN_REQ_MASK           0x8FU
#define SCAN_REQ                0x83U
#define SCAN_REQ_SIZE           12U
#define SCAN_REQ_ADVA           8U
#define ADDRESS_SIZE            6U

static void prepare(ble_radio_event_t *ep, uint8_t channel,
                    ble_radio_reply_t reply) {

  memset(&ep->operation, 0, sizeof ep->operation);
  memset(&ep->reply, 0, sizeof ep->reply);
  ep->operation.reply          = reply;
  ep->operation.access_address = BLE_EVENT_ADV_ACCESS;
  ep->operation.crc_init       = BLE_EVENT_ADV_CRC;
  ep->operation.channel        = channel;
  ep->operation.phy            = BLE_RADIO_PHY_LE_1M;
  if (reply != NULL) {
    ep->operation.first.rx      = (uint8_t *)ep->rx;
    ep->operation.first.rx_size = BLE_EVENT_FRAME_SIZE;
  }
}

void bleRadioPrepareSend(ble_radio_event_t *ep, uint8_t channel,
                         const uint8_t *frame, ble_radio_reply_t reply) {
  size_t size = (size_t)frame[1] + BLE_RADIO_FRAME_HEADER_SIZE;

  chDbgCheck(size <= BLE_EVENT_FRAME_SIZE);

  prepare(ep, channel, reply);
  memcpy(ep->tx[0], frame, size);
  ep->operation.first.tx      = bleRadioTxFrame(ep, 0U);
  ep->operation.first.tx_size = size;
}

void bleRadioPrepareListen(ble_radio_event_t *ep, uint8_t channel,
                           uint32_t window, ble_radio_reply_t reply) {

  prepare(ep, channel, reply);
  ep->operation.window = window;
  ep->tolerance        = window;
}

msg_t bleRadioExchange(hal_ble_radio_driver_c *radiop, ble_radio_event_t *ep) {
  ble_radio_operation_t *op = &ep->operation;
  int32_t wait;
  msg_t msg;

  ep->received = false;
  ep->valid    = false;
  ep->answered = false;
  drvSetArgumentX(radiop, ep);
  if (op->first.tx != NULL) {
    op->start = bleradioGetTimeX(radiop) + SEND_DELAY_US;
  }
  else if ((int32_t)(bleradioGetTimeX(radiop) + BLE_RADIO_START_LEAD_TIME -
                     op->start) > (int32_t)ep->tolerance) {
    ep->outcome = BLE_EVENT_LATE;
    return MSG_OK;
  }
  msg = bleradioStartOperation(radiop, op);
  if (msg != HAL_RET_SUCCESS) {
    return msg;
  }

  /* The operation can also end between a timeout and the stop. Its result
     counts then.*/
  wait = (int32_t)(op->start + op->window - bleradioGetTimeX(radiop));
  if (wait < 0) {
    wait = 0;
  }
  msg = bleradioSynchronize(radiop, TIME_MS2I(((uint32_t)wait / 1000U) +
                                              GUARD_MS));
  if (msg == MSG_TIMEOUT) {
    bleradioStopOperation(radiop);
  }

  switch (bleradioGetStatusX(radiop)) {
  case BLE_RADIO_STATUS_DONE:
    if (ep->answered) {
      ep->outcome = BLE_EVENT_REPLIED;
    }
    else if (!ep->received) {
      ep->outcome = BLE_EVENT_SENT;
    }
    else {
      ep->outcome = ep->valid ? BLE_EVENT_RECEIVED : BLE_EVENT_BAD_CRC;
    }
    return MSG_OK;
  case BLE_RADIO_STATUS_TIMEOUT:
    ep->outcome = BLE_EVENT_MISSED;
    return MSG_OK;
  case BLE_RADIO_STATUS_LATE:
    ep->outcome = BLE_EVENT_LATE;
    return MSG_OK;
  default:
    return HAL_RET_HW_FAILURE;
  }
}

/* The reply callbacks run in the radio interrupt. Everything they use is inline
   or in RAM.*/
BLE_EVENT_RAM const ble_radio_exchange_t *bleRadioAnswerNone(
                                              hal_ble_radio_driver_c *radiop,
                                              const ble_radio_packet_t *rxp) {

  (void)bleRadioRecord(drvGetArgumentX(radiop), rxp);

  return NULL;
}

BLE_EVENT_RAM const ble_radio_exchange_t *bleRadioAnswerScan(
                                              hal_ble_radio_driver_c *radiop,
                                              const ble_radio_packet_t *rxp) {
  ble_radio_event_t *ep = drvGetArgumentX(radiop);
  const uint8_t *rx = rxp->frame + SCAN_REQ_ADVA;
  const uint8_t *own = bleRadioTxFrame(ep, 0U) + BLE_RADIO_FRAME_HEADER_SIZE;
  const ble_radio_exchange_t *next = NULL;
  unsigned i;

  EVENT_TIME(entered);
  if (bleRadioRecord(ep, rxp) && ((rxp->frame[0] & SCAN_REQ_MASK) == SCAN_REQ) &&
      (rxp->frame[1] == SCAN_REQ_SIZE)) {
    for (i = 0U; (i < ADDRESS_SIZE) && (rx[i] == own[i]); i++) {
    }
    if (i == ADDRESS_SIZE) {
      next = bleRadioSetReply(ep, 1U);
    }
  }
  EVENT_TIME(decided);

  return next;
}

BLE_EVENT_RAM const ble_radio_exchange_t *bleRadioAnswerData(
                                              hal_ble_radio_driver_c *radiop,
                                              const ble_radio_packet_t *rxp) {
  ble_radio_event_t *ep = drvGetArgumentX(radiop);
  const ble_radio_exchange_t *next = NULL;
  unsigned header, length;

  EVENT_TIME(entered);
  if (bleRadioRecord(ep, rxp)) {
    header = rxp->frame[0];
    length = rxp->frame[1];

    /* A start fragment carries at least the L2CAP header. The other packets
       are continuations, empty ones and control packets.*/
    if (((header & ep->select.mask) == 0U) && (length <= ep->select.maximum) &&
        (((header & 1U) != 0U) || (((header & 2U) != 0U) && (length >= 4U)))) {
      unsigned index = (header >> 2) & 3U;

      bleRadioTxFrame(ep, index & 1U)[0] = ep->select.headers[index];
      next = bleRadioSetReply(ep, index & 1U);
    }
  }
  EVENT_TIME(decided);

  return next;
}
