/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */
#include "ble_peripheral_xhal.h"
#include "ble_radio_xhal.h"

static msg_t exchange(RadioDriver *rp, radio_plan_t *p, radio_result_t *r) {
  msg_t msg = bleRadioExchange(rp, p, TIME_MS2I(50), r);

  if (msg == MSG_OK && (r->status == RADIO_CANCELLED || r->status == RADIO_FAULT)) {
    return HAL_RET_HW_FAILURE;
  }
  return msg;
}

msg_t blePeripheralRun(RadioDriver *rp, ble_controller_t *c,
                       const ble_peripheral_config_t *cfg, void *arg) {
  ble_gap_packets_t packets;
  radio_plan_t plan;
  radio_result_t result;
  msg_t msg;
  unsigned channel;

  if (!rp || !c || !cfg || !cfg->gap || !cfg->ops) {
    return HAL_RET_CONFIG_ERROR;
  }
  while (true) {
    for (channel = 37U; channel <= 39U; ++channel) {
      plan = blePeripheralAdvertise(cfg, &packets, channel);
      if (!plan.tx_size) {
        return HAL_RET_CONFIG_ERROR;
      }
      msg = exchange(rp, &plan, &result);
      if (msg != MSG_OK) {
        return msg;
      }
      if (blePeripheralConnect(c, cfg, arg, &result)) {
        break;
      }
    }
    if (channel > 39U) {
      chThdSleepMilliseconds(30U + result.end % 11U);
      continue;
    }
    while (!bleControllerExpired(c, HAL_LLD_GET_CNT_VALUE())) {
      if ((cfg->poll && !cfg->poll(arg)) || !blePeripheralNext(c, arg, &plan)) {
        break;
      }
      msg = exchange(rp, &plan, &result);
      if (msg != MSG_OK) {
        break;
      }
      if (cfg->inspect) {
        cfg->inspect(arg, plan.channel, &result);
      }
      if (blePeripheralReceive(c, arg, &result, plan.arm_at) < 0) {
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
