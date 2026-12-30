/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Legacy ADV_SCAN_IND and SCAN_RSP. The fixed bench identity and AD data
 * match the CH592 radio fixture with BENCH_TAG=0x592c0de1.
 */
#ifndef DEMO_ADVERTISER_H
#define DEMO_ADVERTISER_H

#include "ble_radio_xhal.h"
#include <string.h>

#define DEMO_ADVA  0xE1, 0x0D, 0x2C, 0x59, 0x92, 0xD6

#define DEMO_DATA  2, 1, 6, 9, 8, 'f', 'u', 'n', '-', '5', '9', '2', 'c'

/* The reply callback must not wait for the flash memory. The compiler puts data
   that is never written there unless the section is given.*/
CC_SECTION(".data.demo_peer")
static uint8_t demo_peer[] = {0xE1, 0x0D, 0x2C, 0x59, 0x72, 0xD6};

/* Check both ScanA and AdvA so other active scanners cannot produce
   responses during the negative controls.*/
BLE_EVENT_RAM static const ble_radio_exchange_t *answer_peer(
                                              hal_ble_radio_driver_c *radiop,
                                              const ble_radio_packet_t *rxp) {
  unsigned i;

  for (i = 0U; i < sizeof demo_peer; i++) {
    if (rxp->frame[2U + i] != demo_peer[i]) {
      return bleRadioAnswerNone(radiop, rxp);
    }
  }
  /* The scanner has a random address.*/
  if ((rxp->frame[0] & 0x40U) == 0U) {
    return bleRadioAnswerNone(radiop, rxp);
  }
  return bleRadioAnswerScan(radiop, rxp);
}

static inline void scannable(ble_radio_event_t *ep, unsigned channel,
                             bool bench) {
  static const uint8_t adv[] = {
    0x46, 19, DEMO_ADVA, DEMO_DATA
  };
  static const uint8_t reply[] = {
    0x44, 20, DEMO_ADVA, 13, 9, 'f', 'u', 'n', '-', '5', '9', '2', 'c', '0', 'd', '7', '3'
  };

  bleRadioPrepareSend(ep, (uint8_t)channel, adv,
                      bench ? answer_peer : bleRadioAnswerScan);
  memcpy(ep->tx[1], reply, sizeof reply);
}

#endif
