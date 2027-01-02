/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */
#include "ble_l2cap.h"
#include <string.h>

size_t bleL2capFragment(uint16_t cid, const uint8_t *payload, size_t length,
                        size_t offset, uint8_t *out, size_t capacity) {
  size_t header = 0U, n;

  if (!cid || (length > BLE_L2CAP_MAX) || (offset >= length + 4U) ||
      !out || (!payload && length)) {
    return 0U;
  }
  if (offset == 0U) {
    if (capacity < 4U) {
      return 0U;
    }
    out[0] = (uint8_t)length;
    out[1] = 0U;
    out[2] = (uint8_t)cid;
    out[3] = (uint8_t)(cid >> 8);
    header = 4U;
  }
  else if (offset < 4U) {
    return 0U;
  }
  else {
    offset -= 4U;
  }
  n = length - offset;
  if (n > capacity - header) {
    n = capacity - header;
  }
  if (n && (out + header != payload + offset)) {
    memcpy(out + header, payload + offset, n);
  }
  return header + n;
}

int bleL2capReceive(ble_l2cap_rx_t *rx, unsigned llid, const uint8_t *p,
                    size_t n, ble_l2cap_sdu_t *sdu) {
  size_t len;

  if ((llid == 1U) && (n == 0U)) {
    return 0;
  }
  if (((llid != 1U) && (llid != 2U)) ||
      ((llid == 2U) && (rx->have || (n < 4U))) ||
      ((llid == 1U) && !rx->have) || (n > sizeof rx->data - rx->have)) {
    return -1;
  }
  memcpy(rx->data + rx->have, p, n);
  rx->have += n;
  len = rx->data[0] | ((uint16_t)rx->data[1] << 8);
  if ((len > BLE_L2CAP_MAX) || (rx->have > len + 4U)) {
    return -1;
  }
  if (rx->have < len + 4U) {
    return 0;
  }
  rx->have = 0U;
  sdu->cid = rx->data[2] | ((uint16_t)rx->data[3] << 8);
  sdu->length = len;
  sdu->payload = rx->data + 4;
  return 1;
}
