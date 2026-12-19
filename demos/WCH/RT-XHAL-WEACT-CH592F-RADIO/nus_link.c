/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Directed 7.5 ms lab fixture only. The general UART app uses the XHAL owner.
 */
#include "nus_link.h"
#include "ble_ll_access.h"
#include "ble_packet_xhal.h"
#include "ble_l2cap.h"
#include <string.h>

static const uint8_t directed[] = {
  0xC1, 12, 0x24, 0xC8, 0x91, 0x5A, 0x92, 0xD6,
            0x24, 0xC8, 0x91, 0x5A, 0x72, 0xD6
};

radio_plan_t nusAdvertise(void) {
  radio_plan_t p = {
    .op = RADIO_TX_RX, .channel = NUS_ADV_CHANNEL,
    .access = 0x8E89BED6U, .crc = 0x555555U, .timeout_us = 2000U,
    .tx = directed, .tx_size = sizeof directed
  };

  return p;
}

bool nusConnect(nus_link_t *link, const radio_result_t *r) {
  /* WinSize 2, WinOffset 4, interval 6, no latency, timeout 100. */
  static const uint8_t params[] = {
    2, 4, 0, 6, 0, 0, 0, 100, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0x1F
  };
  const uint8_t *rx = r->frame;
  uint32_t gap = r->rx_end - r->tx_end;
  uint32_t aa;

  if ((r->status != RADIO_RECEIVED) || (rx == NULL) || (r->length != 34U) ||
      (gap < NUS_TICKS(470U)) || (gap > NUS_TICKS(535U)) ||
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
  link->ll.last_rx = r->rx_end;
  link->ll.anchor = r->rx_end + NUS_TICKS(NUS_INTERVAL_US);
  return true;
}

bool nusExpired(const nus_link_t *link, uint32_t now) {
  uint32_t limit = link->ll.pending ? NUS_SUPERVISION_US : 6U * NUS_INTERVAL_US;

  return (uint32_t)(now - link->ll.last_rx) > NUS_TICKS(limit);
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

radio_plan_t nusNext(nus_link_t *link, const uint8_t *data, size_t count) {
  radio_plan_t p;

  prepare(link, data, count);
  p = bleRadioPlan(&link->ll, false, false);
  p.timeout_us = link->ll.pending ? 2200U : 4000U;
  link->ll.channel = (link->ll.channel + link->ll.hop) % 37U;
  p.channel = link->ll.channel;
  p.arm_at = link->ll.anchor - NUS_TICKS(link->ll.pending ? 900U : 1750U);
  p.arm_by = p.arm_at + NUS_TICKS(125U);
  return p;
}

int nusComplete(nus_link_t *link, const radio_result_t *r,
                uint8_t data[NUS_CAPACITY]) {
  const uint8_t *rx = r->frame;
  uint32_t arm = link->ll.anchor - NUS_TICKS(link->ll.pending ? 900U : 1750U);
  ble_ll_result_t result = bleRadioOutcome(r, arm);
  int fresh;

  if (r->status == RADIO_REPLIED && r->length > 27U) {
    return -1;
  }
  fresh = bleLlTrack(&link->ll, &result, NUS_TICKS(NUS_INTERVAL_US), NUS_TICKS(1U));

  if (fresh <= 0) {
    return fresh;
  }
  if ((rx[0] & 3U) == 1U && rx[1] == 0U) {
    return 0;
  }
  if (((rx[0] & 3U) != 2U) || (rx[1] < 5U) || (rx[2] != rx[1] - 4U) ||
      (rx[3] != 0U) || (rx[4] != 4U) || (rx[5] != 0U)) {
    return -1;
  }
  return nusAttReceive(&link->att, rx + 6, rx[2], data);
}
