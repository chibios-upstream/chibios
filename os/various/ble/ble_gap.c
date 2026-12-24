/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Legacy peripheral GAP and identity resolution.
 */
#include "ble_gap.h"
#include "ble_bytes.h"
#include <string.h>

static void put16(uint8_t *p, uint16_t v) {

  p[0] = (uint8_t)v;
  p[1] = (uint8_t)(v >> 8);
}

uint8_t bleGapName(const void *arg, uint8_t *out, size_t *size) {
  const ble_gap_config_t *cfg = arg;

  if (!cfg || !cfg->name || strlen(cfg->name) > BLE_ATT_MTU - 1U) {
    return 13U;
  }
  *size = strlen(cfg->name);
  memcpy(out, cfg->name, *size);
  return 0U;
}

uint8_t bleGapAppearance(const void *arg, uint8_t *out, size_t *size) {
  const ble_gap_config_t *cfg = arg;

  if (!cfg) {
    return 13U;
  }
  *size = 2U;
  put16(out, cfg->appearance);
  return 0U;
}

bool bleGapBuild(const ble_gap_config_t *cfg, const uint8_t address[6],
                 ble_gap_packets_t *packets) {
  size_t n, width;
  uint8_t *adv, *scan;

  if (!cfg || !address || !packets || !cfg->name ||
      (cfg->minimum < 6U) || (cfg->maximum > 3200U) ||
      (cfg->minimum > cfg->maximum)) {
    return false;
  }
  n = strlen(cfg->name);
  width = cfg->advertised.size;
  if (!n || (n > BLE_ATT_MTU - 1U) || ((width != 2U) && (width != 16U))) {
    return false;
  }
  adv = packets->adv;
  scan = packets->scan;
  adv[0] = 0x60U;
  scan[0] = 0x44U;
  memcpy(adv + 2, address, 6U);
  memcpy(scan + 2, address, 6U);
  memcpy(adv + 8, (uint8_t[]) {2, 1, 6}, 3U);
  if (cfg->secondary) {
    if (width != 2U) {
      return false;
    }
    adv[11] = 3U;
    adv[12] = 0x19U;
    put16(adv + 13, cfg->appearance);
    adv[15] = 5U;
    adv[16] = 3U;
    memcpy(adv + 17, cfg->advertised.bytes, 2U);
    put16(adv + 19, cfg->secondary);
    adv[1] = 19U;
  }
  else {
    adv[11] = 1U + width;
    adv[12] = width == 2U ? 3U : 7U;
    memcpy(adv + 13, cfg->advertised.bytes, width);
    adv[1] = 11U + width;
  }
  scan[8] = 1U + n;
  scan[9] = 9U;
  memcpy(scan + 10, cfg->name, n);
  /* Keep the full name in SCAN_RSP if it will not fit in ADV_IND. */
  if (4U + adv[1] + n <= sizeof packets->adv) {
    memcpy(adv + 2U + adv[1], scan + 8, n + 2U);
    adv[1] += n + 2U;
  }
  scan[10 + n] = 5U;
  scan[11 + n] = 0x12U;
  put16(scan + 12 + n, cfg->minimum);
  put16(scan + 14 + n, cfg->maximum);
  scan[1] = 14U + n;
  return true;
}

bool bleGapPeer(unsigned type, const uint8_t address[6], const uint8_t identity[7],
                const uint8_t irk[16], ble_gap_aes_t aes) {
  uint8_t r[16] = {0}, h[16];
  bool match;

  if ((type > 1U) || !address) {
    return false;
  }
  if (!identity || ((type == identity[0]) && bleSame(address, identity + 1, 6U))) {
    return true;
  }
  if (!type || ((address[5] & 0xC0U) != 0x40U) || !irk || !aes ||
      bleSame(irk, (uint8_t[16]) {0}, 16U)) {
    return false;
  }
  /* Resolve ah(k, prand), wire format hash || prand. */
  bleReverse(r + 13, address + 3, 3U);
  aes(irk, r, h);
  bleReverse(r, h + 13, 3U);
  match = bleSame(r, address, 3U);
  bleWipe(h, sizeof h);
  bleWipe(r, sizeof r);
  return match;
}
