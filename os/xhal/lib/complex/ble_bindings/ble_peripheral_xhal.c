/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */
#include "ble_peripheral_xhal.h"
#include "ble_packet_xhal.h"
#include <string.h>

/* The clock of the radio counts microseconds.*/
#define TICKS_US                1U

/* Payload of a CONNECT_IND.*/
#define CONNECT_SIZE            34U

bool blePeripheralAdvertise(const ble_peripheral_config_t *cfg,
                            ble_radio_event_t *ep, uint8_t channel) {
  ble_gap_packets_t packets;

  if (!bleGapBuild(cfg->gap, cfg->address, &packets)) {
    return false;
  }
  bleRadioPrepareSend(ep, channel, packets.adv, bleRadioAnswerScan);
  memcpy(ep->tx[1], packets.scan,
         (size_t)packets.scan[1] + BLE_RADIO_FRAME_HEADER_SIZE);
  return true;
}

bool blePeripheralConnect(ble_controller_t *c, const ble_peripheral_config_t *cfg,
                          void *arg, const ble_radio_event_t *ep) {
  const uint8_t *p = bleRadioRxFrame(ep);
  unsigned type;

  /* The reply callback answers a SCAN_REQ only. The driver has already
     rejected what does not follow the advertisement in time.*/
  if ((ep->outcome != BLE_EVENT_RECEIVED) || (p[1] != CONNECT_SIZE)) {
    return false;
  }
  type = (p[0] >> 6) & 1U;
  if ((cfg->allow && !cfg->allow(type, p + 2)) ||
      !bleControllerConnect(c, cfg->ops, p,
                            BLE_RADIO_FRAME_HEADER_SIZE + CONNECT_SIZE,
                            cfg->address, bleRadioRxEnd(ep), TICKS_US)) {
    return false;
  }
  if (cfg->connected) {
    cfg->connected(arg, type, p + 2);
  }
  return true;
}

bool blePeripheralNext(ble_controller_t *c, void *arg, ble_radio_event_t *ep) {
  ble_ll_window_t window;

  if (!bleControllerNext(c, arg, &window)) {
    return false;
  }
  bleRadioPrepareData(ep, &c->ll, &window,
                      c->security.provider != NULL ?
                      BLE_CCM_PAYLOAD_MAX + BLE_CCM_MIC_SIZE :
                      BLE_CCM_PAYLOAD_MAX);
  return true;
}

int blePeripheralReceive(ble_controller_t *c, void *arg,
                         const ble_radio_event_t *ep) {
  ble_ll_result_t result = bleRadioOutcome(ep);

  return bleControllerReceive(c, arg, &result);
}
