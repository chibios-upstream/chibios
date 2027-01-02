/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */
#include "ble_channels.h"
#include "ble_bytes.h"
#include <string.h>

bool bleChannelsSend(ble_channels_t *channels, uint16_t cid,
                      const uint8_t *p, size_t n) {
  const unsigned room = BLE_CHANNEL_FRAME - 2U;
  unsigned needed, i;
  size_t offset = 0U;

  if (!cid || !p || !n || (n > BLE_L2CAP_MAX)) {
    return false;
  }
  needed = (n + 4U + room - 1U) / room;
  if (channels->count + needed > BLE_CHANNEL_DEPTH) {
    return false;
  }
  for (i = 0U; i < needed; ++i) {
    unsigned index = (channels->head + channels->count + i) % BLE_CHANNEL_DEPTH;
    uint8_t *f = channels->frames[index];

    f[0] = i == 0U ? 2U : 1U;
    f[1] = bleL2capFragment(cid, p, n, offset, f + 2, room);
    offset += f[1];
  }
  channels->count += needed;
  return true;
}

bool bleChannelsTake(ble_channels_t *channels, uint8_t out[BLE_CHANNEL_FRAME]) {
  uint8_t *f;

  if (!channels->count) {
    return false;
  }
  f = channels->frames[channels->head];
  memcpy(out, f, f[1] + 2U);
  bleWipe(f, BLE_CHANNEL_FRAME);
  channels->head = (channels->head + 1U) % BLE_CHANNEL_DEPTH;
  --channels->count;
  return true;
}

int bleChannelsReceive(ble_channels_t *channels, const ble_channel_ops_t *ops,
                       void *arg, unsigned llid, const uint8_t *p, size_t n) {
  ble_l2cap_sdu_t sdu;
  int status = bleL2capReceive(&channels->rx, llid, p, n, &sdu);

  if (status <= 0) {
    return status;
  }
  p = sdu.payload;
  n = sdu.length;
  switch (sdu.cid) {
  case BLE_L2CAP_ATT:
    return ops->att ? ops->att(arg, p, n) : -1;
  case BLE_L2CAP_SMP:
    if (ops->smp) {
      return ops->smp(arg, p, n);
    }
    /* Pairing Not Supported. Do not answer a peer's Pairing Failed. */
    if (n && p[0] != 5U) {
      return bleChannelsSend(channels, sdu.cid, (uint8_t[]) {5, 5}, 2U) ? 0 : -1;
    }
    break;
  case BLE_L2CAP_SIGNAL:
    /* Command Reject, preserve the identifier and avoid a reject loop. */
    if ((n >= 4U) && (p[0] != 1U) && p[1] && (bleGet16(p + 2) == n - 4U)) {
      return bleChannelsSend(channels, sdu.cid,
                             (uint8_t[]) {1, p[1], 2, 0, 0, 0}, 6U) ? 0 : -1;
    }
    break;
  default:
    break;
  }
  return 0;
}
