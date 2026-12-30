/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Directed 7.5 ms lab fixture only. The general UART app uses the XHAL owner.
 */
#include "nus_link.h"
#include "ble_ll_access.h"
#include "ble_l2cap.h"
#include <string.h>

static const uint8_t directed[] = {
  0xC1, 12, 0x24, 0xC8, 0x91, 0x5A, 0x92, 0xD6,
            0x24, 0xC8, 0x91, 0x5A, 0x72, 0xD6
};

void nusAdvertise(ble_radio_event_t *ep) {

  bleRadioPrepareSend(ep, NUS_ADV_CHANNEL, directed, bleRadioAnswerNone);
}

bool nusConnect(nus_link_t *link, const ble_radio_event_t *ep) {
  /* WinSize 2, WinOffset 4, interval 6, no latency, timeout 100. */
  static const uint8_t params[] = {
    2, 4, 0, 6, 0, 0, 0, 100, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0x1F
  };
  const uint8_t *rx = bleRadioRxFrame(ep);
  uint32_t aa;

  if ((ep->outcome != BLE_EVENT_RECEIVED) ||
      (rx[0] != 0xC5U) || (rx[1] != 34U) ||
      (memcmp(rx + 2, directed + 8, 6) != 0) ||
      (memcmp(rx + 8, directed + 2, 6) != 0) ||
      (memcmp(rx + 21, params, sizeof params) != 0) ||
      (rx[35] < 5U) || (rx[35] > 16U)) {
    return false;
  }
  memcpy(&aa, rx + 14, sizeof aa);
  if (!bleLlAccessValid(aa)) {
    return false;
  }
  memset(link, 0, sizeof *link);
  link->ll.access = aa;
  memcpy(&link->ll.crc, rx + 18, 3);
  link->ll.hop = rx[35];
  link->ll.last_rx = bleRadioRxEnd(ep);
  link->ll.anchor = link->ll.last_rx + NUS_INTERVAL_US;
  return true;
}

bool nusExpired(const nus_link_t *link, uint32_t now) {
  uint32_t limit = link->ll.pending ? NUS_SUPERVISION_US : 6U * NUS_INTERVAL_US;

  return (uint32_t)(now - link->ll.last_rx) > limit;
}

static unsigned nusCandidate(const nus_link_t *link) {

  return bleLlCandidate(&link->ll);
}

bool nusCanSend(const nus_link_t *link) {

  return nusSubscribed(&link->att) && !nusAttPending(&link->att) &&
         !link->ll.slot[nusCandidate(link)].prepared;
}

static void prepare(nus_link_t *link, const uint8_t *data, size_t count) {
  nus_slot_t *slot = &link->ll.slot[nusCandidate(link)];
  uint8_t *frame = slot->frame;
  size_t n;

  if (slot->prepared) {
    return;
  }
  n = nusAttResponse(&link->att, frame + 6);
  if (n == 0U) {
    n = nusAttNotify(&link->att, data, count, frame + 6);
  }
  frame[0] = n == 0U ? 1U : 2U;
  frame[1] = n == 0U ? 0U : bleL2capFragment(BLE_L2CAP_ATT, frame + 6, n, 0U,
                                               frame + 2, 4U + ATT_MTU);
  slot->prepared = true;
}

void nusNext(nus_link_t *link, ble_radio_event_t *ep, const uint8_t *data,
             size_t count) {
  ble_ll_window_t window;

  prepare(link, data, count);
  link->ll.channel = (link->ll.channel + link->ll.hop) % 37U;
  window.channel   = link->ll.channel;
  window.start     = link->ll.anchor - (link->ll.pending ? 900U : 1750U);
  window.window_us = link->ll.pending ? 1800U : 3500U;
  bleRadioPrepareData(ep, &link->ll, &window, 4U + ATT_MTU);
}

int nusComplete(nus_link_t *link, const ble_radio_event_t *ep,
                uint8_t data[NUS_CAPACITY]) {
  const uint8_t *rx = bleRadioRxFrame(ep);
  ble_ll_result_t result = bleRadioOutcome(ep);
  int fresh;

  fresh = bleLlTrack(&link->ll, &result, NUS_INTERVAL_US, 1U);

  if (fresh <= 0) {
    return fresh;
  }
  if ((rx[0] & 3U) == 1U && rx[1] == 0U) {
    return 0;
  }
  /* The fixture sends no control packets, one of them ends the link.*/
  if (((rx[0] & 3U) != 2U) || (rx[1] < 5U) || (rx[2] != rx[1] - 4U) ||
      (rx[3] != 0U) || (rx[4] != 4U) || (rx[5] != 0U)) {
    return -1;
  }
  return nusAttReceive(&link->att, rx + 6, rx[2], data);
}
