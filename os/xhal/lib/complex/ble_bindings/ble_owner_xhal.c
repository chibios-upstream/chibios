/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */
#include "ble_peripheral_xhal.h"
#include <string.h>

msg_t blePeripheralRun(hal_ble_radio_driver_c *radiop, ble_controller_t *c,
                       const ble_peripheral_config_t *cfg, void *arg) {
  ble_radio_event_t event;
  uint32_t seed;
  msg_t msg;
  uint8_t channel;

  if (!radiop || !c || !cfg || !cfg->gap || !cfg->ops) {
    return HAL_RET_CONFIG_ERROR;
  }
  /* The address makes boards that start together differ.*/
  memcpy(&seed, cfg->address, sizeof seed);
  seed ^= bleradioGetTimeX(radiop);
  while (true) {
    for (channel = 37U; channel <= 39U; ++channel) {
      if (!blePeripheralAdvertise(cfg, &event, channel)) {
        return HAL_RET_CONFIG_ERROR;
      }
      msg = bleRadioExchange(radiop, &event);
      if (msg != MSG_OK) {
        return msg;
      }
      if (blePeripheralConnect(c, cfg, arg, &event)) {
        break;
      }
    }
    if (channel > 39U) {
      /* The time itself is not random, the thread wakes up with its ticks.*/
      seed = 1664525U * seed + 1013904223U;
      chThdSleepMilliseconds(30U + (seed >> 16) % 11U);
      continue;
    }
    while (!bleControllerExpired(c, bleradioGetTimeX(radiop))) {
      if ((cfg->poll && !cfg->poll(arg)) || !blePeripheralNext(c, arg, &event)) {
        break;
      }
      msg = bleRadioExchange(radiop, &event);
      if (msg != MSG_OK) {
        break;
      }
      if (cfg->inspect) {
        cfg->inspect(arg, &event);
      }
      if (blePeripheralReceive(c, arg, &event) < 0) {
        break;
      }
    }
    if (cfg->disconnected) {
      cfg->disconnected(arg);
    }
    bleControllerReset(c);
    if (msg != MSG_OK) {
      return msg;
    }
  }
}
