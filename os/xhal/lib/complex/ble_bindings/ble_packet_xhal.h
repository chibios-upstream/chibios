/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Conversion shared by the general peripheral and the directed lab peer.
 */

/**
 * @file    ble_packet_xhal.h
 * @brief   Translation between link layer events and packet radio plans.
 *
 * @addtogroup HAL_BLE_BINDINGS
 * @{
 */

#ifndef BLE_PACKET_XHAL_H
#define BLE_PACKET_XHAL_H

#include "ble_radio_api.h"
#include "ble_ll.h"

/**
 * @brief   Selects candidate replies by the two header sequence bits.
 *
 * @param[in] l            active link state
 * @param[in] general      enable variable-length data PDUs
 * @param[in] secure       allow space for the four-byte MIC
 * @return                 Plan borrowing both prepared link slots.
 *
 * @api
 */
static inline radio_plan_t bleRadioPlan(const ble_ll_link_t *l, bool general,
                                        bool secure) {
  uint8_t mask = l->pending ? 0xE3U : 0xE7U;
  uint8_t maximum = secure ? 31U : 27U;
  radio_plan_t p = {
    .op = RADIO_RX_REPLY, .scheduled = true, .access = l->access,
    .crc = l->crc, .reply = l->slot[0].frame, .alternate = l->slot[1].frame,
    .select = {
      .pattern = {{.mask = general ? mask & ~2U : mask, .value = 1,
                   .max_length = general ? maximum : 0U},
                  {.mask = mask, .value = 2, .length = general ? 4U : 5U,
                   .max_length = maximum}},
      .shift = 2U, .use_alt = 0x0AU
    }
  };

  p.reply_size = p.reply[1] + 2U;
  p.alternate_size = p.alternate[1] + 2U;
  bleLlHeaders(l, p.select.headers);
  return p;
}

/**
 * @brief   Translates radio status and relative arm time for the controller.
 *
 * @param[in] r            completed radio operation
 * @param[in] arm_at       planned arm time in hardware ticks
 * @return                 Link outcome borrowing the same received packet.
 *
 * @api
 */
static inline ble_ll_result_t bleRadioOutcome(const radio_result_t *r,
                                              uint32_t arm_at) {
  ble_ll_result_t result = {
    .arm_delay = r->armed - arm_at, .rx_end = r->rx_end,
    .frame = r->frame, .length = r->length
  };

  switch (r->status) {
  case RADIO_REPLIED:
    result.outcome = BLE_LL_REPLIED;
    break;
  case RADIO_LATE:
    result.outcome = BLE_LL_LATE;
    break;
  case RADIO_BAD_CRC: case RADIO_CRC_DISAGREE:
    result.outcome = BLE_LL_BAD_CRC;
    break;
  default:
    result.outcome = BLE_LL_MISSED;
    break;
  }
  return result;
}

#endif

/** @} */
