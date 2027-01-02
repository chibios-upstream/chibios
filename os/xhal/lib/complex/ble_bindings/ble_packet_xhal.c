/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */
#include "ble_packet_xhal.h"
#include <string.h>

void bleRadioPrepareData(ble_radio_event_t *ep, const ble_ll_link_t *l,
                         const ble_ll_window_t *window, uint8_t maximum) {
  unsigned i;

  bleRadioPrepareListen(ep, window->channel, window->window_us,
                        bleRadioAnswerData);
  ep->operation.start          = window->start;
  ep->operation.access_address = l->access;
  ep->operation.crc_init       = l->crc;
  /* With the transmit window of the central added, a receive window can end
     after the start of the next one. That one would be late too and miss a
     central that sends early, again and again. Skip it, then the one after it
     is on time. The first event has no window before it, it uses what is left
     of its own.*/
  if ((l->events > 0U) &&
      (window->window_us > 2U * (l->anchor - window->start))) {
    ep->tolerance = BLE_LL_WINDOW_LEAD_US;
  }
  for (i = 0U; i < 2U; i++) {
    memcpy(ep->tx[i], l->slot[i].frame,
           (size_t)l->slot[i].frame[1] + BLE_RADIO_FRAME_HEADER_SIZE);
  }
  /* Before the first reply there is nothing that the peer can acknowledge, its
     NESN bit must be zero.*/
  ep->select.mask    = l->pending ? 0xE0U : 0xE4U;
  ep->select.maximum = maximum;
  bleLlHeaders(l, ep->select.headers);
}

ble_ll_result_t bleRadioOutcome(const ble_radio_event_t *ep) {
  ble_ll_result_t result = {.outcome = BLE_LL_MISSED};

  switch (ep->outcome) {
  case BLE_EVENT_REPLIED:
    result.outcome = BLE_LL_REPLIED;
    result.frame   = bleRadioRxFrame(ep);
    result.length  = result.frame[1];
    result.rx_end  = bleRadioRxEnd(ep);
    break;
  case BLE_EVENT_LATE:
    result.outcome = BLE_LL_LATE;
    break;
  case BLE_EVENT_BAD_CRC:
    result.outcome = BLE_LL_BAD_CRC;
    break;
  default:
    break;
  }

  return result;
}
