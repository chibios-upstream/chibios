/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */
#ifndef DEMO_NUS_ATT_H
#define DEMO_NUS_ATT_H

#include "ble_gatt.h"
#if defined(NUS_GENERAL)
#include "ble_gap.h"
extern const ble_gap_config_t nusGap;
#endif

#define ATT_MTU                BLE_ATT_MTU
#define NUS_CAPACITY           BLE_ATT_VALUE_MAX
#define NUS_TX_HANDLE          5U
/* Durable bits, independent of the order in which CCCDs are written.
   Bit zero preserves existing UART-only bonds. */
#define NUS_SUBSCRIBE          1U
#define BATTERY_SUBSCRIBE      2U
#define NUS_SUBSCRIPTION_MASK  (NUS_SUBSCRIBE | BATTERY_SUBSCRIBE)

typedef struct {
  ble_gatt_peer_t gatt;
  bool battery_pending;
} nus_att_t;

static inline bool nusSubscribed(const nus_att_t *att) {

  return (att->gatt.subscriptions & NUS_SUBSCRIBE) != 0U;
}

static inline bool nusAttPending(const nus_att_t *att) {

  return att->gatt.response_size || att->battery_pending;
}

/* Single owner. Initialize before advertising, zero each peer on connect. */
bool nusProfileInit(void);
#if defined(NUS_GENERAL)
bool nusSetBattery(nus_att_t *att, unsigned percent);
#endif
int nusAttReceive(nus_att_t *att, const uint8_t *request, size_t length,
                  uint8_t data[NUS_CAPACITY]);
size_t nusAttResponse(nus_att_t *att, uint8_t out[ATT_MTU]);
size_t nusAttNotify(const nus_att_t *att, const uint8_t *data, size_t length,
                    uint8_t out[ATT_MTU]);

#endif
