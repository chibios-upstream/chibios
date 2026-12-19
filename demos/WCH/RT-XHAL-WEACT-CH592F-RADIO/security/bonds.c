/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Single-board identity adapter. Keep the two existing disk formats and
 * owner marks. No key material is copied across profiles.
 */
#include "platform.h"
#include "bond_store.h"
#include "ble_bytes.h"

static BondStore nv;
_Static_assert(sizeof(Identity) == 95U, "incompatible identity layout");

bool scBondOpen(Identity *identity, uint32_t *generation) {
  const uint8_t *raw = (const uint8_t *)nv.bytes;
  const uint8_t zero[32] = {0};
  Identity saved;

  bleWipe(identity, sizeof *identity);
  *generation = 0U;
  if (!store_open(&nv)) {
    return false;
  }
  if (!nv.version) {
    return true;
  }
  memcpy(&saved, raw, sizeof saved);
#if defined(BLE_KEYBOARD)
  /* Older firmware saved the Report and Boot CCCDs as separate bytes. */
  if (saved.notify > 1U || raw[sizeof saved] > 1U) {
    goto invalid;
  }
  saved.notify |= (uint8_t)(raw[sizeof saved] << 1);
#endif
  if (saved.bonded > 1U || saved.notify > 3U ||
      (saved.address[5] & 0xC0U) != 0xC0U || bleSame(saved.seed, zero, 32U) ||
      (saved.bonded && (saved.peer_id[0] > 1U || bleSame(saved.ltk, zero, 16U)))) {
    goto invalid;
  }
  *identity = saved;
  *generation = nv.version;
  bleWipe(&saved, sizeof saved);
  return true;
invalid:
  bleWipe(&saved, sizeof saved);
  nv.ok = 0;
  return false;
}

bool scBondSave(const Identity *identity, uint32_t *generation) {
  bool ok;
#if defined(BLE_KEYBOARD)
  uint8_t raw[sizeof *identity + 1U];
#endif

  if (identity->notify > 3U || *generation != nv.version) {
    return false;
  }
#if defined(BLE_KEYBOARD)
  memcpy(raw, identity, sizeof *identity);
  raw[sizeof *identity - 1U] &= 1U;
  raw[sizeof *identity] = identity->notify >> 1;
  ok = store_save(&nv, 0, raw, sizeof raw);
  bleWipe(raw, sizeof raw);
#else
  ok = store_save(&nv, 0, identity, sizeof *identity);
#endif
  if (ok) {
    *generation = nv.version;
  }
  return ok;
}
