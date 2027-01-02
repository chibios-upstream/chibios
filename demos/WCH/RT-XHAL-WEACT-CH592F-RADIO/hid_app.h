/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */
#ifndef HID_APP_H
#define HID_APP_H

#include "ble_peripheral_xhal.h"
#include "ble_hid_keyboard.h"

typedef struct {
  ble_controller_t controller;
  ble_gatt_peer_t peer;
  ble_hid_keyboard_t key;
  bool (*pressed)(void);
  bool sample, armed, down, release;
  unsigned stable;
  uint32_t sampled, printed, queued, acknowledged;
} hid_app_t;

bool hidAppConfig(ble_peripheral_config_t *cfg);
#endif
