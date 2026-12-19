/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */
#ifndef DEMO_NUS_LINK_H
#define DEMO_NUS_LINK_H

#include "radio.h"
#include "nus_att.h"
#include "ble_ll.h"

/* Fixed test identities. The CH572 supplies a new access address and
   CRCInit on live connects. The map is the full set of 37 CSA #1 channels. */
#define NUS_ADV_CHANNEL 37U
#define NUS_INTERVAL_US 7500U
#define NUS_SUPERVISION_US 1000000U
#define NUS_TICKS(us) ((uint32_t)(us) * (CH5_HCLK / 1000000U))
typedef ble_ll_slot_t nus_slot_t;

typedef struct {
  nus_att_t att;
  ble_ll_link_t ll;
} nus_link_t;

radio_plan_t nusAdvertise(void);
bool nusConnect(nus_link_t *link, const radio_result_t *r);
bool nusExpired(const nus_link_t *link, uint32_t now);
bool nusCanSend(const nus_link_t *link);
/* Build the next plan. Call once per interval including after a miss.
   Supply application data only if nusCanSend() returned true. */
radio_plan_t nusNext(nus_link_t *link, const uint8_t *data, size_t count);
/* Returns fresh UART payload length, zero for no delivery, negative for
   a malformed frame. Must consume the result before reusing DMA. */
int nusComplete(nus_link_t *link, const radio_result_t *result,
                uint8_t data[NUS_CAPACITY]);
#endif
