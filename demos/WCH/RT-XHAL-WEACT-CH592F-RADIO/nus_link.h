/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */
#ifndef DEMO_NUS_LINK_H
#define DEMO_NUS_LINK_H

#include "ble_packet_xhal.h"
#include "nus_att.h"

/* Fixed test identities. The CH572 supplies a new access address and
   CRCInit on live connects. The map is the full set of 37 CSA #1 channels. */
#define NUS_ADV_CHANNEL 37U
#define NUS_INTERVAL_US 7500U
#define NUS_SUPERVISION_US 1000000U
typedef ble_ll_slot_t nus_slot_t;

typedef struct {
  nus_att_t att;
  ble_ll_link_t ll;
} nus_link_t;

void nusAdvertise(ble_radio_event_t *ep);
bool nusConnect(nus_link_t *link, const ble_radio_event_t *ep);
/* Times are on the clock of the radio, in microseconds.*/
bool nusExpired(const nus_link_t *link, uint32_t now);
bool nusCanSend(const nus_link_t *link);
/* Prepare the next event. Call once per interval including after a miss.
   Supply application data only if nusCanSend() returned true. */
void nusNext(nus_link_t *link, ble_radio_event_t *ep, const uint8_t *data,
             size_t count);
/* Returns fresh UART payload length, zero for no delivery, negative for
   a malformed frame. Must consume the result before reusing the event. */
int nusComplete(nus_link_t *link, const ble_radio_event_t *ep,
                uint8_t data[NUS_CAPACITY]);
#endif
