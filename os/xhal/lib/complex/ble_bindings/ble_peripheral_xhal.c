/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */
#include "ble_peripheral_xhal.h"
#include "ble_packet_xhal.h"
#include <string.h>

#define TICKS_US (HAL_LLD_GET_CNT_FREQUENCY() / 1000000U)

radio_plan_t blePeripheralAdvertise(const ble_peripheral_config_t *cfg,
                                     ble_gap_packets_t *packets, uint8_t channel) {
  radio_plan_t p = {
    .op = RADIO_TX_RX_REPLY, .channel = channel,
    .access = 0x8E89BED6U, .crc = 0x555555U, .timeout_us = 2000U,
    .match = {
      .mask = 0x8FU, .value = 0x83U, .length = 12U, .offset = 8U,
      .count = 6U, .listen_us = 620U,
      .earliest = 310U * TICKS_US, .latest = 345U * TICKS_US,
      .publish_by = 400U * TICKS_US
    }
  };

  if (!bleGapBuild(cfg->gap, cfg->address, packets)) {
    return (radio_plan_t) {0};
  }
  memcpy(p.match.bytes, cfg->address, 6U);
  p.tx = packets->adv;
  p.tx_size = packets->adv[1] + 2U;
  p.reply = packets->scan;
  p.reply_size = packets->scan[1] + 2U;
  return p;
}

bool blePeripheralConnect(ble_controller_t *c, const ble_peripheral_config_t *cfg,
                          void *arg, const radio_result_t *r) {
  uint32_t gap = r->rx_end - r->tx_end;
  const uint8_t *p = r->frame;
  unsigned type;

  /* A CRC-checked CONNECT_IND falls outside the SCAN_REQ filter. */
  if (r->status != RADIO_FILTERED || !p || r->length != 34U ||
      gap < 470U * TICKS_US || gap > 535U * TICKS_US) {
    return false;
  }
  type = (p[0] >> 6) & 1U;
  if ((cfg->allow && !cfg->allow(type, p + 2)) ||
      !bleControllerConnect(c, cfg->ops, p, 2U + r->length, cfg->address,
                            r->rx_end, TICKS_US)) {
    return false;
  }
  if (cfg->connected) {
    cfg->connected(arg, type, p + 2);
  }
  return true;
}

bool blePeripheralNext(ble_controller_t *c, void *arg, radio_plan_t *p) {
  ble_ll_window_t window;

  if (!bleControllerNext(c, arg, &window)) {
    return false;
  }
  *p = bleRadioPlan(&c->ll, true, c->security.provider != NULL);
  p->channel = window.channel;
  p->arm_at = window.arm_at;
  p->arm_by = window.arm_by;
  p->timeout_us = window.timeout_us;
  return true;
}

int blePeripheralReceive(ble_controller_t *c, void *arg, const radio_result_t *r,
                         uint32_t arm_at) {
  ble_ll_result_t result = bleRadioOutcome(r, arm_at);

  return bleControllerReceive(c, arg, &result);
}
