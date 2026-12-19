/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Legacy ADV_SCAN_IND and SCAN_RSP. The fixed bench identity and AD data
 * match the CH592 radio fixture with BENCH_TAG=0x592c0de1.
 */
#ifndef DEMO_ADVERTISER_H
#define DEMO_ADVERTISER_H

#include "radio.h"

#define DEMO_ADVA  0xE1, 0x0D, 0x2C, 0x59, 0x92, 0xD6

#define DEMO_DATA  2, 1, 6, 9, 8, 'f', 'u', 'n', '-', '5', '9', '2', 'c'

static inline radio_plan_t scannable(unsigned channel, bool bench) {
  static const uint8_t adv[] = {
    0x46, 19, DEMO_ADVA, DEMO_DATA
  };
  static const uint8_t reply[] = {
    0x44, 20, DEMO_ADVA, 13, 9, 'f', 'u', 'n', '-', '5', '9', '2', 'c', '0', 'd', '7', '3'
  };
  const uint32_t us = HAL_LLD_GET_CNT_FREQUENCY() / 1000000U;
  radio_plan_t p = {
    .op = RADIO_TX_RX_REPLY, .channel = (uint8_t)channel,
    .access = 0x8E89BED6U, .crc = 0x555555U,
    .timeout_us = 2000U,
    .tx = adv, .tx_size = sizeof adv,
    .reply = reply, .reply_size = sizeof reply,
    .match = {
      .mask = 0x8FU, .value = 0x83U, .length = 12U, .offset = 8U,
      .count = 6U, .bytes = {DEMO_ADVA},
      .earliest = 310U * us, .latest = 345U * us, .publish_by = 400U * us
    }
  };

  if (bench) {
    /* Check both ScanA and AdvA so other active scanners cannot
       produce responses during the negative controls. */
    static const uint8_t pair[] = {
      0xE1, 0x0D, 0x2C, 0x59, 0x72, 0xD6, DEMO_ADVA
    };
    unsigned i;

    p.match.mask = 0xCFU;
    p.match.value = 0xC3U;
    p.match.offset = 2U;
    p.match.count = sizeof pair;
    for (i = 0U; i < sizeof pair; i++) {
      p.match.bytes[i] = pair[i];
    }
  }
  return p;
}

#endif
