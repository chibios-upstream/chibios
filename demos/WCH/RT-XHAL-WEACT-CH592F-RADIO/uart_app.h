/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Example service adapter. No radio operations or Link Layer state transitions.
 */
#ifndef DEMO_UART_APP_H
#define DEMO_UART_APP_H

#include "ble_peripheral_xhal.h"
#include "nus_att.h"

typedef struct {
  ble_controller_t controller;
  nus_att_t att;
  void *io;
  size_t (*read)(void *io, uint8_t data[NUS_CAPACITY]);
  bool (*write)(void *io, const uint8_t *data, size_t size);
  void (*reset)(void *io);
#if defined(BLE_BATTERY_TEST)
  unsigned steps;
#endif
} uart_app_t;

void uartAppConfig(ble_peripheral_config_t *cfg);

#endif
